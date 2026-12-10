#pragma once

#include <atomic>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

#include "core/guarded.hpp"
#include "core/reflect.hpp"

namespace crystal::config {
    template<typename Root, reflect::PartOf<Root>... Parts>
    struct View {
        std::shared_ptr<const Root> root;

        template<std::size_t Index>
        [[nodiscard]] const auto& get() const {
            return reflect::part<Parts...[Index]>(*root);
        }

        [[nodiscard]] const auto& operator*() const requires (sizeof...(Parts) == 1uz) {
            return get<0uz>();
        }

        [[nodiscard]] const auto* operator->() const requires (sizeof...(Parts) == 1uz) {
            return &get<0uz>();
        }
    };

    // Settings that are read on any thread while they are edited: a reader holds a snapshot that never changes under
    // it, and an edit publishes a changed copy. An editor names the parts it changes as its parameters.
    template<typename T>
    class Live {
    public:
        [[nodiscard]] std::shared_ptr<const T> snapshot() const {
            return current_.load();
        }

        template<typename... Parts>
        [[nodiscard]] auto view() const {
            return std::conditional_t<sizeof...(Parts) == 0uz, View<T, T>, View<T, Parts...>>{.root = snapshot()};
        }

        template<typename F>
        void edit(F&& editor) {
            const std::scoped_lock _{edit_mutex_};
            auto next = std::make_shared<T>(*snapshot());

            [&]<typename Result, typename Editor, typename... Parts>(Result (Editor::*)(Parts&...) const) {
                std::invoke(editor, reflect::part<Parts>(*next)...);
            }(&std::remove_cvref_t<F>::operator());

            current_.store(std::move(next));
        }

    private:
        std::atomic<std::shared_ptr<const T>> current_{std::make_shared<const T>()};
        std::mutex edit_mutex_;
    };

    // Live settings kept as JSON in a file of the data folder (core/files.hpp): read when constructed, and written
    // by sync when they differ from the file. Its members are defined in core/config_json.hpp.
    template<typename T>
    class Stored : public Live<T> {
    public:
        explicit Stored(std::filesystem::path file);

        void sync();

    private:
        struct Persistence {
            std::optional<std::string> saved;
            std::shared_ptr<const T> synced;
        };

        std::filesystem::path file_;
        Guarded<Persistence> persistence_;
    };
}

template<typename Root, typename... Parts>
struct std::tuple_size<crystal::config::View<Root, Parts...>>
    : std::integral_constant<std::size_t, sizeof...(Parts)> {};

template<std::size_t Index, typename Root, typename... Parts>
struct std::tuple_element<Index, crystal::config::View<Root, Parts...>> {
    using type = const Parts...[Index];
};
