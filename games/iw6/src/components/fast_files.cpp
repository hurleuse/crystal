#include <immintrin.h>
#include <zlib-ng.h>

namespace crystal {
    namespace {
        constexpr auto sha256_k = [] {
            std::array<std::uint32_t, 64> k{};
            auto prime = 1u;

            for (auto& word : k) {
                do {
                    ++prime;
                } while (std::ranges::any_of(std::views::iota(2u, prime), [prime](const auto divisor) {
                    return prime % divisor == 0u;
                }));

                const auto root = std::cbrt(static_cast<double>(prime));
                word = static_cast<std::uint32_t>((root - std::floor(root)) * 0x1p32);
            }

            return k;
        }();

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
                        std::int32_t status{};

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
                    std::array<std::uint8_t, 16uz * 1024uz> discard;
                    auto status = Z_OK;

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

                        const auto taken = buffered.first(std::min<std::size_t>(size, buffered.size()));

                        if (dst != nullptr) {
                            dst = std::ranges::copy(taken, dst).out;
                        }

                        buffered = buffered.subspan(taken.size());
                        size -= static_cast<std::uint32_t>(taken.size());
                    }

                    return stream.reserved;
                }
            };
        };
    }
}
