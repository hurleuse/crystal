#pragma once

#include <cstddef>
#include <cstdint>

#include "game/structs/assets.hpp"

namespace crystal::game {
    struct DObj;
    struct DObjModel;
    struct EntInfo;
    struct EntityState;
    struct TraceData;
    struct XAnim;
    struct XAnimTree;

    inline constexpr auto max_clients = 18uz;
    inline constexpr auto max_entities = 2048uz;
    inline constexpr auto entity_none = 2047;

    enum class KeyNum : std::int32_t {
        button_a = 1,
        button_b = 2,
        button_x = 3,
        button_y = 4,
        button_lshldr = 5,
        button_rshldr = 6,
        tab = 9,
        enter = 13,
        button_start = 14,
        button_back = 15,
        button_lstick = 16,
        button_rstick = 17,
        button_ltrig = 18,
        button_rtrig = 19,
        dpad_up = 20,
        dpad_down = 21,
        dpad_left = 22,
        dpad_right = 23,
        escape = 27,
        apad_up = 28,
        apad_down = 29,
        apad_left = 30,
        apad_right = 31,
        space = 32,
        backspace = 127,
        command = 150,
        capslock = 151,
        pause = 153,
        up_arrow = 154,
        down_arrow = 155,
        left_arrow = 156,
        right_arrow = 157,
        alt = 158,
        ctrl = 159,
        shift = 160,
        ins = 161,
        del = 162,
        pgdn = 163,
        pgup = 164,
        home = 165,
        end = 166,
        f1 = 167,
        f12 = 178,
        kp_home = 182,
        kp_up_arrow = 183,
        kp_pgup = 184,
        kp_left_arrow = 185,
        kp_5 = 186,
        kp_right_arrow = 187,
        kp_end = 188,
        kp_down_arrow = 189,
        kp_pgdn = 190,
        kp_enter = 191,
        kp_ins = 192,
        kp_del = 193,
        kp_slash = 194,
        kp_minus = 195,
        kp_plus = 196,
        kp_numlock = 197,
        kp_star = 198,
        kp_equals = 199,
        mouse_1 = 200,
        mouse_5 = 204,
        mouse_wheel_down = 205,
        mouse_wheel_up = 206,
    };

    struct WeaponFields {
        std::uint32_t weapon_idx : 8;
        std::uint32_t weapon_variation : 6;
        std::uint32_t weapon_scopes : 3;
        std::uint32_t weapon_under_barrels : 2;
        std::uint32_t weapon_others : 7;
        std::uint32_t scope_variation : 6;
    };

    union Weapon {
        WeaponFields fields;
        std::uint32_t data;
    };

    struct Usercmd {
        std::int32_t server_time;
        std::uint32_t buttons;
        std::int32_t angles[3];
        Weapon weapon;
        Weapon off_hand;
        char forwardmove;
        char rightmove;
        std::uint16_t airburst_mark_distance;
        std::uint16_t melee_charge_ent;
        std::uint8_t melee_charge_dist;
        char selected_loc[2];
        std::uint8_t selected_loc_angle;
        char remote_control_angles[2];
        char remote_control_move[3];
        std::uint32_t sighted_clients_mask;
        std::uint16_t spawn_trace_ent_index;
        std::uint32_t sighted_spawns_mask;
        std::uint32_t partial_sighted_spawns_mask;
    };

    struct PlayerVehicleState {
        std::int32_t entity;
        std::int32_t flags;
        std::int32_t target_entity;
        float origin[3];
        float angles[3];
        float velocity[3];
        float ang_velocity[3];
        float tilt[2];
        float tilt_velocity[2];
        float gun_angles[2];
        std::uint32_t spline_id;
        std::uint32_t spline_node_index;
        float spline_lambda;
        float corridor_speeds[2];
    };

    struct EntityEvent {
        std::int32_t event_type;
        std::int32_t event_parm;
    };

    struct PlayerEvents {
        std::int32_t event_sequence;
        EntityEvent events[4];
        std::int32_t old_event_sequence;
        std::int32_t time_ads_came_up;
    };

    enum class EntityType : std::int32_t {
        player = 1,
        item = 3,
    };

    enum class EntityStateFlags : std::int32_t {
        no_draw = 1 << 5,
        dead = 1 << 18,
    };

    enum class ViewLockTypes : std::int32_t {
        none,
        full,
        weaponjitter,
        playerviewlockcount,
    };

    struct SprintState {
        std::int32_t sprint_button_up_required;
        std::int32_t sprint_delay;
        std::int32_t last_sprint_start;
        std::int32_t last_sprint_end;
        std::int32_t sprint_start_max_length;
    };

    struct CompressedAnimData {
        std::int32_t flags;
        std::int32_t anim_rate;
        std::int32_t distance_in2_d;
        std::int32_t distance_out2_d;
        std::int32_t distance_in_z;
        std::int32_t distance_out_z;
        std::int32_t end_script_anim_table_index;
    };

    struct MantleState {
        float yaw;
        std::int32_t start_pitch;
        std::int32_t trans_index;
        std::int32_t flags;
        std::int32_t start_time;
        float start_position[3];
        CompressedAnimData compressed_anim_data;
    };

    struct SlideState {
        std::int32_t flags;
        std::int32_t no_fric_time;
    };

    enum class WeaponState : std::int32_t {
        ready,
        raising,
        raising_altswitch,
        dropping,
        dropping_quick,
        dropping_alt,
        firing,
        rechambering,
        reloading,
        reloading_interrupt,
        reload_start,
        reload_start_interrupt,
        reload_end,
        melee_wait_for_result,
        melee_fire,
        melee_end,
        offhand_init,
        offhand_prepare,
        offhand_hold,
        offhand_hold_primed,
        offhand_fire,
        offhand_detonate,
        offhand_end,
        detonating,
        sprint_raise,
        sprint_loop,
        sprint_drop,
        stunned_start,
        stunned_loop,
        stunned_end,
        nightvision_wear,
        nightvision_remove,
        mantle_up,
        mantle_over,
        blast_impact,
        slide_in,
        slide_loop,
        slide_out,
    };

    enum class WeaponAnimNumber : std::int32_t {
        idle,
        force_idle,
        attack,
        attack_lastshot,
        rechamber,
        ads_attack,
        ads_attack_lastshot,
        ads_rechamber,
        grenade_prime,
        grenade_prime_ready_to_throw,
        melee_swipe,
        melee_hit,
        melee_fatal,
        melee_miss,
        melee_victim_crouching_hit,
        melee_victim_crouching_fatal,
        melee_victim_crouching_miss,
        drop,
        raise,
        first_raise,
        reload,
        reload_empty,
        reload_start,
        reload_end,
        altswitchfrom,
        altswitchto,
        quick_drop,
        quick_raise,
        empty_drop,
        empty_raise,
        sprint_in,
        sprint_in_cancel,
        sprint_loop,
        sprint_out,
        stunned_start,
        stunned_loop,
        stunned_end,
        hold_fire,
        detonate,
        nightvision_wear,
        nightvision_remove,
        mantle_up_64,
        mantle_up_56,
        mantle_up_48,
        mantle_up_40,
        mantle_up_32,
        mantle_up_24,
        mantle_up_16,
        mantle_over_64,
        mantle_over_56,
        mantle_over_48,
        mantle_over_40,
        mantle_over_32,
        mantle_over_24,
        mantle_over_16,
        blast_impact_front,
        blast_impact_left,
        blast_impact_back,
        blast_impact_right,
        slide_in,
        slide_loop,
        slide_out,
    };

    inline constexpr auto weap_anim_toggle = 0x800;

    struct PlayerActiveWeaponState {
        std::int32_t weap_anim;
        std::int32_t weapon_time;
        std::int32_t weapon_delay;
        std::int32_t weapon_restrict_kick_time;
        WeaponState weapon_state;
        std::int32_t weap_hand_flags;
        std::uint32_t weapon_shot_count;
    };

    struct PlayerEquippedWeaponState {
        bool used_before;
        bool dual_wielding;
        bool in_alt_mode;
        bool needs_rechamber[2];
        std::int32_t zoom_level_index;
        bool thermal_enabled;
        bool hybrid_scope;
    };

    enum class PlayerHandIndex : std::int32_t {
        right,
        left,
        num_weapon_hands,
        default_ = 0,
    };

    struct GlobalAmmo {
        std::uint64_t ammo_type;
        std::int32_t ammo_count;
    };

    struct ClipAmmo {
        std::uint64_t clip_index;
        std::int32_t ammo_count[2];
    };

    struct PlayerWeaponAnimArrays {
        XAnimParts* normal_anim_array[124];
        XAnimParts* alt_anim_array[124];
    };

    enum class PlayerWeaponFlags : std::int32_t {
        using_offhand = 1 << 1,
        alternate = 1 << 14,
        using_offhand_underbarrel = 1 << 19,
    };

    struct PlayerWeaponCommonState {
        Weapon off_hand;
        OffhandClass offhand_primary;
        OffhandClass offhand_secondary;
        Weapon weapon;
        PlayerWeaponFlags weap_flags;
        float f_weapon_pos_frac;
        float aim_spread_scale;
        std::int32_t ads_delay_time;
        std::int32_t spread_override;
        std::int32_t spread_override_state;
        float f_aim_spread_movement_scale;
        PlayerHandIndex last_weapon_hand;
        GlobalAmmo ammo_not_in_clip[15];
        ClipAmmo ammo_in_clip[15];
        std::int32_t weap_lock_flags;
        std::int32_t weap_locked_entnum;
        float weap_locked_pos[3];
        std::int32_t weapon_idle_time;
        Weapon last_stowed_weapon;
        PlayerWeaponAnimArrays weapon_anim_arrays;
    };

    enum class ActionSlotType : std::int32_t {
        donothing,
        specifyweapon,
        altweapontoggle,
        nightvision,
        actionslottypecount,
    };

    struct ActionSlotParamSpecifyWeapon {
        Weapon weapon;
    };

    struct ActionSlotParam {
        ActionSlotParamSpecifyWeapon specify_weapon;
    };

    enum class ObjectiveState : std::int32_t {
        empty,
        active,
        invisible,
        done,
        current,
        failed,
        numstates,
    };

    enum class ObjectiveVisMode : std::int32_t {
        byclient,
        byteam,
        bymask,
    };

    struct ObjectiveVisDataByClient {
        std::int32_t client_num;
        std::int32_t invert;
    };

    union ObjectiveVisData {
        ObjectiveVisDataByClient by_client;
        std::int32_t team_num;
        std::int32_t client_mask;
    };

    struct Objective {
        ObjectiveState state;
        float origin[3];
        std::int32_t ent_num;
        std::int32_t should_rotate;
        ObjectiveVisMode vis_mode;
        ObjectiveVisData vis_data;
        std::int32_t icon;
    };

    enum class HeType : std::int32_t {
        free,
        text,
        value,
        playername,
        material,
        timer_down,
        timer_up,
        timer_static,
        tenths_timer_down,
        tenths_timer_up,
        tenths_timer_static,
        clock_down,
        clock_up,
        waypoint,
        count,
    };

    struct HudelemColorChannels {
        std::uint8_t r;
        std::uint8_t g;
        std::uint8_t b;
        std::uint8_t a;
    };

    union HudelemColor {
        HudelemColorChannels channels;
        std::int32_t rgba;
    };

    struct Hudelem {
        HeType type;
        float x;
        float y;
        float z;
        std::int32_t target_ent_num;
        float font_scale;
        float from_font_scale;
        std::int32_t font_scale_start_time;
        std::int32_t font_scale_time;
        std::int32_t font;
        std::int32_t align_org;
        std::int32_t align_screen;
        HudelemColor color;
        HudelemColor from_color;
        std::int32_t fade_start_time;
        std::int32_t fade_time;
        std::int32_t label;
        std::int32_t width;
        std::int32_t height;
        std::int32_t material_index;
        std::int32_t from_width;
        std::int32_t from_height;
        std::int32_t scale_start_time;
        std::int32_t scale_time;
        float from_x;
        float from_y;
        std::int32_t from_align_org;
        std::int32_t from_align_screen;
        std::int32_t move_start_time;
        std::int32_t move_time;
        std::int32_t time;
        std::int32_t duration;
        float value;
        std::int32_t text;
        float sort;
        HudelemColor glow_color;
        std::int32_t fx_birth_time;
        std::int32_t fx_letter_time;
        std::int32_t fx_decay_start_time;
        std::int32_t fx_decay_duration;
        std::int32_t sound_id;
        std::int32_t flags;
    };

    struct PlayerStateHud {
        Hudelem current[30];
        Hudelem archival[15];
    };

    union OmnvarValue {
        bool enabled;
        std::int32_t integer;
        std::uint32_t time;
        float value;
        std::uint32_t ncs_string;
    };

    struct OmnvarData {
        std::uint32_t time_modified;
        OmnvarValue current;
    };

    struct ClientOutlineData {
        std::uint32_t bits[4];
    };

    struct HudDataFields {
        std::uint32_t i_head_icon : 4;
        std::uint32_t i_head_icon_team : 2;
        std::uint32_t hud_outline_info : 5;
        std::uint32_t padding : 21;
    };

    union HudData {
        HudDataFields fields;
        std::uint32_t data;
    };

    enum class PmType : std::int32_t {
        normal,
        normal_linked,
        noclip,
        ufo,
        mpviewer,
        spectator,
        intermission,
        dead,
        dead_linked,
    };

    enum class PmFlags : std::int32_t {
        prone = 1 << 0,
        ducked = 1 << 1,
        mantle = 1 << 2,
        ladder = 1 << 3,
        sprinting = 1 << 14,
        melee_charge = 1 << 16,
        sliding = 1 << 20,
    };

    struct PlayerState {
        std::int32_t command_time;
        PmType pm_type;
        std::int32_t pm_time;
        PmFlags pm_flags;
        std::int32_t other_flags;
        std::int32_t link_flags;
        std::int32_t bob_cycle;
        float origin[3];
        float velocity[3];
        std::int32_t grenade_time_left;
        std::int32_t throwback_grenade_owner;
        std::int32_t throwback_grenade_time_left;
        Weapon throwback_weapon;
        std::int32_t moving_platform_entity;
        std::int32_t remote_eyes_ent;
        std::int32_t remote_eyes_tagname;
        std::int32_t remote_control_ent;
        std::int32_t remote_turret_ent;
        std::int32_t foliage_sound_time;
        std::int32_t gravity;
        std::int32_t speed;
        float delta_angles[3];
        std::int32_t ground_entity_num;
        float v_ladder_vec[3];
        std::int32_t jump_time;
        float jump_origin_z;
        std::int32_t legs_timer;
        std::int32_t legs_anim;
        std::int32_t torso_timer;
        std::int32_t torso_anim;
        std::int32_t anim_move_type;
        std::int32_t damage_timer;
        std::int32_t damage_duration;
        std::int32_t flinch;
        std::int32_t movement_dir;
        std::int32_t turn_start_time;
        std::int32_t turn_direction;
        std::int32_t turn_remaining;
        std::int32_t corpse_index;
        PlayerVehicleState vehicle_state;
        EntityStateFlags e_flags;
        PlayerEvents pe;
        std::int32_t unpredictable_event_sequence;
        std::int32_t unpredictable_event_sequence_old;
        EntityEvent unpredictable_events[4];
        std::int32_t client_num;
        std::int32_t viewmodel_index;
        float viewangles[3];
        std::int32_t view_height_target;
        float view_height_current;
        std::int32_t view_height_lerp_time;
        std::int32_t view_height_lerp_target;
        std::int32_t view_height_lerp_down;
        float view_angle_clamp_base[2];
        float view_angle_clamp_range[2];
        std::int32_t damage_event;
        std::int32_t damage_yaw;
        std::int32_t damage_pitch;
        std::int32_t damage_count;
        std::int32_t damage_flags;
        std::int32_t stats[4];
        float prone_direction;
        float prone_direction_pitch;
        float prone_torso_pitch;
        ViewLockTypes viewlocked;
        std::int32_t viewlocked_ent_num;
        float link_angles[3];
        float link_weapon_angles[3];
        std::int32_t link_weapon_ent;
        std::int32_t loop_sound;
        std::int32_t ground_ref_ent;
        std::int32_t cursor_hint;
        std::uint32_t cursor_hint_string;
        std::int32_t cursor_hint_ent_index;
        std::int32_t cursor_hint_dual_wield;
        std::int32_t i_compass_player_info;
        std::int32_t radar_enabled;
        std::int32_t radar_blocked;
        std::int32_t radar_mode;
        std::int32_t radar_strength;
        std::int32_t radar_show_enemy_direction;
        std::int32_t sighted_enemy_players_mask;
        std::int32_t location_selection_info;
        SprintState sprint_state;
        float hold_breath_scale;
        std::int32_t hold_breath_timer;
        float move_speed_scale_multiplier;
        float grenade_cook_scale;
        MantleState mantle_state;
        SlideState slide_state;
        float leanf;
        PlayerActiveWeaponState weap_state[2];
        Weapon weapons_equipped[15];
        PlayerEquippedWeaponState weap_equipped_data[15];
        PlayerWeaponCommonState weap_common;
        std::int32_t melee_charge_dist;
        std::int32_t melee_charge_time;
        std::int32_t melee_charge_ent;
        std::int32_t melee_server_result;
        std::uint32_t airburst_mark_distance;
        std::uint32_t perks[2];
        std::uint32_t perk_slots[9];
        ActionSlotType action_slot_type[7];
        ActionSlotParam action_slot_param[7];
        std::int32_t weapon_hud_icon_overrides[9];
        std::int32_t shellshock_index;
        std::int32_t shellshock_time;
        std::int32_t shellshock_duration;
        float view_kick_scale;
        float dof_near_start;
        float dof_near_end;
        float dof_far_start;
        float dof_far_end;
        float dof_near_blur;
        float dof_far_blur;
        float dof_viewmodel_start;
        float dof_viewmodel_end;
        Objective objective[32];
        std::int32_t delta_time;
        std::int32_t kill_cam_entity;
        std::int32_t kill_cam_look_at_entity;
        std::int32_t kill_cam_client_num;
        PlayerStateHud hud;
        OmnvarData rxv_omnvars[48];
        std::uint32_t part_bits[8];
        std::int32_t recoil_scale;
        std::int32_t stun_time;
        std::int32_t cloth_type;
        ClientOutlineData outline_data;
        HudData hud_data;
    };

    enum class Contents : std::int32_t {
        can_shoot_clip = 1 << 6,
        missile_clip = 1 << 7,
        vehicle_clip = 1 << 9,
        item_clip = 1 << 10,
        ai_no_sight = 1 << 12,
        shot_clip = 1 << 13,
        player_clip = 1 << 16,
        monster_clip = 1 << 17,
        body = 1 << 25,
    };

    struct Pmove {
        PlayerState* ps;
        Usercmd cmd;
        Usercmd oldcmd;
        Contents tracemask;
        std::int32_t numtouch;
        std::int32_t touchents[32];
        Bounds bounds;
        float speed;
        std::int32_t contact_entity;
        std::int32_t prone_change;
        bool mantle_started;
        float mantle_end_pos[3];
        std::int32_t mantle_duration;
        float melee_ent_origin[3];
        float melee_ent_velocity[3];
        std::int32_t view_change_time;
        float view_change;
        float f_torso_pitch;
        float f_waist_pitch;
        std::int32_t remote_turret_fire_time;
        std::int32_t last_update_cmd_server_time;
        std::uint32_t ground_surface_type;
        std::uint8_t handler;
    };

    enum class TraceHitType : std::int32_t {
        none,
        entity,
        dynent_model,
        dynent_brush,
        glass,
    };

    enum class SurfFlags : std::int32_t {
        no_damage = 1 << 0,
        ladder = 1 << 3,
    };

    inline constexpr auto surface_type_shift = 20;

    enum class HitLocation : std::int32_t {
        head = 2,
        neck,
        torso_upper,
        torso_lower,
        right_arm_upper,
        left_arm_upper,
        right_arm_lower,
        left_arm_lower,
        right_hand,
        left_hand,
        right_leg_upper,
        left_leg_upper,
        right_leg_lower,
        left_leg_lower,
        right_foot,
        left_foot,
    };

    struct Trace {
        float fraction;
        float normal[3];
        SurfFlags surface_flags;
        Contents contents;
        TraceHitType hit_type;
        std::uint16_t hit_id;
        std::uint16_t model_index;
        ScrString part_name;
        std::uint16_t part_group;
        bool allsolid;
        bool startsolid;
        bool walkable;
        bool get_penetration;
        bool remove_pitch_and_roll_rotations;
    };

    struct BulletFireParams {
        std::int32_t weapon_ent_index;
        std::int32_t ignore_ent_index;
        float damage_multiplier;
        std::int32_t method_of_death;
        bool no_ricochet;
        float orig_start[3];
        float start[3];
        float end[3];
        float dir[3];
    };

    struct BulletTraceResults {
        Trace trace;
        void* hit_ent;
        float hit_pos[3];
        bool ignore_hit_ent;
        std::int32_t depth_surface_type;
        std::int32_t hit_client_num;
    };

    struct Pml {
        float forward[3];
        float right[3];
        float up[3];
        float frametime;
        std::int32_t msec;
        std::int32_t walking;
        std::int32_t ground_plane;
        std::int32_t almost_ground_plane;
        Trace ground_trace;
        float impact_speed;
        float previous_origin[3];
        float previous_velocity[3];
        float wishdir[3];
        std::uint32_t holdrand;
        float platform_up[3];
        std::int32_t flinch;
        std::int32_t turning;
    };

    enum class LocalClientNum : std::int32_t {
        invalid = -1,
        client_0,
    };

    struct PmoveHandler {
        void (*trace)(
            Trace*,
            const float*,
            const float*,
            const Bounds*,
            std::int32_t,
            std::int32_t,
            const TraceData*
        );
        std::int32_t (*entinfo)(std::int32_t, std::int32_t, EntInfo*);
        std::int32_t (*entity_origin)(LocalClientNum, std::int32_t, float*);
        std::int32_t (*entity_velocity)(LocalClientNum, std::int32_t, float*);
        std::int32_t (*entity_world_tag_position)(LocalClientNum, std::int32_t, ScrString, float*);
        void (*player_event)(std::int32_t, std::int32_t);
        Weapon (*player_turret)(const PlayerState*, LocalClientNum);
        const EntityState* (*entity_state)(LocalClientNum, std::int32_t);
        void (*bot_stuck_check)(const float*, const float*, const PlayerState*, float, std::int32_t);
    };

    enum class TrType : std::int32_t {
        stationary,
        interpolate,
        linear,
        linear_stop,
        sine,
        gravity,
        low_gravity,
        accelerate,
        decelerate,
        physics,
        animated_mover,
        first_ragdoll,
        ragdoll = 11,
        ragdoll_gravity,
        ragdoll_interpolate,
        last_ragdoll = 13,
        num_trtypes,
    };

    struct Trajectory {
        TrType tr_type;
        std::int32_t tr_time;
        std::int32_t tr_duration;
        float tr_base[3];
        float tr_delta[3];
    };

    struct LerpEntityStateTurret {
        float gun_angles[3];
        std::int32_t last_barrel_rot_change_time;
        std::uint16_t last_barrel_rot_change_rate;
        std::uint16_t last_heat_change_level;
        std::int32_t last_heat_change_time;
        bool is_barrel_rotating;
        bool is_overheat;
        bool is_heating_up;
    };

    struct LerpEntityStateLoopFx {
        float cull_dist;
        std::int32_t period;
    };

    struct LerpEntityStatePrimaryLight {
        std::uint8_t color_and_exp[4];
        float intensity;
        float radius;
        float cos_half_fov_outer;
        float cos_half_fov_inner;
    };

    struct LerpEntityStatePlayer {
        std::int32_t movement_dir;
        float lerp_lean;
        float torso_pitch;
        float waist_pitch;
        Weapon offhand_weapon;
        Weapon stowed_weapon;
        std::int32_t last_spawn_time;
    };

    struct LerpEntityStateAgentCorpse {
        std::int32_t model_index;
        std::int32_t attach_models[3];
        std::int32_t attach_tags[3];
    };

    struct LerpEntityStateVehicle {
        std::uint32_t indices;
        std::uint32_t flags;
        float body_pitch;
        float body_roll;
        float steer_yaw;
        float gun_pitch;
        float gun_yaw;
    };

    struct LerpEntityStatePlane {
        std::int32_t owner_num;
        std::int32_t enemy_icon;
        std::int32_t friend_icon;
    };

    enum class MissileFlightMode : std::int32_t {
        top,
        direct,
        count,
    };

    struct LerpEntityStateMissile {
        std::int32_t launch_time;
        MissileFlightMode flight_mode;
        std::int32_t flags;
    };

    struct LerpEntityStateSoundBlend {
        float lerp;
    };

    struct LerpEntityStateBulletHit {
        float start[3];
    };

    struct LerpEntityStateEarthquake {
        float scale;
        float radius;
        std::int32_t duration;
    };

    struct LerpEntityStateCustomExplode {
        std::int32_t start_time;
    };

    struct LerpEntityStateExplosion {
        float inner_radius;
        float outer_radius;
        float magnitude;
    };

    struct LerpEntityStateExplosionJolt {
        float inner_radius;
        float outer_radius;
        float impulse[3];
    };

    struct LerpEntityStatePhysicsJitter {
        float inner_radius;
        float outer_radius;
        float min_displacement;
        float max_displacement;
    };

    struct LerpEntityStatePhysicsImpactSnd {
        std::int32_t snd_class;
        float impact_momentum;
    };

    struct LerpEntityStateRadiusDamage {
        float range;
        std::int32_t damage_min;
        std::int32_t damage_max;
    };

    struct LerpEntityStateScriptMover {
        std::int32_t ent_to_take_marks_from;
        std::int32_t x_model_index;
        std::int32_t anim_index;
        std::int32_t anim_time;
    };

    struct LerpEntityStateAnonymous {
        std::int32_t data[7];
    };

    union LerpEntityStateTypeUnion {
        LerpEntityStateTurret turret;
        LerpEntityStateLoopFx loop_fx;
        LerpEntityStatePrimaryLight primary_light;
        LerpEntityStatePlayer player;
        LerpEntityStateAgentCorpse agent_corpse;
        LerpEntityStateVehicle vehicle;
        LerpEntityStatePlane plane;
        LerpEntityStateMissile missile;
        LerpEntityStateSoundBlend sound_blend;
        LerpEntityStateBulletHit bullet_hit;
        LerpEntityStateEarthquake earthquake;
        LerpEntityStateCustomExplode custom_explode;
        LerpEntityStateExplosion explosion;
        LerpEntityStateExplosionJolt explosion_jolt;
        LerpEntityStatePhysicsJitter physics_jitter;
        LerpEntityStatePhysicsImpactSnd physics_impact_snd;
        LerpEntityStateRadiusDamage radius_damage;
        LerpEntityStateScriptMover script_mover;
        LerpEntityStateAnonymous anonymous;
    };

    struct LerpEntityState {
        EntityStateFlags e_flags;
        Trajectory pos;
        Trajectory apos;
        LerpEntityStateTypeUnion u;
    };

    struct StaticEntityStatePlayer {
        std::int32_t player_flags;
    };

    struct StaticEntityStateVehicle {
        std::int32_t player_index;
    };

    struct StaticEntityStateTurret {
        bool is_being_carried;
    };

    struct StaticEntityStateMover {
        std::uint32_t scriptable_index;
    };

    struct StaticEntityStateAgentCorpse {
        Weapon stowed_weapon;
    };

    struct StaticEntityStateFX {
        std::int32_t kill_effect_def;
    };

    struct StaticEntityStateAnonymous {
        std::int32_t data[1];
    };

    union StaticEntityStateTypeUnion {
        StaticEntityStatePlayer player;
        StaticEntityStateVehicle vehicle;
        StaticEntityStateTurret turret;
        StaticEntityStateMover mover;
        StaticEntityStateAgentCorpse agent_corpse;
        StaticEntityStateFX fx;
        StaticEntityStateAnonymous anonymous;
    };

    union EntityStateIndex {
        std::int32_t brush_model;
        std::int32_t trigger_model;
        std::int32_t xmodel;
        std::int32_t primary_light;
    };

    struct SelectAnim {
        std::uint32_t using_anim_state : 1;
        std::uint32_t padding : 31;
    };

    struct StateAnim {
        std::uint32_t using_anim_state : 1;
        std::uint32_t anim_state : 7;
        std::uint32_t anim_entry : 5;
        std::uint32_t anim_class : 3;
        std::uint32_t padding : 16;
    };

    struct BodyAnim {
        std::uint32_t using_anim_state : 1;
        std::uint32_t packed_torso_anim : 9;
        std::uint32_t packed_legs_anim : 11;
        std::uint32_t padding : 11;
    };

    struct AnimInfo {
        std::int32_t anim_time;
        union {
            SelectAnim select_anim;
            StateAnim state_anim;
            BodyAnim body_anim;
            std::uint32_t anim_data;
        };
    };

    union EntityStateUn1 {
        std::int32_t event_parm2;
        std::uint32_t hint_string;
        std::int32_t fx_id;
    };

    union EntityStateUn2 {
        std::int32_t hint_type;
        std::int32_t vehicle_x_model;
        float anim_rate;
    };

    struct ClientLinkInfo {
        std::uint32_t parent_id : 11;
        std::uint32_t bone_index : 8;
        std::uint32_t flags : 2;
        std::uint32_t padding : 11;
    };

    struct EntityState {
        std::int32_t number;
        EntityType e_type;
        LerpEntityState lerp;
        StaticEntityStateTypeUnion static_state;
        std::int32_t time2;
        std::int32_t other_entity_num;
        std::int32_t attacker_entity_num;
        std::int32_t ground_entity_num;
        std::int32_t loop_sound;
        std::int32_t surf_type;
        EntityStateIndex index;
        std::int32_t client_num;
        HudData hud_data;
        std::int32_t solid;
        std::uint32_t event_parm;
        std::int32_t event_sequence;
        EntityEvent events[4];
        Weapon weapon;
        std::int32_t in_alt_weapon_mode;
        AnimInfo anim_info;
        EntityStateUn1 un1;
        EntityStateUn2 un2;
        ClientLinkInfo client_link_info;
        std::uint32_t part_bits[8];
        std::int32_t client_mask[1];
        std::uint32_t pad[1];
    };

    enum class Team : std::int32_t {
        free,
        bad = 0,
        axis,
        allies,
        spectator,
        num_teams,
    };

    struct RootMotionInfo {
        std::int32_t start_time;
        float start_position[3];
        float yaw;
    };

    struct ClientCustomizationInfo {
        std::uint32_t model_index[3];
    };

    struct ClientState {
        std::int32_t client_index;
        Team team;
        std::int32_t modelindex;
        std::int32_t dual_wielding;
        std::int32_t attach_model_index[6];
        std::int32_t attach_tag_index[6];
        char name[16];
        std::int32_t rank;
        std::int32_t prestige;
        std::int32_t nameplate_friendly_index;
        std::int32_t nameplate_enemy_index;
        std::uint32_t perks[2];
        RootMotionInfo root_motion;
        CompressedAnimData compressed_anim_data;
        std::int32_t melee_charge_ent;
        std::int32_t voice_connectivity_bits;
        std::uint32_t player_card_patch;
        std::uint32_t player_card_background;
        std::uint32_t use_elite_clan_tag;
        char elite_clan_tag_text[8];
        std::int32_t elite_clan_level;
        std::uint32_t elite_clan_id_high;
        std::uint32_t elite_clan_id_low;
        std::uint32_t is_private_party_host;
        std::uint32_t is_mlg_spectator;
        ClientCustomizationInfo customization;
        std::int32_t game_extrainfo;
    };

    struct WeaponParms {
        float forward[3];
        float right[3];
        float up[3];
        float muzzle_trace[3];
        float gun_forward[3];
        Weapon weapon;
        bool is_alternate;
        const WeaponDef* weap_def;
        const WeaponCompleteDef* weap_complete_def;
    };

    struct ViewState {
        PlayerState* ps;
        std::int32_t damage_time;
        std::int32_t time;
        float v_dmg_pitch;
        float v_dmg_roll;
        float xyspeed;
        float frametime;
        float f_last_idle_factor;
    };

    struct WeaponMovementState {
        const PlayerState* ps;
        float xyspeed;
        float frametime;
        float f_last_idle_factor;
        std::int32_t time;
        std::int32_t damage_time;
        float v_dmg_pitch;
        float v_dmg_roll;
        float base_angles[3];
        float base_origin[3];
        float recoil_angles[3];
        float recoil_speed[3];
        float sway_angles[3];
        float sway_origin[3];
        float sway_view_angles[3];
        float bob_angles[3];
        std::int32_t shell_shock_start;
        std::int32_t shell_shock_duration;
        std::int32_t shell_shock_fade_time;
    };

    struct Animation {
        char* name;
        std::int64_t movetype;
        float move_speed;
        std::int32_t name_hash;
        std::int32_t flags;
        std::int16_t initial_lerp;
        std::uint16_t duration;
        std::uint16_t local_melee_victim_anim_index;
        std::uint8_t note_type;
        std::uint8_t aim_set;
        std::uint8_t lean_set;
        std::uint8_t turns;
        std::uint8_t twitches;
        std::uint8_t sync_group;
    };

    struct ScrAnimtree {
        XAnim* anims;
    };

    struct AimAnimSet {
        std::uint16_t aim_parent;
        std::uint16_t aim_1;
        std::uint16_t aim_2;
        std::uint16_t aim_3;
        std::uint16_t aim_4;
        std::uint16_t aim_6;
        std::uint16_t aim_7;
        std::uint16_t aim_8;
        std::uint16_t aim_9;
    };

    struct AnimScriptData {
        Animation animations[1640];
        std::uint32_t num_animations;
        std::byte unknown_10044[209140];
        ScrAnimtree anim_tree;
        std::uint16_t torso_anim;
        std::uint16_t legs_anim;
        std::uint16_t code_anim;
        AimAnimSet stndrd_aim_anims;
        AimAnimSet strafe_aim_anims;
        std::uint16_t lean_parent;
        std::uint16_t lean_left;
        std::uint16_t lean_right;
        std::int16_t torso_anim_pack_map[1640];
        std::int16_t torso_anim_unpack_map[256];
        std::int16_t legs_anim_pack_map[1640];
        std::int16_t legs_anim_unpack_map[1024];
    };

    struct ScrAnimHandle {
        std::uint16_t index;
        std::uint16_t tree;
    };

    struct ScrAnim {
        union {
            ScrAnimHandle handle;
            const char* link_pointer;
        };
    };

    struct BgsGenericHuman {
        ScrAnimtree tree;
        ScrAnim torso;
        ScrAnim legs;
        ScrAnim stndrd_aim_parent;
        ScrAnim stndrd_aim_1;
        ScrAnim stndrd_aim_2;
        ScrAnim stndrd_aim_3;
        ScrAnim stndrd_aim_4;
        ScrAnim stndrd_aim_6;
        ScrAnim stndrd_aim_7;
        ScrAnim stndrd_aim_8;
        ScrAnim stndrd_aim_9;
        ScrAnim strafe_aim_parent;
        ScrAnim strafe_aim_1;
        ScrAnim strafe_aim_2;
        ScrAnim strafe_aim_3;
        ScrAnim strafe_aim_4;
        ScrAnim strafe_aim_6;
        ScrAnim strafe_aim_7;
        ScrAnim strafe_aim_8;
        ScrAnim strafe_aim_9;
        ScrAnim lean_parent;
        ScrAnim lean_left;
        ScrAnim lean_right;
    };

    struct LerpFrame {
        float yaw_angle;
        std::int32_t yawing;
        float pitch_angle;
        std::int32_t pitching;
        std::int32_t animation_number;
        Animation* animation;
        std::int32_t animation_time;
        float old_frame_pos[3];
        float prev_moving_platform_origin[3];
        float prev_moving_platform_angles[3];
        float anim_speed_scale;
        std::int32_t old_frame_snapshot_time;
        bool moving_platform_origin_valid;
    };

    struct PlayerAnimState {
        std::uint32_t legs_anim;
        std::uint32_t torso_anim;
    };

    struct CharacterAnimState {
        std::uint16_t anim_class;
        std::uint16_t anim_state;
        std::uint16_t anim_entry;
        std::uint16_t anim_aim_root;
        std::int32_t anim_time;
    };

    struct CharacterAnimData {
        std::int32_t flags;
        float anim_rate;
        float distance_in2_d;
        float distance_out2_d;
        float distance_in_z;
        float distance_out_z;
        std::int32_t end_script_anim_table_index;
    };

    struct ClientControllers {
        float angles[4][3];
        float tag_origin_angles[3];
        float tag_origin_offset[3];
    };

    struct NameplateMedia {
        Material* friendly;
        Material* enemy;
    };

    struct NameplateSet {
        std::uint8_t friendly_index;
        std::uint8_t enemy_index;
        std::uint8_t prev_friendly_index;
        std::uint8_t prev_enemy_index;
        NameplateMedia media[2];
    };

    struct CharacterInfo {
        std::int32_t entity_num;
        std::int32_t info_valid;
        std::int32_t next_valid;
        Team team;
        Team oldteam;
        std::uint32_t perks[2];
        char model[64];
        char attach_model_names[6][64];
        char attach_tag_names[6][64];
        std::uint32_t part_bits[8];
        std::int32_t left_hand_gun;
        std::int32_t dobj_dirty;
        Weapon i_d_obj_weapon;
        bool weapon_not_visible;
        bool hide_weapon;
        bool hide_left_hand_weapon;
        bool hide_rocket;
        bool using_knife;
        bool using_thrown_weapon;
        bool using_killstreak_trigger;
        bool knife_in_right_hand;
        XAnimTree* p_x_anim_tree;
        LerpFrame legs;
        LerpFrame torso;
        float legs_yaw_turn_timer;
        std::int32_t legs_yaw_turn_direction;
        std::int32_t legs_predicting_for_this_anim;
        std::int32_t is_local_melee_victim;
        float lerp_move_dir;
        float lerp_lean;
        float player_angles[3];
        std::int32_t using_anim_state;
        std::int32_t anim_tree_dirty;
        union {
            PlayerAnimState player_anim;
            CharacterAnimState character_anim;
        };
        float f_torso_pitch;
        float f_waist_pitch;
        RootMotionInfo root_motion;
        std::int32_t root_motion_received_time;
        CharacterAnimData anim_data;
        std::int32_t melee_charge_ent;
        ClientControllers control;
        std::uint32_t client_conditions[17][2];
        std::int32_t stance_transition_time;
        std::int32_t dual_wielding;
        std::int32_t is_female;
        NameplateSet nameplate_set;
        std::int32_t emissive_blend_start;
        std::int32_t emissive_blend_duration;
        float emissive_blend_start_strength;
        float emissive_blend_target_strength;
    };

    struct ClientInfo {
        std::int32_t client_num;
        char name[16];
        std::int32_t rank_mp;
        std::int32_t prestige_mp;
        std::int32_t rank_alien;
        std::int32_t prestige_alien;
        char clan_abbrev[8];
        std::int32_t location;
        std::int32_t health;
        std::uint32_t player_card_patch;
        std::uint32_t player_card_background;
        std::uint8_t use_elite_clan_tag;
        char elite_clan_tag_text[5];
        std::int32_t elite_clan_level;
        ClientCustomizationInfo customization;
        std::int32_t game_extrainfo;
        std::uint64_t unknown_58;
        std::uint64_t unknown_60;
        std::uint64_t unknown_68;
    };

    struct Bgs {
        AnimScriptData anim_script_data;
        BgsGenericHuman generic_human;
        ScrAnimtree anim_class_trees[16];
        std::int32_t time;
        std::int32_t delta_time;
        std::int32_t latest_snapshot_time;
        std::int32_t frametime;
        std::int32_t anim_user;
        XModel* (*get_x_model)(const char*);
        DObj* (*create_d_obj)(
            DObjModel*,
            std::uint16_t,
            XAnimTree*,
            std::int32_t,
            LocalClientNum,
            std::int32_t
        );
        std::uint16_t (*attach_weapon)(
            DObjModel*,
            std::uint16_t,
            CharacterInfo*,
            const Weapon,
            const Weapon,
            std::int32_t*,
            std::int32_t*,
            const std::uint32_t*
        );
        void* unknown_45680;
        void (*safe_d_obj_free)(std::int32_t, LocalClientNum);
        std::int32_t (*get_origin)(LocalClientNum, std::int32_t, float*);
        std::int32_t (*get_angles)(LocalClientNum, std::int32_t, float*);
        DObj* (*get_d_obj)(std::int32_t, LocalClientNum);
        void* (*alloc_x_anim)(std::uint32_t);
        CharacterInfo characterinfo[42];
        ClientInfo clientinfo[max_clients];
    };

    enum class Netsrc : std::int32_t {
        client1,
        server,
    };

    enum class Netadrtype : std::int32_t {
        bot,
        bad,
        loopback,
        broadcast,
        ip,
    };

    struct Netadr {
        Netadrtype type;
        std::uint8_t ip[4];
        std::uint16_t port;
        std::uint32_t addr_handle_index;
    };

    struct NetProfilePacket {
        std::int32_t i_time;
        std::int32_t i_size;
        std::int32_t b_fragment;
    };

    struct NetProfileStream {
        NetProfilePacket packets[60];
        std::int32_t i_curr_packet;
        std::int32_t i_bytes_per_second;
        std::int32_t i_last_bps_calc_time;
        std::int32_t i_counted_packets;
        std::int32_t i_counted_fragments;
        std::int32_t i_fragment_percentage;
        std::int32_t i_largest_packet;
        std::int32_t i_smallest_packet;
    };

    struct NetProfileInfo {
        NetProfileStream send;
        NetProfileStream recieve;
    };

    struct Msg {
        std::int32_t overflowed;
        std::int32_t read_only;
        std::uint8_t* data;
        std::uint8_t* split_data;
        std::int32_t maxsize;
        std::int32_t cursize;
        std::int32_t split_size;
        std::int32_t readcount;
        std::int32_t bit;
        std::int32_t last_entity_ref;
        std::int32_t use_zlib;
        std::byte unknown_34[4];
    };

    struct Netchan {
        std::int32_t outgoing_sequence;
        Netsrc sock;
        std::int32_t dropped;
        std::int32_t incoming_sequence;
        Netadr remote_address;
        std::int32_t qport;
        std::int32_t fragment_sequence;
        std::int32_t fragment_length;
        std::uint8_t* fragment_buffer;
        std::int32_t fragment_buffer_size;
        std::int32_t unsent_fragments;
        std::int32_t unsent_fragment_start;
        std::int32_t unsent_length;
        std::uint8_t* unsent_buffer;
        std::int32_t unsent_buffer_size;
        NetProfileInfo prof;
    };

    struct ScoreInfo {
        std::uint16_t ping;
        std::uint8_t status;
        std::uint16_t score;
        std::uint16_t kills;
        std::uint16_t deaths;
        std::uint16_t assists;
        std::uint16_t extrascore0;
        std::uint16_t extrascore1;
        std::uint16_t adrenaline;
    };

    struct ScoreboardInfo {
        std::int32_t team_scores[2];
        ScoreInfo client_scores[max_clients];
    };

    struct ArchivedEntityShared {
        std::int32_t sv_flags;
        Bounds abs_box;
    };

    struct ArchivedEntity {
        EntityState s;
        ArchivedEntityShared r;
    };

    struct AgentState {
        std::int32_t entity_num;
        Team team;
        std::int32_t modelindex;
        std::int32_t dual_wielding;
        std::int32_t attach_model_index[6];
        std::int32_t attach_tag_index[6];
        std::int32_t nameplate_friendly_index;
        std::int32_t nameplate_enemy_index;
        std::uint32_t perks[2];
        RootMotionInfo root_motion;
        CompressedAnimData compressed_anim_data;
        std::int32_t melee_charge_ent;
        std::int32_t name;
    };

    struct ScriptableWorld {
        std::uint16_t part_count;
        std::uint32_t data[124];
    };

    static_assert(sizeof(WeaponFields) == 4);
    static_assert(sizeof(Weapon) == 4);
    static_assert(sizeof(Usercmd) == 60 and offsetof(Usercmd, partial_sighted_spawns_mask) == 56);
    static_assert(sizeof(PlayerVehicleState) == 104 and offsetof(PlayerVehicleState, corridor_speeds) == 96);
    static_assert(sizeof(EntityEvent) == 8 and offsetof(EntityEvent, event_parm) == 4);
    static_assert(sizeof(PlayerEvents) == 44 and offsetof(PlayerEvents, time_ads_came_up) == 40);
    static_assert(sizeof(SprintState) == 20 and offsetof(SprintState, sprint_start_max_length) == 16);
    static_assert(sizeof(CompressedAnimData) == 28 and offsetof(CompressedAnimData, end_script_anim_table_index) == 24);
    static_assert(sizeof(MantleState) == 60 and offsetof(MantleState, compressed_anim_data) == 32);
    static_assert(sizeof(SlideState) == 8 and offsetof(SlideState, no_fric_time) == 4);
    static_assert(sizeof(PlayerActiveWeaponState) == 28 and offsetof(PlayerActiveWeaponState, weapon_shot_count) == 24);
    static_assert(sizeof(PlayerEquippedWeaponState) == 16 and offsetof(PlayerEquippedWeaponState, hybrid_scope) == 13);
    static_assert(sizeof(GlobalAmmo) == 16 and offsetof(GlobalAmmo, ammo_count) == 8);
    static_assert(sizeof(ClipAmmo) == 16 and offsetof(ClipAmmo, ammo_count) == 8);
    static_assert(sizeof(PlayerWeaponAnimArrays) == 1984 and offsetof(PlayerWeaponAnimArrays, alt_anim_array) == 992);
    static_assert(
        sizeof(PlayerWeaponCommonState) == 2544 and offsetof(PlayerWeaponCommonState, weapon_anim_arrays) == 560
    );
    static_assert(sizeof(ActionSlotParamSpecifyWeapon) == 4);
    static_assert(sizeof(ActionSlotParam) == 4);
    static_assert(sizeof(ObjectiveVisDataByClient) == 8 and offsetof(ObjectiveVisDataByClient, invert) == 4);
    static_assert(sizeof(ObjectiveVisData) == 8);
    static_assert(sizeof(Objective) == 40 and offsetof(Objective, icon) == 36);
    static_assert(sizeof(HudelemColorChannels) == 4 and offsetof(HudelemColorChannels, a) == 3);
    static_assert(sizeof(HudelemColor) == 4);
    static_assert(sizeof(Hudelem) == 168 and offsetof(Hudelem, flags) == 164);
    static_assert(sizeof(PlayerStateHud) == 7560 and offsetof(PlayerStateHud, archival) == 5040);
    static_assert(sizeof(OmnvarValue) == 4);
    static_assert(sizeof(OmnvarData) == 8 and offsetof(OmnvarData, current) == 4);
    static_assert(sizeof(ClientOutlineData) == 16);
    static_assert(sizeof(HudDataFields) == 4);
    static_assert(sizeof(HudData) == 4);
    static_assert(sizeof(PlayerState) == 13096 and offsetof(PlayerState, hud_data) == 13088);
    static_assert(sizeof(Pmove) == 376 and offsetof(Pmove, handler) == 372);
    static_assert(sizeof(Trace) == 44 and offsetof(Trace, remove_pitch_and_roll_rotations) == 42);
    static_assert(sizeof(BulletFireParams) == 68 and offsetof(BulletFireParams, dir) == 56);
    static_assert(sizeof(BulletTraceResults) == 80 and offsetof(BulletTraceResults, hit_client_num) == 76);
    static_assert(sizeof(Pml) == 164 and offsetof(Pml, turning) == 160);
    static_assert(sizeof(PmoveHandler) == 72 and offsetof(PmoveHandler, bot_stuck_check) == 64);
    static_assert(sizeof(Trajectory) == 36 and offsetof(Trajectory, tr_delta) == 24);
    static_assert(sizeof(LerpEntityStateTurret) == 28 and offsetof(LerpEntityStateTurret, is_heating_up) == 26);
    static_assert(sizeof(LerpEntityStateLoopFx) == 8 and offsetof(LerpEntityStateLoopFx, period) == 4);
    static_assert(
        sizeof(LerpEntityStatePrimaryLight) == 20 and offsetof(LerpEntityStatePrimaryLight, cos_half_fov_inner) == 16
    );
    static_assert(sizeof(LerpEntityStatePlayer) == 28 and offsetof(LerpEntityStatePlayer, last_spawn_time) == 24);
    static_assert(sizeof(LerpEntityStateAgentCorpse) == 28 and offsetof(LerpEntityStateAgentCorpse, attach_tags) == 16);
    static_assert(sizeof(LerpEntityStateVehicle) == 28 and offsetof(LerpEntityStateVehicle, gun_yaw) == 24);
    static_assert(sizeof(LerpEntityStatePlane) == 12 and offsetof(LerpEntityStatePlane, friend_icon) == 8);
    static_assert(sizeof(LerpEntityStateMissile) == 12 and offsetof(LerpEntityStateMissile, flags) == 8);
    static_assert(sizeof(LerpEntityStateSoundBlend) == 4);
    static_assert(sizeof(LerpEntityStateBulletHit) == 12);
    static_assert(sizeof(LerpEntityStateEarthquake) == 12 and offsetof(LerpEntityStateEarthquake, duration) == 8);
    static_assert(sizeof(LerpEntityStateCustomExplode) == 4);
    static_assert(sizeof(LerpEntityStateExplosion) == 12 and offsetof(LerpEntityStateExplosion, magnitude) == 8);
    static_assert(sizeof(LerpEntityStateExplosionJolt) == 20 and offsetof(LerpEntityStateExplosionJolt, impulse) == 8);
    static_assert(
        sizeof(LerpEntityStatePhysicsJitter) == 16 and offsetof(LerpEntityStatePhysicsJitter, max_displacement) == 12
    );
    static_assert(
        sizeof(LerpEntityStatePhysicsImpactSnd) == 8 and offsetof(LerpEntityStatePhysicsImpactSnd, impact_momentum) == 4
    );
    static_assert(sizeof(LerpEntityStateRadiusDamage) == 12 and offsetof(LerpEntityStateRadiusDamage, damage_max) == 8);
    static_assert(sizeof(LerpEntityStateScriptMover) == 16 and offsetof(LerpEntityStateScriptMover, anim_time) == 12);
    static_assert(sizeof(LerpEntityStateAnonymous) == 28);
    static_assert(sizeof(LerpEntityStateTypeUnion) == 28);
    static_assert(sizeof(LerpEntityState) == 104 and offsetof(LerpEntityState, u) == 76);
    static_assert(sizeof(StaticEntityStatePlayer) == 4);
    static_assert(sizeof(StaticEntityStateVehicle) == 4);
    static_assert(sizeof(StaticEntityStateTurret) == 1);
    static_assert(sizeof(StaticEntityStateMover) == 4);
    static_assert(sizeof(StaticEntityStateAgentCorpse) == 4);
    static_assert(sizeof(StaticEntityStateFX) == 4);
    static_assert(sizeof(StaticEntityStateAnonymous) == 4);
    static_assert(sizeof(StaticEntityStateTypeUnion) == 4);
    static_assert(sizeof(EntityStateIndex) == 4);
    static_assert(sizeof(SelectAnim) == 4);
    static_assert(sizeof(StateAnim) == 4);
    static_assert(sizeof(BodyAnim) == 4);
    static_assert(sizeof(AnimInfo) == 8);
    static_assert(sizeof(EntityStateUn1) == 4);
    static_assert(sizeof(EntityStateUn2) == 4);
    static_assert(sizeof(ClientLinkInfo) == 4);
    static_assert(sizeof(EntityState) == 264 and offsetof(EntityState, pad) == 260);
    static_assert(sizeof(RootMotionInfo) == 20 and offsetof(RootMotionInfo, yaw) == 16);
    static_assert(sizeof(ClientCustomizationInfo) == 12);
    static_assert(sizeof(ClientState) == 216 and offsetof(ClientState, game_extrainfo) == 212);
    static_assert(sizeof(WeaponParms) == 88 and offsetof(WeaponParms, weap_complete_def) == 80);
    static_assert(sizeof(ViewState) == 40 and offsetof(ViewState, f_last_idle_factor) == 32);
    static_assert(sizeof(WeaponMovementState) == 144 and offsetof(WeaponMovementState, shell_shock_fade_time) == 140);
    static_assert(sizeof(Animation) == 40 and offsetof(Animation, sync_group) == 39);
    static_assert(sizeof(ScrAnimtree) == 8);
    static_assert(sizeof(AimAnimSet) == 18 and offsetof(AimAnimSet, aim_9) == 16);
    static_assert(sizeof(AnimScriptData) == 283920 and offsetof(AnimScriptData, legs_anim_unpack_map) == 281872);
    static_assert(sizeof(ScrAnimHandle) == 4 and offsetof(ScrAnimHandle, tree) == 2);
    static_assert(sizeof(ScrAnim) == 8);
    static_assert(sizeof(BgsGenericHuman) == 192 and offsetof(BgsGenericHuman, lean_right) == 184);
    static_assert(sizeof(LerpFrame) == 88 and offsetof(LerpFrame, moving_platform_origin_valid) == 80);
    static_assert(sizeof(PlayerAnimState) == 8 and offsetof(PlayerAnimState, torso_anim) == 4);
    static_assert(sizeof(CharacterAnimState) == 12 and offsetof(CharacterAnimState, anim_time) == 8);
    static_assert(sizeof(CharacterAnimData) == 28 and offsetof(CharacterAnimData, end_script_anim_table_index) == 24);
    static_assert(sizeof(ClientControllers) == 72 and offsetof(ClientControllers, tag_origin_offset) == 60);
    static_assert(sizeof(NameplateMedia) == 16 and offsetof(NameplateMedia, enemy) == 8);
    static_assert(sizeof(NameplateSet) == 40 and offsetof(NameplateSet, media) == 8);
    static_assert(sizeof(CharacterInfo) == 1496 and offsetof(CharacterInfo, emissive_blend_target_strength) == 1492);
    static_assert(sizeof(ClientInfo) == 112 and offsetof(ClientInfo, unknown_68) == 104);
    static_assert(sizeof(Bgs) == 349184 and offsetof(Bgs, clientinfo) == 347168);
    static_assert(sizeof(Netadr) == 16 and offsetof(Netadr, addr_handle_index) == 12);
    static_assert(sizeof(NetProfilePacket) == 12 and offsetof(NetProfilePacket, b_fragment) == 8);
    static_assert(sizeof(NetProfileStream) == 752 and offsetof(NetProfileStream, i_smallest_packet) == 748);
    static_assert(sizeof(NetProfileInfo) == 1504 and offsetof(NetProfileInfo, recieve) == 752);
    static_assert(sizeof(Msg) == 56 and offsetof(Msg, cursize) == 28);
    static_assert(sizeof(Netchan) == 1592 and offsetof(Netchan, prof) == 84);
    static_assert(sizeof(ScoreInfo) == 18 and offsetof(ScoreInfo, adrenaline) == 16);
    static_assert(sizeof(ScoreboardInfo) == 332 and offsetof(ScoreboardInfo, client_scores) == 8);
    static_assert(sizeof(ArchivedEntityShared) == 28 and offsetof(ArchivedEntityShared, abs_box) == 4);
    static_assert(sizeof(ArchivedEntity) == 292 and offsetof(ArchivedEntity, r) == 264);
    static_assert(sizeof(AgentState) == 136 and offsetof(AgentState, name) == 132);
    static_assert(sizeof(ScriptableWorld) == 500 and offsetof(ScriptableWorld, data) == 4);
}
