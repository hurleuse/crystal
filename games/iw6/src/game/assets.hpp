#pragma once

namespace crystal::assets {
    inline constexpr std::string_view custom_directory{"custom_scripts"};

    [[nodiscard]] inline std::set<std::string> custom_scripts(const std::string_view extension) {
        return files::listed(custom_directory)
            | std::views::filter([&](const std::string& file) {
                return file.ends_with(extension);
            })
            | std::views::transform([&](const std::string& file) {
                return file.substr(0uz, file.size() - extension.size());
            })
            | std::ranges::to<std::set>();
    }

    inline std::map<game::XAssetType, std::optional<game::XAssetHeader> (*)(const char*)> providers{};

    [[nodiscard]] inline game::XAssetHeader stock(const game::XAssetType type, const char* const name) {
        return memory::original<game::db_find_x_asset_header>(type, name, 0);
    }

    [[nodiscard]] consteval bool is_asset(const std::meta::info type) {
        return std::ranges::any_of(reflect::fields<game::XAssetHeader>, [type](const std::meta::info member) {
            return std::meta::type_of(member) == std::meta::add_pointer(type);
        });
    }

    template<typename T>
    [[nodiscard]] std::vector<T*> loaded(const game::XAssetType type) {
        std::vector<T*> found{};

        game::db_enum_x_assets_fast_file(
            type,
            [](const game::XAssetHeader header, void* const list) {
                static_cast<std::vector<T*>*>(list)->push_back(static_cast<T*>(header.data));
            },
            &found,
            false
        );

        return found;
    }
}

namespace crystal::facets {
    struct Assets : component::KeyedInto<assets::providers> {};
}
