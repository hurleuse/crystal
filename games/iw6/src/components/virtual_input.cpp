#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <inplace_vector>
#include <optional>
#include <ranges>
#include <span>

#include "core/log.hpp"
#include "core/ranges.hpp"
#include "core/text.hpp"
#include "game/command.hpp"
#include "game/game.hpp"
#include "game/keys.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        std::array<std::optional<float>, 6uz> held{};

        void hold(const command::Console call, const std::size_t first, const std::size_t count) {
            const auto words = call.args.subspan(1uz);

            if (not one_of(words.size(), 0uz, count)) {
                return log::warn("usage: {} [{} values]", call.args.front(), count);
            }

            std::inplace_vector<std::optional<float>, 2uz> values{};

            for (const auto* const word : words) {
                const auto parsed = from_decimal<float>(word);

                if (not parsed) {
                    return log::warn("usage: {} [{} values]", call.args.front(), count);
                }

                values.push_back(parsed);
            }

            values.resize(count);
            std::ranges::copy(values, std::span{held}.subspan(first).begin());
        }

        struct VirtualInput : Component<VirtualInput> {
            struct Hooks {
                static void gpad_update_all(const auto next) {
                    next();

                    auto& pad = *game::gamepads.get();

                    for (auto&& [axis, value] : std::views::zip(std::views::concat(pad.sticks, pad.analogs), held)) {
                        axis = value.value_or(axis);
                    }
                }
            };

            struct Commands {
                static void gpad_ls(const command::Console call) {
                    hold(call, 0uz, 2uz);
                }

                static void gpad_rs(const command::Console call) {
                    hold(call, 2uz, 2uz);
                }

                static void gpad_lt(const command::Console call) {
                    hold(call, 4uz, 1uz);
                }

                static void gpad_rt(const command::Console call) {
                    hold(call, 5uz, 1uz);
                }
            };

            struct Fallbacks {
                static bool press(const command::Console call) {
                    const auto* const word = call.args.front();
                    const auto down = word[0] == '+';
                    const auto key = down or word[0] == '-' ? keys::parse(word + 1) : std::nullopt;

                    if (key) {
                        const auto send = keys::is_gamepad(*key)
                            ? game::cl_gamepad_button_event_for_port
                            : game::cl_key_event;

                        send(keys::local_client, *key, down, static_cast<std::uint32_t>(game::sys_milliseconds()));
                    }

                    return key.has_value();
                }
            };
        };
    }
}
