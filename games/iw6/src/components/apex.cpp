#include <atomic>
#include <cstdint>
#include <ranges>
#include <tuple>
#include <utility>

#include "game/game.hpp"
#include "gui/d3d11/api.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        ID3D11Device* apex_core_device = nullptr;
        auto keep_apex_core = false;

        struct Apex : Component<Apex> {
            struct Hooks {
                static void r_shutdown_apex(const std::int32_t& destroy_window) {
                    keep_apex_core = destroy_window == 0 and apex_core_device == *game::dx_device.get();
                }

                static std::int64_t apex_shutdown(const auto next) {
                    const auto result = next();
                    keep_apex_core = false;

                    return result;
                }

                static std::int64_t apex_core_shutdown(const auto next) {
                    if (not std::exchange(keep_apex_core, false)) {
                        apex_core_device = nullptr;

                        return next();
                    }

                    // Keep the APEX/CUDA device and sampler alive across map loads while releasing per-level state.
                    const auto mask = std::atomic_ref{*game::apex_core_active_mask.get()}.exchange(0u);

                    for (const auto [i, slot] : std::views::enumerate(*game::apex_core_instances.get())) {
                        if ((mask & (0x80000000u >> i)) != 0u) {
                            if (auto*& instance = slot.object; instance != nullptr) {
                                (*reinterpret_cast<void (***)(void*)>(instance))[0xF8uz / sizeof(void*)](instance);
                                instance = nullptr;
                            }

                            std::ignore = std::atomic_ref{*game::apex_core_active_count.get()}.fetch_sub(1);
                        }
                    }

                    game::apex_clear_material_cache();

                    return 0;
                }

                static std::int32_t apex_core_init(const auto next) {
                    auto* const device = *game::dx_device.get();

                    if (apex_core_device == device) {
                        return 0;
                    }

                    const auto result = next();
                    apex_core_device = device;

                    return result;
                }
            };
        };
    }
}
