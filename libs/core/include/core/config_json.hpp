#pragma once

#include <glaze/json.hpp>

#include "core/config.hpp"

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
    Stored<T>::Stored(std::filesystem::path file) : file_{std::move(file)}, saved_{files::read(file_)} {
        if (saved_) {
            this->edit([this](T& value) {
                if (const auto error = glz::read<options>(value, *saved_)) {
                    panic("{} is malformed: {}", narrow(file_.native()), glz::format_error(error, *saved_));
                }
            });
        }
    }

    template<typename T>
    void Stored<T>::sync() {
        auto current = this->snapshot();

        if (current == synced_) {
            return;
        }

        std::string text{};

        if (const auto error = glz::write<options>(*current, text)) {
            panic("cannot format {}: {}", std::meta::display_string_of(^^T), glz::format_error(error, text));
        }

        if (text != saved_) {
            files::write(file_, text);
            saved_ = std::move(text);
        }

        synced_ = std::move(current);
    }
}
