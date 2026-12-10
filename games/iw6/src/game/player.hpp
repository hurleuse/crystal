#pragma once

#include <concepts>
#include <cstddef>
#include <functional>
#include <string_view>
#include <utility>

#include "core/bytes.hpp"
#include "core/scheduler.hpp"
#include "game/game.hpp"
#include "game/gsc.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"

namespace crystal::player {
    [[nodiscard]] inline game::Gentity& entity(const std::size_t client) {
        return game::g_entities.get()[client];
    }

    [[nodiscard]] inline std::size_t number(const game::Gentity& player) {
        return static_cast<std::size_t>(player.s.number);
    }

    [[nodiscard]] inline std::size_t local() {
        return static_cast<std::size_t>(game::cg.get()->client_num);
    }

    [[nodiscard]] inline bool is_local(const game::PlayerState& state) {
        return static_cast<std::size_t>(state.client_num) == local();
    }

    [[nodiscard]] inline bool connected(const std::size_t client) {
        const auto* const state = entity(client).client;

        return game::sv_loaded() and state != nullptr and state->sess.connected == game::ClientConnected::connected;
    }

    [[nodiscard]] inline bool alive(const game::Gentity& player) {
        return player.health > 0 and player.client->sess.session_state == game::SessionState::playing;
    }

    [[nodiscard]] constexpr bool crouched(const game::PlayerState& state) {
        using enum game::PmFlags;

        return any_set<ducked>(state.pm_flags) and not any_set<prone, sliding>(state.pm_flags);
    }

    template<std::invocable<game::Gentity&> F>
    void order(const std::size_t client, F task, const scheduler::Duration delay = {}) {
        gsc::post(
            [client, task = std::move(task)] {
                if (connected(client)) {
                    task(entity(client));
                }
            },
            delay
        );
    }

    template<std::invocable<game::Gentity&> F>
    [[nodiscard]] auto ordered(const std::size_t client, F task) {
        return std::bind_front(order<F>, client, std::move(task), scheduler::Duration{});
    }

    template<typename... Parts>
    void call(const std::size_t client, const std::string_view function, Parts... parts) {
        order(client, [function, ...parts = std::move(parts)](game::Gentity& player) {
            gsc::call(player, function, parts...);
        });
    }
}
