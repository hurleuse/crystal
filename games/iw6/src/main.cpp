#include <filesystem>
#include <safetyhook.hpp>
#include <utility>
#include <windows.h>

#include "component/component.hpp"
#include "core/error.hpp"
#include "core/log.hpp"
#include "core/module.hpp"
#include "game/game.hpp"
#include "loader/loader.hpp"
#include "mod.hpp"
#include "plan.hpp"

int main() {
    using namespace crystal;

    std::filesystem::current_path(Module::self().path().parent_path());
    log::open_console();
    log::info("{}", mod::title);
    component::run(Stage::post_start);

    // Steam sets this when it launches the game. Without it SteamAPI_RestartAppIfNecessary has Steam start the stock
    // executable instead.
    checked<LastError>(::SetEnvironmentVariableW, L"SteamAppId", L"209170");

    loader::run("iw6mp64_ship.exe", game::image_base.address, std::move(imports), [] {
        static SafetyHookMid unpacked{};

        unpacked = checked(SafetyHookMid::create(::GlobalMemoryStatusEx, +[](safetyhook::Context&) {
            checked(unpacked.disable());
            component::run(Stage::post_unpack);
        }));
    });
}
