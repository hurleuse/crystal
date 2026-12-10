#include <algorithm>
#include <array>
#include <cstddef>
#include <d3d11.h>
#include <d3d11_1.h>
#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <memory>
#include <ranges>
#include <span>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <windows.h>

#include "core/error.hpp"
#include "core/reflect.hpp"
#include "core/scope.hpp"
#include "gui/d3d11/backend.hpp"
#include "gui/d3d11/mapping.hpp"
#include "shaders.hpp"

namespace crystal::gui::d3d11 {
    namespace {
        template<typename T>
        constexpr std::string_view hlsl{};

        template<>
        constexpr std::string_view hlsl<effects::Shadow>{R"hlsl(
            static const uint samples = 4;

            float2 approximate_erf(float2 x) {
                float2 a = abs(x);
                float2 r = 1.0 + (0.278393 + (0.230389 + 0.078108 * (a * a)) * a) * a;
                r *= r;

                return sign(x) * (1.0 - 1.0 / (r * r));
            }

            float row(float x, float y, float2 half_size, float corner) {
                float delta = min(half_size.y - corner - abs(y), 0.0);
                float curved = half_size.x - corner + sqrt(max(0.0, corner * corner - delta * delta));
                float2 integral = 0.5 + 0.5 * approximate_erf((x + float2(-curved, curved)) * (0.70710678 / sigma));

                return integral.y - integral.x;
            }

            float blurred(float2 p, float2 half_size, float corner) {
                float start = clamp(-3.0 * sigma, p.y - half_size.y, p.y + half_size.y);
                float end = clamp(3.0 * sigma, p.y - half_size.y, p.y + half_size.y);
                float stride = (end - start) / samples;
                float value = 0.0;

                [unroll] for (uint i = 0; i < samples; ++i) {
                    float y = start + stride * (i + 0.5);
                    value += row(p.x, p.y - y, half_size, corner) * exp(-(y * y) / (2.0 * sigma * sigma));
                }

                return value * stride / (2.50662827 * sigma);
            }

            float4 main(Fragment fragment) : SV_TARGET {
                float shape = blurred(fragment.position.xy - box_center, box_half_size, box_radius);
                float kept = 1.0 - blurred(fragment.position.xy - cut_center, cut_half_size, cut_radius);

                return float4(color.rgb, color.a * shape * kept);
            }
        )hlsl"};

        template<>
        constexpr std::string_view hlsl<effects::Glass>{R"hlsl(
            static const float2 light = float2(-0.70710678, -0.70710678);
            static const float3 luma = float3(0.2126, 0.7152, 0.0722);
            static const float vibrancy = 1.3;
            static const float clarity = 0.6;
            static const float rim_width = 1.5;
            static const float rim = 0.12;
            static const float glint = 0.6;

            float rounded_box(float2 p, float2 half_size, float corner) {
                float2 q = abs(p) - half_size + corner;

                return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - corner;
            }

            float2 outward(float2 p, float2 half_size, float corner) {
                float2 q = abs(p) - half_size + corner;
                float2 axis = q.x > q.y ? float2(1.0, 0.0) : float2(0.0, 1.0);
                float2 normal = max(q.x, q.y) > 0.0 ? normalize(max(q, 0.0)) : axis;

                return normal * sign(p);
            }

            float4 main(Fragment fragment) : SV_TARGET {
                float2 p = fragment.position.xy - box_center;
                float2 cut_p = fragment.position.xy - cut_center;
                float band = min(bevel, min(box_half_size.x, box_half_size.y));
                float solid = rounded_box(p, box_half_size, box_radius);
                float hollow = -rounded_box(cut_p, cut_half_size, cut_radius);
                float field = max(solid, hollow);
                float2 normal = solid > hollow
                    ? outward(p, box_half_size, max(box_radius, band))
                    : -outward(cut_p, cut_half_size, cut_radius);
                float edge = pow(saturate(1.0 + field / band), 3.0);
                float2 uv = (fragment.position.xy - normal * refraction * edge) / viewport;
                float3 color = lerp(frosted.Sample(clamped, uv).rgb, scene.Sample(clamped, uv).rgb, edge * clarity);
                float facing = dot(normal, light);
                float highlight = pow(abs(facing), 4.0) * (facing > 0.0 ? 1.0 : 0.5);

                color = lerp(dot(color, luma).xxx, color, vibrancy);
                color = lerp(color, tint.rgb, tint.a);
                color = lerp(color, 1.0, sheen * saturate(0.5 - p.y / (2.0 * box_half_size.y)));
                color += saturate(1.0 + field / rim_width) * (rim + glint * highlight);

                return float4(saturate(color), saturate(0.5 - field) * opacity);
            }
        )hlsl"};

        struct Sampled {
            ID3D11ShaderResourceView* source;
            ID3D11ShaderResourceView* frosted;
            ID3D11ShaderResourceView* scene;
        };

        constexpr auto textures = texture_registers<Sampled>;

        constexpr std::string_view prelude{R"hlsl(
            struct Fragment {
                float4 position : SV_POSITION;
                float4 color : COLOR0;
                float2 uv : TEXCOORD0;
            };

            SamplerState clamped : register(s0);
        )hlsl"};

        constexpr std::string_view fullscreen{R"hlsl(
            Fragment main(uint id : SV_VertexID) {
                Fragment fragment;
                fragment.uv = float2((id << 1) & 2, id & 2);
                fragment.position = float4(fragment.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
                fragment.color = 1.0;

                return fragment;
            }
        )hlsl"};

        constexpr std::string_view downsampling{R"hlsl(
            static const uint taps = 5;
            static const float3 kernel[taps] = {
                float3(0.0, 0.0, 4.0), float3(-1.0, -1.0, 1.0), float3(1.0, -1.0, 1.0),
                float3(-1.0, 1.0, 1.0), float3(1.0, 1.0, 1.0)
            };
        )hlsl"};

        constexpr std::string_view upsampling{R"hlsl(
            static const uint taps = 8;
            static const float3 kernel[taps] = {
                float3(-1.0, 0.0, 1.0), float3(1.0, 0.0, 1.0), float3(0.0, -1.0, 1.0), float3(0.0, 1.0, 1.0),
                float3(-0.5, -0.5, 2.0), float3(0.5, -0.5, 2.0), float3(-0.5, 0.5, 2.0), float3(0.5, 0.5, 2.0)
            };
        )hlsl"};

        constexpr std::string_view resampling{R"hlsl(
            float4 main(Fragment fragment) : SV_TARGET {
                float2 size;
                source.GetDimensions(size.x, size.y);

                float4 sum = 0.0;
                float total = 0.0;

                [unroll] for (uint i = 0; i < taps; ++i) {
                    sum += source.Sample(clamped, fragment.uv + kernel[i].xy / size) * kernel[i].z;
                    total += kernel[i].z;
                }

                return sum / total;
            }
        )hlsl"};

        constexpr auto blur_levels = 4uz;

        template<typename T>
        [[nodiscard]] Ptr<ID3D11PixelShader> painter(ID3D11Device& device) {
            static_assert(not hlsl<T>.empty(), "every effect has a shader");

            return shader<ID3D11PixelShader>(device, {prelude, textures, constant_buffer<T>, hlsl<T>});
        }

        using Extent = std::tuple<UINT, UINT, DXGI_FORMAT>;

        struct Level {
            Ptr<ID3D11ShaderResourceView> view;
            Ptr<ID3D11RenderTargetView> target;
            D3D11_VIEWPORT viewport;
        };

        [[nodiscard]] Level level(ID3D11Device& device, const Extent& extent, const std::size_t depth) {
            const auto& [full_width, full_height, full_format] = extent;
            const auto width = std::max(full_width >> depth, 1u);
            const auto height = std::max(full_height >> depth, 1u);
            const auto format = depth == 0uz ? full_format : DXGI_FORMAT_R16G16B16A16_FLOAT;
            const UINT bindings{D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET};
            const CD3D11_TEXTURE2D_DESC description{format, width, height, 1u, 1u, bindings};
            const auto texture = create<ID3D11Texture2D>(device, &description, nullptr);

            return {
                .view = create<ID3D11ShaderResourceView>(device, texture.get(), nullptr),
                .target = create<ID3D11RenderTargetView>(device, texture.get(), nullptr),
                .viewport = {
                    .TopLeftX = 0.0f,
                    .TopLeftY = 0.0f,
                    .Width = static_cast<float>(width),
                    .Height = static_cast<float>(height),
                    .MinDepth = 0.0f,
                    .MaxDepth = 1.0f,
                },
            };
        }

        void bind(ID3D11DeviceContext& context, const Sampled& sampled) {
            const auto views = reflect::member_values(sampled);

            context.PSSetShaderResources(0u, static_cast<UINT>(views.size()), views.data());
        }

        // ImGui_ImplDX11_RenderDrawData creates, updates and destroys the textures ImGui asks for, besides drawing.
        [[nodiscard]] bool has_work(const ImDrawData& frame) {
            const auto pending = [](const ImTextureData* const texture) {
                return texture->Status != ImTextureStatus_OK;
            };

            return not frame.CmdLists.empty() or std::ranges::any_of(*frame.Textures, pending);
        }
    }

    struct Backend::State {
        ID3D11Device& device;
        ID3D11DeviceContext& immediate;
        Ptr<ID3D11DeviceContext1> context;
        Ptr<ID3DDeviceContextState> isolated;
        Ptr<ID3D11VertexShader> fullscreen;
        Ptr<ID3D11PixelShader> downsample;
        Ptr<ID3D11PixelShader> upsample;
        std::array<Ptr<ID3D11PixelShader>, std::variant_size_v<effects::Effect>> painters;
        Ptr<ID3D11Buffer> constants;
        IDXGISwapChain* swap_chain{};
        Extent extent{};
        std::array<Level, blur_levels + 1uz> levels{};
    };

    Backend::Backend(ID3D11Device& device, ID3D11DeviceContext& immediate) {
        const CD3D11_BUFFER_DESC buffering{
            padded(sizeof(effects::Effect)),
            D3D11_BIND_CONSTANT_BUFFER,
            D3D11_USAGE_DYNAMIC,
            D3D11_CPU_ACCESS_WRITE,
        };

        ImGui_ImplDX11_Init(&device, &immediate);

        state_ = std::make_unique<State>(State{
            .device = device,
            .immediate = immediate,
            .context = query<ID3D11DeviceContext1>(immediate),
            .isolated = context_state(device),
            .fullscreen = shader<ID3D11VertexShader>(device, {prelude, fullscreen}),
            .downsample = shader<ID3D11PixelShader>(device, {prelude, textures, downsampling, resampling}),
            .upsample = shader<ID3D11PixelShader>(device, {prelude, textures, upsampling, resampling}),
            .painters = [&]<typename... Shader>(std::type_identity<std::variant<Shader...>>) {
                return std::array{painter<Shader>(device)...};
            }(std::type_identity<effects::Effect>{}),
            .constants = create<ID3D11Buffer>(device, &buffering, nullptr),
        });
    }

    Backend::~Backend() {
        ImGui_ImplDX11_Shutdown();
    }

    void Backend::target(IDXGISwapChain& swap_chain) {
        state_->swap_chain = &swap_chain;
    }

    Capabilities Backend::capabilities() const {
        return {.effects = true};
    }

    void Backend::begin_frame() {
        ImGui_ImplDX11_NewFrame();
    }

    void Backend::render(ImDrawData& frame) {
        auto& gpu = *state_;

        if (gpu.swap_chain == nullptr) {
            panic("the Direct3D 11 backend has no swap chain to render to");
        }

        if (not has_work(frame)) {
            return;
        }

        const auto back_buffer = created<ID3D11Resource>(
            &IDXGISwapChain::GetBuffer,
            gpu.swap_chain,
            0u,
            __uuidof(ID3D11Resource)
        );

        const auto view = create<ID3D11RenderTargetView>(gpu.device, back_buffer.get(), nullptr);
        auto* const target = view.get();
        Ptr<ID3DDeviceContextState> previous{};

        gpu.context->SwapDeviceContextState(gpu.isolated.get(), std::out_ptr(previous));
        const scope_exit restore{[&] noexcept {
            // The isolated state must release the back buffer before ResizeBuffers can run.
            gpu.immediate.OMSetRenderTargets(0u, nullptr, nullptr);
            gpu.context->SwapDeviceContextState(previous.get(), nullptr);
        }};
        gpu.immediate.OMSetRenderTargets(1u, &target, nullptr);
        ImGui_ImplDX11_RenderDrawData(&frame);
    }

    void Backend::capture() {
        auto& gpu = *state_;
        auto& context = gpu.immediate;
        Ptr<ID3D11RenderTargetView> bound{};
        Ptr<ID3D11Resource> back_buffer{};
        D3D11_TEXTURE2D_DESC description{};

        context.OMGetRenderTargets(1u, std::out_ptr(bound), nullptr);
        bound->GetResource(std::out_ptr(back_buffer));
        query<ID3D11Texture2D>(*back_buffer)->GetDesc(&description);

        const Extent extent{description.Width, description.Height, description.Format};

        if (std::exchange(gpu.extent, extent) != extent) {
            gpu.levels = [&]<std::size_t... Depth>(std::index_sequence<Depth...>) {
                return std::array{level(gpu.device, extent, Depth)...};
            }(std::make_index_sequence<blur_levels + 1uz>{});
        }

        const auto& levels = gpu.levels;
        Ptr<ID3D11Resource> scene{};
        levels.front().view->GetResource(std::out_ptr(scene));

        context.CopyResource(scene.get(), back_buffer.get());
        context.IASetInputLayout(nullptr);
        context.VSSetShader(gpu.fullscreen.get(), nullptr, 0u);
        context.OMSetBlendState(nullptr, nullptr, 0xFFFFFFFFu);
        context.RSSetState(nullptr);

        const auto pass = [&](ID3D11PixelShader& shader, const Level& source, const Level& level) {
            auto* const target = level.target.get();

            context.OMSetRenderTargets(1u, &target, nullptr);
            context.RSSetViewports(1u, &level.viewport);
            context.PSSetShader(&shader, nullptr, 0u);
            bind(
                context,
                {
                    .source = source.view.get(),
                    .frosted = nullptr,
                    .scene = nullptr,
                }
            );
            context.Draw(3u, 0u);
        };

        for (const auto& [larger, smaller] : levels | std::views::adjacent<2uz>) {
            pass(*gpu.downsample, larger, smaller);
        }

        const auto blurred = std::span{levels}.subspan(1uz);

        for (const auto& [smaller, larger] : blurred | std::views::reverse | std::views::adjacent<2uz>) {
            pass(*gpu.upsample, smaller, larger);
        }

        auto* const restored = bound.get();
        context.OMSetRenderTargets(1u, &restored, nullptr);
    }

    void Backend::apply(const effects::Effect& effect) {
        auto& gpu = *state_;
        auto& context = gpu.immediate;
        auto* const constants = gpu.constants.get();

        with_mapping(context, *constants, D3D11_MAP_WRITE_DISCARD, [&](const auto& mapped) {
            std::visit([&]<typename T>(const T& shape) {
                std::construct_at(static_cast<T*>(mapped.pData), shape);
            }, effect);
        });

        context.PSSetShader(gpu.painters[effect.index()].get(), nullptr, 0u);
        context.PSSetConstantBuffers(0u, 1u, &constants);
        bind(
            context,
            {
                .source = nullptr,
                .frosted = gpu.levels[1uz].view.get(),
                .scene = gpu.levels.front().view.get(),
            }
        );
    }
}
