#pragma once

#include <concepts>
#include <cstddef>
#include <d3d11.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>
#include <initializer_list>
#include <memory>
#include <meta>
#include <ranges>
#include <string>
#include <string_view>
#include <windows.h>

#include "core/cstring_view.hpp"
#include "core/error.hpp"
#include "core/reflect.hpp"
#include "core/text.hpp"
#include "gui/d3d11/com.hpp"

namespace crystal::gui::d3d11 {
    inline constexpr auto register_size = 16uz;

    [[nodiscard]] inline Ptr<ID3DDeviceContextState> context_state(ID3D11Device& device) {
        const auto level = device.GetFeatureLevel();
        const auto single_threaded = (device.GetCreationFlags() & D3D11_CREATE_DEVICE_SINGLETHREADED) != 0u;
        const auto flags = single_threaded ? UINT{D3D11_1_CREATE_DEVICE_CONTEXT_STATE_SINGLETHREADED} : 0u;

        return created<ID3DDeviceContextState>(
            &ID3D11Device1::CreateDeviceContextState,
            query<ID3D11Device1>(device).get(),
            flags,
            &level,
            1u,
            D3D11_SDK_VERSION,
            __uuidof(ID3D11Device),
            nullptr
        );
    }

    template<typename T>
    [[nodiscard]] Ptr<T> shader(ID3D11Device& device, const std::initializer_list<std::string_view> parts) {
        const auto source = parts | std::views::join | std::ranges::to<std::string>();
        const auto* const target = std::same_as<T, ID3D11VertexShader> ? "vs_4_0" : "ps_4_0";
        Ptr<ID3DBlob> code{};
        Ptr<ID3DBlob> errors{};

        const auto result = ::D3DCompile(
            source.data(),
            source.size(),
            nullptr,
            nullptr,
            nullptr,
            "main",
            target,
            D3DCOMPILE_OPTIMIZATION_LEVEL3,
            0u,
            std::out_ptr(code),
            std::out_ptr(errors)
        );

        if (result < 0) {
            panic("{} shader does not compile: {}", target, static_cast<const char*>(errors->GetBufferPointer()));
        }

        return create<T>(device, code->GetBufferPointer(), code->GetBufferSize(), nullptr);
    }

    [[nodiscard]] constexpr UINT padded(const std::size_t size) {
        return static_cast<UINT>((size + register_size - 1uz) / register_size * register_size);
    }

    [[nodiscard]] consteval std::string cbuffer_fields(
        const std::meta::info owner,
        const std::string& prefix = {},
        const std::size_t base = 0uz
    ) {
        std::string fields{};

        for (const auto member : std::meta::nonstatic_data_members_of(owner, std::meta::access_context::unchecked())) {
            const auto type = std::meta::type_of(member);
            const auto name = prefix + std::string{std::meta::identifier_of(member)};
            const auto offset = base + static_cast<std::size_t>(std::meta::offset_of(member).bytes);
            const auto lanes = std::meta::size_of(type) / sizeof(float);

            if (lanes > 4uz) {
                fields += cbuffer_fields(type, name + "_", offset);
            } else if (offset / register_size != (offset + lanes * sizeof(float) - 1uz) / register_size) {
                throw "shader uniform crosses 16-byte register boundary";
            } else {
                fields += " float" + (lanes > 1uz ? decimal(lanes) : std::string{}) + " " + name + ";";
            }
        }

        return fields;
    }

    template<typename T>
    inline constexpr auto constant_buffer = CStringView::static_copy(
        "cbuffer Constants : register(b0) {" + cbuffer_fields(^^T) + " };"
    );

    template<typename T>
    inline constexpr auto texture_registers = CStringView::static_copy([] {
        std::string text{};

        for (const auto [slot, member] : reflect::fields<T> | std::views::enumerate) {
            const auto name = std::string{std::meta::identifier_of(member)};
            text += "Texture2D " + name + " : register(t" + decimal(slot) + "); ";
        }

        return text;
    }());
}
