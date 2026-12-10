#pragma once

#include <cstdint>
#include <optional>
#include <ranges>
#include <string_view>

#include "core/ranges.hpp"
#include "game/game.hpp"
#include "game/structs/assets.hpp"

namespace crystal::string_table {
    struct Keyed {
        const char* table;
        std::int32_t key;
    };

    [[nodiscard]] inline const game::StringTable& find(const char* const name) {
        const game::StringTable* table{};
        game::string_table_get_asset(name, &table);

        return *table;
    }

    [[nodiscard]] inline std::ranges::iota_view<std::int32_t, std::int32_t> rows(const game::StringTable& table) {
        return std::views::iota(0, table.row_count);
    }

    [[nodiscard]] inline const char* cell(
        const game::StringTable& table,
        const std::int32_t row,
        const std::int32_t column
    ) {
        return game::string_table_get_column_value_for_row(&table, row, column);
    }

    [[nodiscard]] inline std::optional<std::int32_t> find_row(
        const game::StringTable& table,
        const std::int32_t key_column,
        const std::string_view key
    ) {
        return rows(table) | crystal::find(key, [&table, key_column](const std::int32_t candidate) {
            return std::string_view{cell(table, candidate, key_column)};
        });
    }

    [[nodiscard]] inline std::ranges::view auto keys(const Keyed& keyed) {
        const auto* const table = &find(keyed.table);

        return rows(*table) | std::views::transform([table, column = keyed.key](const std::int32_t row) {
            return std::string_view{cell(*table, row, column)};
        });
    }

    [[nodiscard]] inline std::optional<const char*> value(
        const Keyed& keyed,
        const std::string_view key,
        const std::int32_t column
    ) {
        const auto& table = find(keyed.table);
        const auto row = find_row(table, keyed.key, key);

        return row ? std::optional{cell(table, *row, column)} : std::nullopt;
    }
}
