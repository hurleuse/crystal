#pragma once

namespace crystal::loader {
    // The functions that stand in for ones the game imports, by the names it imports them under.
    class Imports {
    public:
        template<typename F>
            requires std::is_function_v<F>
        void replace(const std::string_view name, F* const replacement) {
            if (not replacements_.emplace(name, std::bit_cast<std::uintptr_t>(replacement)).second) {
                panic("the import {} is replaced more than once", name);
            }
        }

        // Every static function of Replacements stands in for the import it is named after, which makes a struct
        // with install<Replacements>() calling this a component facet (component/component.hpp).
        template<typename Replacements>
        void replace_all() {
            template for (constexpr auto function : reflect::functions<Replacements>) {
                replace(std::meta::identifier_of(function), &[: function :]);
            }
        }

        [[nodiscard]] std::optional<std::uintptr_t> replacement(const std::string_view name) const {
            return lookup(replacements_, name);
        }

        [[nodiscard]] auto names() const {
            return replacements_ | std::views::keys;
        }

    private:
        std::map<std::string_view, std::uintptr_t> replacements_;
    };

    // Runs a game's executable inside this process and ends the process with the game's exit code. The executable
    // has to load at expected_base, because the addresses a mod knows it by are absolute, and it has to import
    // every name that imports replaces. loaded runs once the game is mapped and its imports are bound, before its
    // entry point.
    //
    // An executable that calls this links crystal::loader, whose object has to lead its link line (CMakeLists.txt).
    [[noreturn]] void run(
        const std::filesystem::path& executable,
        std::uintptr_t expected_base,
        Imports imports,
        void (*loaded)()
    );
}
