#pragma once

#include "core/config.hpp"
#include "game/level.hpp"
#include "game/structs/shared.hpp"
#include "gui/menu/menu.hpp"

namespace crystal {
    struct Settings {
        struct Menu {
            gui::menu::Style style;
            gui::menu::Controls controls;
        };

        struct SafeArea {
            [[=gui::menu::Range{0.5f, 1.0f, 0.01f}]] float horizontal = 1.0f;
            [[=gui::menu::Range{0.5f, 1.0f, 0.01f}]] float vertical = 1.0f;
        };

        struct Bots {
            bool frozen = true;
        };

        struct Killstreaks {
            bool disable_use_waiter;
        };

        struct GameStateOptions {
            bool save_with_location;
            bool load_with_location;
        };

        struct Self {
            bool god_mode;
            [[=gui::menu::Caption{"UFO"}]] bool ufo;
            bool infinite_ammo;
            [[=gui::menu::Caption{"Draw FPS"}]] bool draw_fps;
            SafeArea safe_area;
            [[=gui::menu::hidden]] GameStateOptions game_state;
        };

        enum class Team {
            axis,
            allies,
        };

        struct Game {
            struct Dvars {
                [[=gui::menu::Range{0.1f, 2.0f, 0.1f}]] float timescale = 1.0f;
                [[=gui::menu::Range{50.0f, 2000.0f, 50.0f}]] int gravity = 800;
                [[=gui::menu::Range{0.0f, 1210.0f, 10.0f}]] int speed = 190;
                [[=gui::menu::Range{0.0f, 1000.0f, 10.0f}]] int jump_height = 39;
                [[=gui::menu::Range{0.0f, 30000.0f, 500.0f}]] int knockback = 1000;
                [[=gui::menu::Range{0.0f, 15000.0f, 500.0f}]] int pad_packets = 0;
                [[=gui::menu::Caption{"Ladder Push Velocity"}, =gui::menu::Range{28.0f, 228.0f, 10.0f}]]
                int ladder_push = 128;
                [[=gui::menu::Range{0.0f, 200.0f, 0.1f}]] float back_speed_scale = 0.7f;
                [[=gui::menu::Range{0.0f, 9999.0f, 8.0f}]] int lunge_range = 192;
            };

            struct SolidClips {
                bool item_clip = true;
                bool missile_clip;
                bool vehicle_clip;
                bool shot_clip;
                bool monster_clip;
                bool can_shoot_clip;
                [[=gui::menu::Caption{"AI No Sight"}]] bool ai_no_sight;
            };

            struct Patches {
                bool depatch_bounces;
                bool double_bounces;
                bool all_angle_bounces;
                bool disable_barrier_clips;
                SolidClips solid_clips;
                bool climb_anything;
                bool elevators;
                bool disable_jump_slowdown;
                bool disable_fall_damage;
                bool disable_player_collision;
                bool wallbang_everything;
            };

            struct TimerReset {
                [[=gui::menu::Range{1.0f, 60.0f, 1.0f}]] int reset_at = 5;
                [[=gui::menu::Range{30.0f, 600.0f, 5.0f}]] int reset_to = 150;
            };

            [[=gui::menu::Caption{"Dvar List"}]] Dvars dvars;
            Patches patches;
            TimerReset timer_reset;
            [[=gui::menu::Range{0.0f, 120.0f, 1.0f}]] int grace_period;
            [[=gui::menu::Range{0.0f, 9999.0f, 100.0f}]] int match_bonus;
            [[=gui::menu::hidden]]
            std::optional<std::array<std::int32_t, reflect::enumerators<Team>.size()>> saved_rounds;
        };

        struct Location {
            Vector origin;
            Vector angles;
        };

        struct Player {
            std::string name;
            std::optional<std::string> clan_tag;
            int rank;
            int prestige;
            std::optional<Team> team;
            Location location;
        };

        struct Ammo {
            std::int32_t clip;
            std::int32_t left_clip;
            std::int32_t stock;

            [[nodiscard]] constexpr bool operator==(const Ammo&) const = default;
        };

        struct HeldWeapon {
            std::string weapon;
            Ammo ammo;
        };

        struct Pickup {
            std::string weapon;
            Location location;
            std::array<Ammo, 2> ammo;
        };

        struct Crate {
            std::string drop_type;
            std::string crate_type;
            Location location;
        };

        struct Placed {
            std::string name;
            Location location;
        };

        struct Bomb {
            std::optional<Location> dropped;
        };

        struct Pane {
            std::uint16_t piece;
            std::uint16_t damage;
        };

        struct Scriptable {
            std::uint16_t instance;
            std::uint16_t part;
            std::uint16_t state;
            std::uint16_t health;
        };

        struct ActiveWeapon {
            std::array<game::PlayerActiveWeaponState, std::extent_v<decltype(game::PlayerState::weap_state)>> hands;
            std::int32_t flags;
            std::string selected;
        };

        struct ScriptState {
            std::string loadout;
            std::int32_t kill_count;
            std::string held;
            std::vector<HeldWeapon> weapons;
            std::vector<Crate> crates;
            std::vector<Placed> killstreaks;
            std::optional<std::string> carried;
            std::vector<Placed> equipment;
            std::optional<Bomb> bomb;
        };

        struct EngineState {
            std::optional<ActiveWeapon> active_weapon;
            std::vector<Pickup> pickups;
            std::vector<Pane> glass;
            std::vector<Scriptable> scriptables;
        };

        struct GameState {
            ScriptState script;
            EngineState engine;
        };

        struct Map {
            std::array<std::optional<Player>, game::max_clients> players;
            std::optional<Location> location;
            std::optional<GameState> state;
        };

        using Maps = std::map<std::string, Map, std::less<>>;

        struct Cut {
            game::WeapAnimFiles animation;
            int frame;

            [[nodiscard]] constexpr bool operator==(const Cut&) const = default;
        };

        struct Shax {
            Cut cut;
            std::optional<Cut> prior;
        };

        struct Handling {
            bool instashoot;
            bool double_taps;
            bool sprint_swaps;
            bool always_first_raise;
            bool always_quick_swap;
            bool instaswaps;
        };

        struct Variant {
            Handling handling;
            [[=gui::menu::Caption{"ADS On Fire"}]] bool ads_on_fire;
            std::optional<Shax> shax;
        };

        struct EquipmentAnimations {
            std::optional<game::WeaponAnimNumber> primary_offhand;
            std::optional<game::WeaponAnimNumber> secondary_offhand;
        };

        struct AltGlitch {
            [[=gui::menu::Caption{"Apply To"}]] std::optional<std::string> weapon;
            [[=gui::menu::Caption{"Animations From"}]] std::optional<std::string> animations;
            bool dynamic;
        };

        struct Loaded {
            std::string weapon;
            std::optional<Ammo> ammo;
        };

        // The controller buttons a bind can be put on, by the game's numbers for them.
        enum class Button : std::int32_t {
            dpad_up = std::to_underlying(game::KeyNum::dpad_up),
            dpad_down = std::to_underlying(game::KeyNum::dpad_down),
            dpad_left = std::to_underlying(game::KeyNum::dpad_left),
            dpad_right = std::to_underlying(game::KeyNum::dpad_right),
            left_bumper = std::to_underlying(game::KeyNum::button_lshldr),
            right_bumper = std::to_underlying(game::KeyNum::button_rshldr),
        };

        using Buttons = std::map<std::string, Button, std::less<>>;
        using Value = std::variant<double, std::string>;
        using Edits = std::map<std::string, Value, std::less<>>;

        struct ClassChange {
            enum class Mode {
                specific_class,
                wrap,
            };

            Mode mode = Mode::specific_class;
            std::size_t slot = 1uz;
            std::size_t start = 1uz;
            std::size_t end = 6uz;
        };

        struct Weapons {
            [[=gui::menu::Caption{"All Weapons"}]] Handling all;
            EquipmentAnimations equipment_animations;
            std::map<std::string, Variant, std::less<>> variants;
            std::optional<Loaded> pickup;
            AltGlitch alt_glitch;
        };

        struct Aimbot {
            enum class Mode {
                field_of_view,
                trace,
            };

            [[=gui::menu::Caption{"Aimbot"}]] bool enabled;
            bool mid_air_only;
            Mode mode;
            [[=gui::menu::Caption{"FOV"}, =gui::menu::Range{5.0f, 180.0f, 5.0f}]] int fov = 20;
            [[=gui::menu::Range{50.0f, 3000.0f, 50.0f}]] int distance = 300;
            game::HitLocation hit_location = game::HitLocation::head;
            [[=gui::menu::hidden]] std::optional<std::string> weapon;
        };

        Menu menu;
        Bots bots;
        Self self;
        Buttons binds;
        ClassChange class_change;
        Maps maps;
        Weapons weapons;
        Killstreaks killstreaks;
        std::map<std::string, Edits, std::less<>> weapon_edits;
        std::map<std::string, Edits, std::less<>> attachment_edits;
        Aimbot aimbot;
        Game game;
    };

    extern template class config::Stored<Settings>;

    [[nodiscard]] config::Stored<Settings>& stored_settings();

    template<typename... Parts>
    [[nodiscard]] auto settings() {
        return stored_settings().view<Parts...>();
    }

    void edit_settings(auto&& editor) {
        stored_settings().edit(std::forward<decltype(editor)>(editor));
    }

    // What the settings keep for the map that is loaded: a member of Settings::Map, or what a function finds in it.
    template<typename Kept>
    [[nodiscard]] auto saved_on_map(const Kept kept) {
        const auto& [maps] = settings<Settings::Maps>();

        return lookup(maps, level::map_name()).and_then([&kept](const Settings::Map& map) {
            return std::optional{std::invoke(kept, map)};
        });
    }

    // Changes what the settings keep for the map that is loaded.
    void save_on_map(auto&& editor) {
        edit_settings([&editor](Settings::Maps& maps) {
            std::forward<decltype(editor)>(editor)(maps[std::string{level::map_name()}]);
        });
    }

    template<reflect::PartOf<Settings> Part>
    [[nodiscard]] std::vector<gui::menu::Row> setting_rows() {
        return gui::menu::rows<Part>(stored_settings());
    }

    template<std::meta::info Member>
    [[nodiscard]] gui::menu::Row setting_row() {
        return gui::menu::row<Member>(stored_settings());
    }
}
