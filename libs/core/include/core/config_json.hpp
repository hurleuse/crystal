#pragma once

#include <cstdint>
#include <filesystem>
#include <glaze/json.hpp>
#include <meta>
#include <string>
#include <utility>

#include "core/config.hpp"
#include "core/error.hpp"
#include "core/files.hpp"
#include "core/text.hpp"

namespace crystal::config {
    struct Options : glz::opts {
        bool reflect_enums = true;
        bool new_lines_in_arrays = false;
        std::uint8_t indentation_width = 4;
    };

    inline constexpr Options options{
        {
            .error_on_unknown_keys = false,
            .prettify = true,
        },
    };

    template<typename T>
    Stored<T>::Stored(std::filesystem::path file) : file_{std::move(file)} {
        persistence_.with([this](Persistence& state) {
            state.saved = files::read(file_);
            if (state.saved) {
                this->edit([this, &state](T& value) {
                    if (const auto error = glz::read<options>(value, *state.saved)) {
                        panic("{} is malformed: {}", narrow(file_.native()), glz::format_error(error, *state.saved));
                    }
                });
            }
        });
    }

    template<typename T>
    void Stored<T>::sync() {
        persistence_.with([this](Persistence& state) {
            auto current = this->snapshot();

            if (current == state.synced) {
                return;
            }

            std::string text{};

            if (const auto error = glz::write<options>(*current, text)) {
                panic("cannot format {}: {}", std::meta::display_string_of(^^T), glz::format_error(error, text));
            }

            if (text != state.saved) {
                files::write(file_, text);
                state.saved = std::move(text);
            }

            state.synced = std::move(current);
        });
    }
}
