#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>
#include <ranges>
#include <span>
#include <utility>
#include <zlib-ng.h>

#include "core/error.hpp"
#include "core/guarded.hpp"
#include "core/ranges.hpp"
#include "game/game.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        // SHA-256 round constants from FIPS 180-4, section 4.2.2.
        constexpr std::array<std::uint32_t, 64> sha256_k{
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
            0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
            0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
            0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
            0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
            0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
        };

        [[gnu::target("sha,sse4.1")]] void sha256_compress_shani(
            std::array<std::uint32_t, 8>& digest,
            const std::uint8_t* const block
        ) {
            const auto load = [](const void* const from) {
                return _mm_loadu_si128(static_cast<const __m128i_u*>(from));
            };

            const auto byte_swap = _mm_set_epi64x(0x0c0d0e0f08090a0bLL, 0x0405060700010203LL);
            const auto cdab = _mm_shuffle_epi32(load(digest.data()), 0xB1);
            const auto efgh = _mm_shuffle_epi32(load(digest.data() + 4), 0x1B);
            const auto abef_start = _mm_alignr_epi8(cdab, efgh, 8);
            const auto cdgh_start = _mm_blend_epi16(efgh, cdab, 0xF0);
            auto abef = abef_start;
            auto cdgh = cdgh_start;
            // std::array<__m128i, 4> drops __m128i's vector attributes (-Wignored-attributes).
            __m128i schedule[4]{};

#pragma GCC unroll 16
            for (const auto i : std::views::iota(0uz, 16uz)) {
                auto& words = schedule[i % 4uz];
                const auto previous = schedule[(i + 3uz) % 4uz];

                words = i < 4uz
                    ? _mm_shuffle_epi8(load(block + i * 16uz), byte_swap)
                    : _mm_sha256msg2_epu32(
                        _mm_add_epi32(
                            _mm_sha256msg1_epu32(words, schedule[(i + 1uz) % 4uz]),
                            _mm_alignr_epi8(previous, schedule[(i + 2uz) % 4uz], 4)
                        ),
                        previous
                    );

                const auto message = _mm_add_epi32(words, load(sha256_k.data() + i * 4uz));
                cdgh = _mm_sha256rnds2_epu32(cdgh, abef, message);
                abef = _mm_sha256rnds2_epu32(abef, cdgh, _mm_shuffle_epi32(message, 0x0E));
            }

            const auto feba = _mm_shuffle_epi32(_mm_add_epi32(abef, abef_start), 0x1B);
            const auto dchg = _mm_shuffle_epi32(_mm_add_epi32(cdgh, cdgh_start), 0xB1);
            _mm_storeu_si128(reinterpret_cast<__m128i_u*>(digest.data()), _mm_blend_epi16(feba, dchg, 0xF0));
            _mm_storeu_si128(reinterpret_cast<__m128i_u*>(digest.data() + 4), _mm_alignr_epi8(dchg, feba, 8));
        }

        struct InflateState : zng_stream {
            bool active{};

            void close() {
                if (std::exchange(active, false)) {
                    zng_inflateEnd(this);
                    static_cast<zng_stream&>(*this) = {};
                }
            }

            ~InflateState() {
                close();
            }
        };

        struct InflateSlot {
            const game::ZStream* owner{};
            InflateState state{};
        };

        constexpr auto max_inflate_streams = 32uz;

        Guarded<std::array<InflateSlot, max_inflate_streams>> inflate_streams{};

        std::array<std::uint8_t, 128uz * 1024uz> read_buffer{};
        std::span<const std::uint8_t> buffered{};

        struct FastFiles : Component<FastFiles> {
            struct Hooks {
                static std::int32_t sha256_compress(const auto next) {
                    const auto [md, block] = next.arguments;

                    if (not __builtin_cpu_supports("sha") or not __builtin_cpu_supports("sse4.1")) {
                        return next();
                    }

                    sha256_compress_shani(md->state, block);

                    return 0;
                }

                static std::int32_t db_inflate_init2(const auto next) {
                    const auto [stream, window_bits, _, _] = next.arguments;

                    if (stream == game::db_load_stream.get()) {
                        buffered = {};
                    }

                    inflate_streams.with([&](auto& slots) {
                        auto slot = std::ranges::find(slots, stream, &InflateSlot::owner);
                        std::int32_t status;

                        if (slot != slots.end()) {
                            status = zng_inflateReset2(&slot->state, window_bits);
                        } else {
                            slot = std::ranges::find(slots, nullptr, &InflateSlot::owner);

                            if (slot == slots.end()) {
                                panic("too many active inflate streams");
                            }

                            static_cast<zng_stream&>(slot->state) = {};
                            status = zng_inflateInit2(&slot->state, window_bits);

                            if (status == Z_OK) {
                                slot->owner = stream;
                                slot->state.active = true;
                            }
                        }

                        if (status != Z_OK) {
                            panic("zlib-ng could not start inflating ({})", status);
                        }

                        stream->state = &slot->state;
                    });

                    stream->total_in = 0u;
                    stream->total_out = 0u;
                    stream->msg = nullptr;
                    stream->adler = 1u;
                    stream->reserved = 1u;

                    return Z_OK;
                }

                static std::int32_t db_inflate(const auto next) {
                    const auto [stream, flush] = next.arguments;
                    auto& state = *static_cast<InflateState*>(stream->state);
                    const auto discarding = stream->next_out == nullptr;
                    // zlib writes the discarded bytes. The buffer is never read.
                    std::array<std::uint8_t, 16uz * 1024uz> discard;
                    int status;

                    do {
                        const auto room = discarding
                            ? std::min<std::uint32_t>(stream->avail_out, discard.size())
                            : stream->avail_out;

                        state.next_in = stream->next_in;
                        state.avail_in = stream->avail_in;
                        state.next_out = discarding ? discard.data() : stream->next_out;
                        state.avail_out = room;
                        status = zng_inflate(&state, flush);

                        const auto produced = room - state.avail_out;
                        stream->total_in += stream->avail_in - state.avail_in;
                        stream->next_in = state.next_in;
                        stream->avail_in = state.avail_in;
                        stream->next_out = discarding ? nullptr : state.next_out;
                        stream->avail_out -= produced;
                        stream->total_out += produced;
                        stream->msg = state.msg;
                        stream->adler = state.adler;
                        // IW6 reads the final Adler-32 checksum from reserved (+0x50) in DB_ReadXFile.
                        stream->reserved = state.adler;
                    } while (discarding and status == Z_OK and stream->avail_out > 0u);

                    // zlib 1.1.4 returns Z_OK rather than Z_BUF_ERROR when no progress is made unless Z_FINISH.
                    return status == Z_BUF_ERROR and flush != Z_FINISH ? Z_OK : status;
                }

                static std::int32_t db_inflate_end(const auto next) {
                    const auto [stream] = next.arguments;

                    inflate_streams.with([stream](auto& slots) {
                        if (const auto slot = std::ranges::find(slots, stream, &InflateSlot::owner);
                            slot != slots.end()) {
                            slot->state.close();
                            slot->owner = nullptr;
                        }
                    });

                    stream->state = nullptr;

                    return Z_OK;
                }

                static std::uint32_t db_read_xfile(const auto next) {
                    auto [dst, size, image_copy] = next.arguments;

                    if (image_copy != 0) {
                        buffered = {};

                        return next();
                    }

                    auto& stream = *game::db_load_stream.get();

                    while (size > 0u) {
                        if (buffered.empty() and size < read_buffer.size()) {
                            stream.next_out = read_buffer.data();
                            stream.avail_out = static_cast<std::uint32_t>(read_buffer.size());

                            auto status = game::db_auth_load_inflate(&stream, Z_SYNC_FLUSH, 0);

                            while (status == 0 and stream.avail_out > 0u) {
                                game::db_wait_xfile_stage();
                                status = game::db_auth_load_inflate(&stream, Z_SYNC_FLUSH, 0);
                            }

                            if (not one_of(status, 0, 1)) {
                                panic("DB_AuthLoad_Inflate failed ({})", status);
                            }

                            buffered = std::span{read_buffer}.first(read_buffer.size() - stream.avail_out);
                        }

                        if (buffered.empty()) {
                            return next(dst, size, 0);
                        }

                        const auto taken = *take_prefix(buffered, std::min<std::size_t>(size, buffered.size()));

                        if (dst != nullptr) {
                            dst = std::ranges::copy(taken, dst).out;
                        }

                        size -= static_cast<std::uint32_t>(taken.size());
                    }

                    return stream.reserved;
                }
            };
        };
    }
}
