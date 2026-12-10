#include <algorithm>
#include <functional>
#include <thread>
#include <type_traits>
#include <utility>
#include <windows.h>

#include "core/error.hpp"
#include "game/game.hpp"
#include "gui/d3d11/api.hpp"
#include "memory/patch.hpp"
#include "plan.hpp"

namespace crystal {
    namespace {
        TP_CALLBACK_ENVIRON shader_workers{};
        PTP_CLEANUP_GROUP compiling_shaders{};
        PTP_SIMPLE_CALLBACK pending_shader{};

        template<auto Create>
        void defer_shader(const auto next) {
            const auto [load_def, shader] = next.arguments;
            using Shader = std::remove_cvref_t<decltype(*shader)>;
            auto& [handle, def] = shader->prog;
            handle = nullptr;

            if (load_def->program != nullptr
                and (*game::r_load_for_renderer.get())->current.boolean
                and def.load_for_renderer == (*game::r_renderer_in_use.get())->current.integer) {
                pending_shader = [](PTP_CALLBACK_INSTANCE, void* const asset) {
                    auto& [target, program] = static_cast<Shader*>(asset)->prog;
                    auto& device = **game::dx_device.get();
                    std::invoke(Create, device, program.program, program.program_size, nullptr, &target);
                };
            }
        }

        struct GpuUploads : Component<GpuUploads> {
            struct Hooks {
                static void db_load_xfile(const auto next) {
                    next();
                    ::CloseThreadpoolCleanupGroupMembers(compiling_shaders, FALSE, nullptr);
                }

                static void* db_link_xasset_entry1(const auto next) {
                    const auto [_, asset] = next.arguments;
                    auto* const entry = next();
                    const auto compile = std::exchange(pending_shader, nullptr);

                    if (compile != nullptr and *asset != nullptr) {
                        checked<LastError>(::TrySubmitThreadpoolCallback, compile, *asset, &shader_workers);
                    }

                    return entry;
                }

                static void r_create_vertex_shader(const auto next) {
                    defer_shader<&ID3D11Device::CreateVertexShader>(next);
                }

                static void r_create_hull_shader(const auto next) {
                    defer_shader<&ID3D11Device::CreateHullShader>(next);
                }

                static void r_create_domain_shader(const auto next) {
                    defer_shader<&ID3D11Device::CreateDomainShader>(next);
                }

                static void r_create_pixel_shader(const auto next) {
                    defer_shader<&ID3D11Device::CreatePixelShader>(next);
                }
            };

            static void post_unpack() {
                auto* const pool = checked<NonNull>(::CreateThreadpool, nullptr);
                ::SetThreadpoolThreadMaximum(pool, std::clamp(std::thread::hardware_concurrency() / 2u, 2u, 8u));
                compiling_shaders = checked<NonNull>(::CreateThreadpoolCleanupGroup);
                ::InitializeThreadpoolEnvironment(&shader_workers);
                ::SetThreadpoolCallbackPool(&shader_workers, pool);
                ::SetThreadpoolCallbackCleanupGroup(&shader_workers, compiling_shaders, nullptr);

                memory::skip(game::rb_process_shader_uploads_query_wait);
                memory::skip(game::image_copy_upload_gpu_fence);
            }
        };
    }
}
