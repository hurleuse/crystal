#pragma once

#include <concepts>
#include <d3d11.h>
#include <functional>
#include <memory>
#include <meta>
#include <string>
#include <utility>

#include "core/error.hpp"
#include "core/reflect.hpp"

namespace crystal::gui::d3d11 {
    struct Release {
        void operator()(IUnknown* const object) const {
            object->Release();
        }
    };

    template<std::derived_from<IUnknown> T>
    using Ptr = std::unique_ptr<T, Release>;

    template<std::derived_from<IUnknown> T, typename F, typename... Args>
    [[nodiscard]] Ptr<T> created(F&& create, Args&&... args) {
        Ptr<T> result{};
        checked<HResult>(std::invoke(std::forward<F>(create), std::forward<Args>(args)..., std::out_ptr(result)));

        return result;
    }

    template<std::derived_from<IUnknown> T>
    [[nodiscard]] Ptr<T> query(IUnknown& object) {
        return created<T>([&](auto&& out) {
            return object.QueryInterface(__uuidof(T), out);
        });
    }

    [[nodiscard]] consteval std::meta::info factory_of(const std::meta::info type) {
        const auto name = std::string{"Create"} + std::string{std::meta::identifier_of(type).substr(6uz)};

        return reflect::member_named(^^ID3D11Device, name).value();
    }

    template<std::derived_from<IUnknown> T, typename... Args>
    [[nodiscard]] Ptr<T> create(ID3D11Device& device, Args&&... args) {
        return created<T>(&[: factory_of(^^T) :], device, std::forward<Args>(args)...);
    }
}
