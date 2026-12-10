#include <cstddef>
#include <cstring>
#include <d3d11.h>
#include <imgui.h>
#include <memory>
#include <ranges>
#include <vector>
#include <windows.h>

#include "core/error.hpp"
#include "gui/d3d11/mapping.hpp"
#include "gui/host/d3d11.hpp"

namespace crystal::gui::host {
    Direct3D11::Direct3D11(HWND window, const bool software)
        : window_{window}, gpu_{gpu_on(window, software)}, backend_{*gpu_.device, *gpu_.context} {}

    Direct3D11::Gpu Direct3D11::gpu_on(HWND window, const bool software) {
        DXGI_SWAP_CHAIN_DESC description{};
        description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        description.SampleDesc.Count = 1u;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.BufferCount = 1u;
        description.OutputWindow = window;
        description.Windowed = TRUE;

        Gpu gpu{};

        checked<HResult>(::D3D11CreateDeviceAndSwapChain(
            nullptr,
            software ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            0u,
            nullptr,
            0u,
            D3D11_SDK_VERSION,
            &description,
            std::out_ptr(gpu.swap_chain),
            std::out_ptr(gpu.device),
            nullptr,
            std::out_ptr(gpu.context)
        ));

        return gpu;
    }

    ID3D11DeviceContext& Direct3D11::context() const {
        return *gpu_.context;
    }

    gui::Backend& Direct3D11::backend() {
        return backend_;
    }

    void Direct3D11::begin(const ImVec4& clear) {
        RECT client{};
        DXGI_SWAP_CHAIN_DESC current{};

        checked<LastError>(::GetClientRect(window_, &client));
        checked<HResult>(gpu_.swap_chain->GetDesc(&current));

        const auto width = static_cast<UINT>(client.right);
        const auto height = static_cast<UINT>(client.bottom);

        if (width != current.BufferDesc.Width or height != current.BufferDesc.Height) {
            checked<HResult>(gpu_.swap_chain->ResizeBuffers(0u, width, height, DXGI_FORMAT_UNKNOWN, 0u));
        }

        const auto buffer = back_buffer();
        const auto target = d3d11::create<ID3D11RenderTargetView>(*gpu_.device, buffer.get(), nullptr);

        gpu_.context->ClearRenderTargetView(target.get(), &clear.x);
        backend_.target(*gpu_.swap_chain);
    }

    Image Direct3D11::pixels() {
        const auto buffer = back_buffer();
        D3D11_TEXTURE2D_DESC description{};

        buffer->GetDesc(&description);
        description.Usage = D3D11_USAGE_STAGING;
        description.BindFlags = 0u;
        description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

        const auto staging = d3d11::create<ID3D11Texture2D>(*gpu_.device, &description, nullptr);

        gpu_.context->CopyResource(staging.get(), buffer.get());

        Image image{
            .width = description.Width,
            .height = description.Height,
            .pixels = std::vector<Pixel>(std::size_t{description.Width} * description.Height),
        };

        d3d11::with_mapping(*gpu_.context, *staging, D3D11_MAP_READ, [&](const auto& mapped) {
            for (const auto row : std::views::iota(0uz, image.height)) {
                std::memcpy(
                    &image.pixels[row * image.width],
                    static_cast<const std::byte*>(mapped.pData) + row * mapped.RowPitch,
                    image.width * sizeof(Pixel)
                );
            }
        });

        return image;
    }

    void Direct3D11::show() {
        checked<HResult>(gpu_.swap_chain->Present(1u, 0u));
    }

    d3d11::Ptr<ID3D11Texture2D> Direct3D11::back_buffer() const {
        return d3d11::created<ID3D11Texture2D>(
            &IDXGISwapChain::GetBuffer,
            gpu_.swap_chain.get(),
            0u,
            __uuidof(ID3D11Texture2D)
        );
    }
}
