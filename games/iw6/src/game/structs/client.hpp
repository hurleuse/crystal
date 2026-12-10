#pragma once

#include <cstddef>
#include <cstdint>

#include "game/structs/shared.hpp"

namespace crystal::game {
    struct Centity;
    struct CinematicCameraScene;
    struct FxEffect;
    struct ShellshockParms;
    struct XAnimTree;

    struct PlayerEntity {
        std::int32_t b_position_to_ads;
        float f_last_idle_factor;
        float base_move_origin[3];
        float base_move_angles[3];
    };

    enum class DemoType : std::int32_t {
        none,
        client,
        server,
    };

    enum class CubemapShot : std::int32_t {
        none,
        right,
        left,
        back,
        front,
        up,
        down,
        count,
    };

    struct Snapshot {
        PlayerState ps;
        ScoreboardInfo scores;
        OmnvarData omnvars[256];
        std::int32_t snap_flags;
        std::int32_t ping;
        std::int32_t server_time;
        std::int32_t num_entities;
        std::int32_t num_clients;
        EntityState entities[768];
        ClientState clients[max_clients];
        std::int32_t num_agents;
        AgentState agents[24];
        ScriptableWorld scriptable_world;
        std::int32_t server_command_sequence;
    };

    struct GfxViewport {
        std::int32_t x;
        std::int32_t y;
        std::int32_t width;
        std::int32_t height;
    };

    struct RefdefView {
        float tan_half_fov_x;
        float tan_half_fov_y;
        float org[3];
        float axis[3][3];
        float z_near;
    };

    struct GfxDepthOfField {
        float view_model_start;
        float view_model_end;
        float near_start;
        float near_end;
        float far_start;
        float far_end;
        float near_blur;
        float far_blur;
    };

    struct GfxFilm {
        bool enabled;
        float brightness;
        float contrast;
        float desaturation;
        float desaturation_dark;
        bool invert;
        float tint_dark[3];
        float tint_medium[3];
        float tint_light[3];
    };

    struct GfxGlow {
        bool enabled;
        bool use_alt_cutoff;
        float bloom_cutoff;
        float bloom_desaturation;
        float bloom_pinch;
        float bloom_intensity;
        float radius;
        float alt_cutoff;
        float alt_color_scale_r;
        float alt_color_scale_g;
        float alt_color_scale_b;
    };

    struct GfxLightScale {
        float diffuse_scale;
        float specular_scale;
    };

    struct GfxCompositeFx {
        GfxFilm film;
        float distortion_scale[3];
        float blur_radius;
        float distortion_magnitude;
        float frame_rate;
        std::int32_t last_update;
        std::int32_t frame;
        std::int32_t start_m_sec;
        std::int32_t current_time;
        std::int32_t duration;
        bool enabled;
        bool script_enabled;
    };

    struct GfxLight {
        std::uint8_t type;
        std::uint8_t can_use_shadow_map;
        std::uint8_t unused[2];
        float color[3];
        float dir[3];
        float up[3];
        float origin[3];
        float radius;
        float cos_half_fov_outer;
        float cos_half_fov_inner;
        std::int32_t exponent;
        std::uint32_t spot_shadow_index;
        GfxLightDef* def;
        std::byte unknown_50[32];
    };

    struct RimLightingControls {
        float rim_light_pitch;
        float rim_light_heading;
        float rim_light_diffuse_intensity;
        float rim_light_spec_intensity;
        float rim_light_bias;
        float rim_light_power;
        float rim_light_color[3];
    };

    struct Refdef {
        GfxViewport display_viewport;
        RefdefView view;
        float view_offset[3];
        std::int32_t time;
        std::int32_t frame_time;
        bool daltonize;
        float blur_radius_for_blur_scene;
        float blend_to_startof_blur;
        std::int32_t unknown_6c;
        float blur_radius;
        bool ui_blur;
        GfxDepthOfField dof;
        GfxFilm film;
        GfxGlow glow;
        GfxLightScale char_primary_light_scale;
        GfxLightScale view_model_primary_light_scale;
        float char_ambience[3];
        float view_model_ambience[3];
        GfxCompositeFx water_sheeting_fx;
        std::int32_t unknown_190;
        float unknown_194[4];
        GfxLight primary_lights[2041];
        std::byte unknown_37e98[256];
        GfxViewport scissor_viewport;
        bool use_scissor_viewport;
        bool view_model_has_distortion;
        std::uint8_t force_sun_shadows_generate;
        bool player_teleported;
        LocalClientNum local_client_num;
        float primary_light_override;
        RimLightingControls rim_lighting;
        std::byte unknown_37fd8[496];
    };

    struct Score {
        std::int32_t client;
        std::int32_t status;
        std::int32_t score;
        std::int32_t ping;
        std::int32_t deaths;
        std::int32_t team;
        std::int32_t kills;
        std::int32_t rank_mp;
        std::int32_t assists;
        std::int32_t extrascore0;
        std::int32_t extrascore1;
        Material* h_party_icon;
        Material* h_status_icon;
        Material* h_rank_icon;
        std::byte unknown_48[16];
    };

    enum class InvalidCmdHintType : std::int32_t {
        none,
        no_ammo_bullets,
        no_ammo_grenade,
        stand_blocked,
        crouch_blocked,
        prone_blocked,
        target_too_close,
        lockon_required,
        not_enough_clearance,
        no_ammo_special,
    };

    struct XAnimParent {
        std::uint16_t flags;
        std::uint16_t children;
    };

    struct XAnimEntry {
        std::uint16_t num_anims;
        std::uint16_t parent;
        union {
            XAnimParts* parts;
            XAnimParent anim_parent;
        };
    };

    struct XAnim {
        std::uint32_t size;
        XAnimEntry entries[1];
    };

    struct XAnimTree {
        XAnim* anims;
        std::uint16_t children;
    };

    struct XAnimInfo {
        std::byte unknown_0[12];
        std::uint16_t next;
        std::uint16_t children;
        std::byte unknown_10[2];
        std::uint16_t anim_index;
        std::byte unknown_14[32];
        float weight;
        std::byte unknown_38[8];
    };

    struct WeaponXAnim {
        XAnim xanim;
        XAnimEntry entries[124];
    };

    struct WeaponHand {
        DObj* view_model_dobj;
        XAnimTree* tree;
        XModel* rocket_model;
        std::int32_t i_prev_anim;
        std::int32_t has_anim_tree;
    };

    struct ClientPlayerWeaponInfo {
        XModel* hand_model;
        XModel* goggles_model;
        XModel* knife_model;
        Weapon weapon;
        Weapon turret_weapon;
        bool hide_reticle;
        bool is_alternate;
        bool is_weapon_hidden;
        WeaponXAnim anims_two_handed;
        WeaponXAnim anims_two_handed_alt_mode;
        WeaponXAnim anims_right_handed;
        WeaponXAnim anims_left_handed;
        WeaponXAnim anims_turret;
    };

    enum class DamageType : std::int32_t {
        whizby,
        stun = 2,
    };

    struct ViewDamage {
        std::int32_t time;
        std::int32_t duration;
        float dir[3];
        float yaw;
        float player_yaw;
        float player_dir[3][3];
        DamageType type;
    };

    struct Shellshock {
        const ShellshockParms* parms;
        std::int32_t start_time;
        std::int32_t duration;
        float sensitivity;
        float view_delta[2];
        std::int32_t want_saved_screen;
        std::int32_t has_saved_screen;
        std::int32_t has_scissor;
        std::int32_t loop_end_time;
    };

    struct CgTestShock {
        std::int32_t time;
        std::int32_t duration;
    };

    struct PlayerDiveView {
        float dive_yaw;
        float roll;
    };

    enum class KillCamEntityType : std::int32_t {
        no_entity,
        helicopter,
        airstrike,
        explosive,
        fast_explosive,
        rocket,
        rocket_corpse,
        turret,
        javelin,
        remote_missile,
    };

    enum class KillCamEntityRestState : std::int32_t {
        kc_ent_moving,
        kc_ent_at_rest,
        ground,
        wall,
        person,
    };

    struct CameraCutData {
        std::int32_t start_time;
        float start_position[3];
        float end_position[3];
        float angles[3];
        float max_collision_distance;
        float height_offset;
        float ideal_pitch;
        bool use_current_as_start_position;
        bool detached;
    };

    struct CameraSceneData {
        CinematicCameraScene* current_camera_scene;
        std::uint32_t last_time_modified_ncs_string;
        std::int32_t scene_start_time;
        std::int32_t current_cut_index;
        std::int32_t leading_actor_id;
        std::int32_t supporting_actor_id;
        CameraCutData current_cut_data;
        CameraCutData next_cut_data;
        std::int32_t last_used_time[2];
        bool vision_slot_activated[4];
        bool dof_slot_activated[3];
        bool sound_slot_activated[6];
        bool disabled_client_trigger;
        std::byte unknown_a2[832];
    };

    struct CEntPlayerInfo {
        ClientControllers* control;
        std::uint8_t tag[4];
        std::uint8_t anim_ctrl;
    };

    struct CEntTurretAngles {
        float pitch;
        float yaw;
    };

    struct CEntTurretInfo {
        union {
            CEntTurretAngles angles;
            const float* view_angles;
        };
        float barrel_pitch;
        bool player_using;
        bool remote_turret;
        std::uint8_t tag_idx_aim;
        std::uint8_t tag_idx_aim_animated;
        std::uint8_t tag_idx_aim_pivot;
        std::uint8_t tag_idx_flash;
        std::uint8_t tag_idx_barrel;
        float barrel_roll;
        bool barrel_roll_snd_last_rotating;
        bool barrel_roll_snd_notified;
        std::int32_t barrel_roll_snd_time;
        std::uint8_t barrel_roll_snd_index;
        bool was_overheat;
    };

    struct CEntVehicleWheels {
        std::uint16_t wheel_fraction[6];
        std::uint8_t wheel_bone_index[6];
        std::uint8_t wheel_surface_type[6];
    };

    struct CEntVehicleRotors {
        std::uint16_t rotor_tilt[2];
        std::uint16_t rotor_spin;
        std::uint16_t rotor_max_angle;
        std::uint16_t rotor_yaw;
        std::uint8_t rotor_bone_index[12];
    };

    struct CEntVehicleInfo {
        float barrel_roll;
        float time;
        std::int16_t pitch;
        std::int16_t yaw;
        std::int16_t roll;
        std::int16_t barrel_pitch;
        std::int16_t steer_yaw;
        union {
            CEntVehicleWheels wheels;
            CEntVehicleRotors rotors;
        };
        std::uint8_t bone_usage;
        std::uint8_t tag_body;
        std::uint8_t tag_turret;
        std::uint8_t tag_barrel;
    };

    struct CEntFx {
        std::int32_t trigger_time;
        FxEffect* effect;
    };

    struct Cpose {
        std::uint16_t lighting_handle;
        std::uint8_t e_type;
        std::uint8_t cull_in;
        std::uint8_t is_ragdoll;
        std::int32_t ragdoll_handle;
        std::int32_t killcam_ragdoll_handle;
        std::int64_t phys_obj_id;
        float origin[3];
        float angles[3];
        float prev_origin[3];
        float prev_angles[3];
        std::byte unknown_48[24];
        union {
            CEntPlayerInfo player;
            CEntTurretInfo turret;
            CEntVehicleInfo vehicle;
            CEntFx fx;
        };
    };

    struct alignas(4) VisionSetVarsBase {
        std::byte unknown_0[680];
    };

    enum class VisionSetLerpStyle : std::int32_t {
        undefined,
        none,
        smooth,
    };

    struct VisionSetLerpData {
        std::int32_t time_start;
        std::int32_t time_duration;
        VisionSetLerpStyle style;
    };

    struct alignas(4) GfxFog {
        std::byte unknown_0[96];
    };

    struct ClientVisionSetData {
        std::byte unknown_0[1584];
        VisionSetVarsBase vision_set_from[6];
        VisionSetVarsBase vision_set_to[6];
        VisionSetVarsBase vision_set_current[6];
        VisionSetVarsBase unknown_3600;
        VisionSetLerpData vision_set_lerp_data[6];
        char vision_name[6][64];
        bool vision_blend_active[6];
        bool thermal_vision_active;
        bool remote_missile_cam;
        bool pain_vision_active;
        float pain_vision_lerp;
        GfxFog last_client_fog;
        bool script_fog_active;
        std::int32_t script_fog_lerp_start_time;
        std::int32_t script_fog_lerp_end_time;
    };

    struct CgLastFrame {
        float aim_spread_scale;
    };

    struct TransPlayerState {
        std::int32_t other_flags;
        std::int32_t damage_event;
        std::int32_t event_sequence;
        std::int32_t events[4];
        std::int32_t unpredictable_event_sequence;
        std::int32_t unpredictable_events[4];
    };

    struct HudElemSoundInfo {
        std::int32_t last_played_time;
    };

    struct HudGrenade {
        float origin[3];
        Material* material;
        float lerp_color_amount;
    };

    struct HudSplash {
        std::int32_t splash_index;
        std::int32_t splash_start_time;
        std::int32_t splash_duration;
        std::int32_t optional_num_param;
    };

    struct ShieldHitDelayedEvent {
        std::uint32_t event_parm;
    };

    struct CachedPlayerCard {
        std::uint16_t index[2];
        Material* material[2];
    };

    struct CgHudLightingState {
        std::uint16_t lighting_handle;
        std::int32_t primary_light_index;
        std::int32_t previous_primary_light_index;
        std::int32_t light_change_time;
        float force_additive_color[3];
        float force_additive_color_start[3];
        float force_additive_color_end[3];
        std::int32_t force_additive_change_time;
        std::int32_t force_additive_change_duration;
    };

    struct ContextLeanInfo {
        bool was_ads;
        bool was_leaning;
        bool lean_left;
        bool can_lean_left;
        bool can_lean_right;
        bool ads_wall_in_front;
        float gun_tilt_fraction;
        float initial_lean_position[3];
    };

    struct alignas(4) SpawnTraceRecord {
        std::byte unknown_0[20];
    };

    struct alignas(16) WorkerTrace {
        Trace trace;
        volatile std::uint32_t state;
        float start[3];
        float end[3];
    };

    struct alignas(64) SpawnWorkerTrace {
        WorkerTrace worker_trace;
        SpawnTraceRecord* record;
    };

    struct SpawnTraceGlob {
        std::uint16_t cached_ent_index;
        ScrString cached_ent_name;
        std::uint16_t count;
        SpawnTraceRecord* next;
        SpawnTraceRecord spawns[32];
        alignas(128) SpawnWorkerTrace traces[6];
    };

    struct ClientVehicleData {
        float acceleration[4];
    };

    struct Cg {
        PlayerState predicted_player_state;
        Centity* predicted_player_entity;
        PlayerEntity player_entity;
        std::int32_t predicted_error_time;
        float predicted_error[3];
        std::int32_t client_num;
        LocalClientNum local_client_num;
        DemoType demo_type;
        CubemapShot cubemap_shot;
        std::int32_t cubemap_size;
        std::int32_t hi_res_shot_mode;
        std::int32_t render_screen;
        std::int32_t latest_snapshot_num;
        std::int32_t latest_snapshot_time;
        Snapshot* snap;
        Snapshot* next_snap;
        Snapshot active_snapshots[2];
        float frame_interpolation;
        std::int32_t frametime;
        std::int32_t time;
        std::int32_t old_time;
        std::int32_t physics_time;
        std::int32_t ground_entity_time;
        std::uint32_t last_ground_surface_type;
        std::int32_t map_restart;
        std::int32_t spectating_third_person;
        std::int32_t rendering_third_person;
        float land_change;
        std::int32_t land_time;
        std::int32_t last_mantleflags;
        std::int32_t last_prone_crawl_input_time;
        float height_to_ceiling;
        Refdef refdef;
        float refdef_view_angles[3];
        float base_gun_angles[3];
        float aim_assist_eye_origin[3];
        float aim_assist_view_origin[3];
        float aim_assist_view_angles[3];
        float third_person_gun_pitch;
        float third_person_gun_yaw;
        float third_person_ads_lerp;
        float sway_view_angles[3];
        float sway_angles[3];
        float sway_offset[3];
        float recoil_angles[3];
        float recoil_speed[3];
        std::int32_t i_entity_last_type[max_entities];
        const XModel* p_entity_last_x_model[max_entities];
        Weapon i_entity_last_weapon_id[max_entities];
        float zoom_sensitivity;
        std::int32_t vehicle_init_view;
        float prev_vehicle_inv_axis[3][3];
        char objective_text[1024];
        char script_main_menu[256];
        std::int32_t scores_request_time;
        std::int32_t num_scores;
        std::int32_t team_scores[4];
        std::int32_t team_pings[4];
        std::int32_t team_players[4];
        Score scores[max_clients];
        std::int32_t score_fade_time;
        std::int32_t scores_top;
        std::int32_t scores_off_bottom;
        std::int32_t scores_bottom;
        std::int32_t selected_gamer_index;
        std::byte unknown_b26c4[60];
        std::uint64_t selected_gamer_xuid;
        std::int32_t unmutable_notice_time;
        std::int32_t crosshair_client_num;
        std::uint32_t crosshair_trace_distance;
        std::int32_t cursor_hint_type;
        std::int32_t cursor_hint_ent_type;
        std::int32_t cursor_hint_time;
        std::int32_t cursor_hint_fade;
        std::uint32_t cursor_hint_string;
        std::int32_t cursor_hint_dual_wield;
        std::int32_t last_clip_flash_time;
        InvalidCmdHintType invalid_cmd_hint_type;
        Weapon invalid_cmd_hint_weapon;
        std::int32_t invalid_cmd_hint_time;
        std::int32_t last_health_pulse_time;
        std::int32_t last_health_lerp_delay;
        std::int32_t last_health_client;
        float last_health;
        std::int32_t show_hud;
        float blood_overlay_alpha;
        std::int32_t contact_entity;
        float platform_angle_velocity[3];
        std::int32_t client_side_vision_sets_enabled;
        std::int32_t voice_time;
        Weapon weapon_select;
        std::int32_t weapon_select_in_alt;
        std::int32_t weapon_select_time;
        std::int32_t weapon_forced_select_time;
        Weapon weapon_latest_primary;
        std::int32_t last_weapon_state;
        ClientPlayerWeaponInfo player_weapon_info;
        Weapon prev_viewmodel_weapon;
        std::int32_t prev_weapon_flags;
        std::int32_t prev_dual_wielding;
        std::int32_t prev_hybrid_scope;
        std::int32_t hybrid_toggle_scope_state;
        float hybrid_scope_fov_frac;
        std::int32_t weapon_recoil_time[2];
        std::int32_t weapon_walk_end_time;
        Weapon equipped_off_hand;
        ViewDamage view_damage[12];
        std::int32_t damage_time;
        float damage_x;
        float damage_y;
        float damage_value;
        float view_fade;
        std::int32_t v_dmg_time;
        std::int32_t v_dmg_stun_time;
        float v_dmg_pitch;
        float v_dmg_roll;
        float xyspeed;
        float kick_a_vel[3];
        float kick_angles[3];
        float offset_angles[3];
        float gun_pitch;
        float gun_yaw;
        float gun_x_ofs;
        float gun_y_ofs;
        float gun_z_ofs;
        float view_model_axis[4][3];
        float rumble_scale;
        float compass_north_yaw;
        float compass_north[2];
        Material* compass_map_material;
        float compass_map_upper_left[2];
        float compass_map_world_size[2];
        std::int32_t compass_fade_time;
        std::int32_t health_fade_time;
        std::int32_t ammo_fade_time;
        std::int32_t sprint_fade_time;
        std::int32_t offhand_fade_time;
        std::int32_t offhand_flash_time;
        Shellshock shellshock;
        CgTestShock test_shock;
        std::int32_t hold_breath_time;
        std::int32_t hold_breath_in_time;
        std::int32_t hold_breath_delay;
        float hold_breath_frac;
        bool pain_vision_sound_active;
        PlayerDiveView dive_view;
        float radar_progress;
        float selected_location[2];
        float selected_location_angle;
        std::int32_t ads_view_error_done;
        std::int32_t in_kill_cam;
        std::int32_t kill_cam_start_time;
        std::int32_t kill_cam_end_time;
        bool kill_cam_first_frame_ran;
        std::int32_t kill_cam_entity;
        std::int32_t invalid_kill_cam_entity;
        KillCamEntityType kill_cam_entity_type;
        std::int32_t kill_cam_last_entity_num;
        float kill_cam_last_entity_org[3];
        float kill_cam_last_entity_angles[3];
        KillCamEntityRestState kill_cam_entity_rest_state;
        std::int32_t kill_cam_look_at_entity;
        float kill_cam_look_at[3];
        float kill_cam_helicopter_offset[3];
        std::int32_t kill_cam_stopped_time;
        float kill_cam_stopped_decel_time;
        float kill_cam_stopped_pos[3];
        float kill_cam_stopped_vel[3];
        float kill_cam_prev_bomb_origin[3];
        std::int32_t kill_cam_lerp_end_time;
        float kill_cam_old_view_angles[3];
        float kill_cam_old_view_org[3];
        std::int32_t unknown_b5418;
        CameraSceneData scene_data;
        Bgs bgs;
        Cpose view_model_pose;
        Cpose view_model_pose_left_hand;
        ClientVisionSetData cvs_data;
        std::int32_t staged_vision_state_to;
        std::int32_t staged_vision_state_from;
        std::int32_t staged_vision_state_end_time;
        std::int32_t staged_vision_state_start_time;
        std::int32_t last_client_trigger_duration;
        std::int32_t extra_buttons;
        bool breath_pressed_last_frame;
        bool player_teleported;
        std::int32_t step_view_start;
        float step_view_change;
        CgLastFrame last_frame;
        float last_frame_view_pos[3];
        std::int32_t old_command_time;
        float old_origin[3];
        float old_viewangles[3];
        TransPlayerState old_trans_player_state;
        PlayerEvents player_events;
        std::int32_t weapon_idle_time;
        HudElemSoundInfo hud_elem_sound[32];
        HudGrenade hud_grenades[32];
        std::uint32_t hud_grenade_count;
        HudSplash splashes[4];
        bool remote_missile_cam_initialized;
        float remote_missile_cam_angles[3];
        std::int32_t remote_missile_cam_ent;
        std::uint32_t team_fx_playing[2];
        Weapon killcam_fx_weapons[5];
        float current_radar_jam_level;
        float radar_jammed_dist;
        float turret_fov;
        float motion_tracker_prev_center[2];
        float motion_tracker_progress;
        float target_pos_cached[2];
        std::int32_t target_pos_cached_time;
        std::int32_t delayed_shield_hit_events_count;
        ShieldHitDelayedEvent delayed_shield_hit_events[2];
        Material* thermal_body_material;
        std::int32_t explosive_stuck_warning_time;
        std::int32_t recent_killed_by_client_num;
        std::int32_t recent_killed_by_time;
        std::int32_t recent_victim_client_nums[8];
        std::int32_t recent_victim_times[8];
        std::int32_t recent_victim_index;
        std::int32_t player_vehicle_entity;
        std::int32_t player_vehicle_audio_override;
        std::int32_t cinematic_audio_override;
        float stream_origin[3];
        bool stream_origin_valid;
        CachedPlayerCard cached_player_card[max_clients];
        std::int32_t prev_view_index;
        CgHudLightingState hud_lighting_state;
        bool client_collision_linked;
        std::int32_t sighted_enemy_fools;
        PlayerWeaponAnimArrays weap_anim_arrays;
        ContextLeanInfo lean_info;
        std::int32_t sprint_breath_next_time;
        std::int32_t sprint_breath_prev_level;
        bool sprint_breath_out;
        char slide_surface_type[18];
        bool slide_rumble_playing;
        std::uint16_t spawn_trace_ent_index;
        SpawnTraceGlob spawn_trace_glob;
        std::int32_t script_audio_zone_override;
        std::int32_t script_prev_audio_zone_override;
        std::int32_t script_audio_zone_fade_target_time;
        std::int32_t script_audio_zone_fade_start_time;
        std::int32_t script_audio_zone_override_b;
        float script_audio_zone_override_lerp;
        std::int32_t script_audio_zone_override_flags;
        std::uint32_t ct_occlusion_zone_a;
        std::uint32_t ct_occlusion_zone_b;
        std::uint32_t ct_filter_zone_a;
        std::uint32_t ct_filter_zone_b;
        std::uint32_t ct_reverb_zone_a;
        std::uint32_t ct_reverb_zone_b;
        std::uint32_t ct_mix_zone_a;
        std::uint32_t ct_mix_zone_b;
        std::uint32_t ct_ambient_zone_a;
        std::uint32_t ct_ambient_zone_b;
        std::uint32_t ct_ambient_event_zone_a;
        std::uint32_t ct_ambient_event_zone_b;
        std::uint32_t ct_player_adsr_zone;
        std::uint32_t b_motion_tracker;
        std::int32_t view_model_uv_anim_time_override;
        std::int32_t view_model_uv_anim_time_override_enabled;
        ClientVehicleData client_vehicle;
        bool scope_force_enemy_outlines;
        std::uint32_t scope_force_enemy_outline_color_index;
        std::byte unknown_10fef4[12];
        std::int32_t blur_scene_processing;
        bool blur_active;
        bool show_blur_scene;
        float blur_radius_for_blur_scene;
        float lod_override_for_blur_scene;
        float f_weapon_pos_frac;
        float lastf_weapon_pos_frac;
        bool scope_bounding_circle_valid;
        float scope_bounding_circle[3];
        std::byte unknown_10ff28[88];
    };

    enum class ShockViewTypes : std::int32_t {
        blurred,
        flashed,
        none,
    };

    struct ShellshockParmsScreenBlend {
        std::int32_t blurred_fade_time;
        std::int32_t blurred_effect_time;
        std::int32_t flash_white_fade_time;
        std::int32_t flash_shot_fade_time;
        ShockViewTypes type;
    };

    struct ShellshockParmsView {
        std::int32_t fade_time;
        float kick_rate;
        float kick_radius;
    };

    struct ShellshockParmsSound {
        bool affect;
        char loop[64];
        char loop_silent[64];
        char end[64];
        char end_abort[64];
        std::int32_t fade_in_time;
        std::int32_t fade_out_time;
        float drylevel;
        float wetlevel;
        char roomtype[16];
        float channelvolume[128];
        std::int32_t mod_end_delay;
        std::int32_t loop_fade_time;
        std::int32_t loop_end_delay;
    };

    struct ShellshockParmsLookControl {
        bool affect;
        std::int32_t fade_time;
        float mouse_sensitivity;
        float max_pitch_speed;
        float max_yaw_speed;
    };

    struct ShellshockParmsMovement {
        bool affect;
    };

    struct ShellshockParms {
        ShellshockParmsScreenBlend screen_blend;
        ShellshockParmsView view;
        ShellshockParmsSound sound;
        ShellshockParmsLookControl look_control;
        ShellshockParmsMovement movement;
    };

    struct Cgs {
        std::int32_t view_x;
        std::int32_t view_y;
        std::int32_t view_width;
        std::int32_t view_height;
        float view_aspect;
        float view_mult;
        std::int32_t server_command_sequence;
        std::int32_t processed_snapshot_num;
        std::int32_t local_server;
        char gametype[32];
        char sz_host_name[256];
        bool hardcore;
        std::int32_t maxclients;
        std::int32_t private_clients;
        char mapname[64];
        std::int32_t game_end_time;
        XModel* game_models[1024];
        const ShellshockParms hold_breath_params;
        std::byte unknown_2500[1320];
        float compass_width;
        float compass_height;
        float compass_y;
        CharacterInfo corpseinfo[8];
        CharacterInfo agent_corpse_info[8];
        bool ent_update_toggle_context_key;
        XAnim* helicopter_anims;
        void* unknown_87c8;
    };

    enum class CentityFlags : std::int32_t {
        valid = 1 << 0,
    };

    struct Centity {
        Cpose pose;
        LerpEntityState prev_state;
        EntityState next_state;
        CentityFlags flags;
        std::uint8_t tracer_draw_rate_counter;
        std::uint8_t weapon_vis_test_counter;
        std::uint8_t surface_type;
        std::int32_t previous_event_sequence;
        std::int32_t pickup_prediction_time;
        float lighting_origin[3];
        XAnimTree* tree;
        Centity* update_delayed_next;
        std::int32_t prev_client_num;
    };

    struct ClSnapshot {
        PlayerState ps;
        ScoreboardInfo scores;
        std::int32_t valid;
        std::int32_t snap_flags;
        std::int32_t server_time;
        std::int32_t message_num;
        std::int32_t delta_num;
        std::int32_t ping;
        std::int32_t cmd_num;
        std::int32_t num_entities;
        std::int32_t num_clients;
        std::int32_t parse_entities_index;
        std::int32_t parse_clients_index;
        std::int32_t parse_omnvars_idx;
        std::int32_t num_agents;
        std::int32_t parse_agents_index;
        std::uint32_t scriptables_parse_count;
        std::uint32_t scriptables_parse_index;
        std::int32_t server_command_num;
    };

    enum class StanceState : std::int32_t {
        stand,
        crouch,
        prone,
        slide,
    };

    struct ClientArchiveData {
        std::int32_t server_time;
        float origin[3];
        float velocity[3];
        std::int32_t bob_cycle;
        std::int32_t movement_dir;
        PlayerVehicleState player_veh_state_client_archive;
    };

    struct ClientActive {
        bool using_ads;
        std::int32_t timeoutcount;
        ClSnapshot snap;
        std::int32_t old_snap_server_time;
        std::int32_t old_server_time;
        std::int32_t extrapolated_snapshot;
        bool always_false;
        std::int32_t server_time;
        std::int32_t old_frame_server_time;
        std::int32_t server_time_delta;
        std::int32_t new_snapshots;
        std::int32_t server_id;
        char mapname[64];
        std::int32_t mapcrc;
        std::int32_t parse_entities_index;
        std::int32_t parse_clients_index;
        std::int32_t parse_omnvars_idx;
        std::int32_t mouse_dx[2];
        std::int32_t mouse_dy[2];
        std::int32_t mouse_index;
        bool stance_held;
        StanceState stance;
        StanceState stance_position;
        std::int32_t stance_time;
        bool was_sprinting;
        Weapon cgame_user_cmd_weapon;
        Weapon cgame_user_cmd_off_hand;
        std::int32_t cgame_user_cmd_alternate;
        float cgame_fov_sensitivity_scale;
        float cgame_max_pitch_speed;
        float cgame_max_yaw_speed;
        float cgame_kick_angles[3];
        float cgame_origin[3];
        float cgame_velocity[3];
        PlayerVehicleState cgame_player_veh_state;
        std::int32_t cgame_bob_cycle;
        std::int32_t cgame_movement_dir;
        std::int32_t cgame_extra_buttons;
        std::int32_t cgame_predicted_data_server_time;
        float cl_viewangles[3];
        std::int32_t unknown_361c[3];
        Usercmd cmds[128];
        std::int32_t cmd_number;
        ClientArchiveData client_archive[256];
        std::int32_t client_archive_index;
        std::int32_t packet_backup_count;
        std::int32_t packet_backup_mask;
        std::int32_t parse_entities_count;
        std::int32_t parse_clients_count;
        std::int32_t parse_omnvars_count;
    };

    struct ClientConnection {
        std::int32_t qport;
        std::int32_t client_num;
        std::int32_t last_packet_time;
        Netadr server_address;
        std::int32_t connect_last_send_time;
        std::int32_t connect_packet_count;
        char server_message[256];
        std::int32_t challenge;
        std::int32_t checksum_feed;
        std::int32_t reliable_sequence;
        std::int32_t reliable_acknowledge;
        char reliable_commands[128][1024];
        std::int32_t server_message_sequence;
        std::int32_t server_command_sequence;
        std::int32_t last_executed_server_command;
        char server_commands[128][1024];
        bool is_server_restarting;
        Netchan netchan;
        char netchan_outgoing_buffer[2048];
        char netchan_incoming_buffer[131072];
        NetProfileInfo oob_prof;
        std::uint32_t stat_packets_to_send;
        std::int32_t stat_packet_send_time[31];
        std::uint32_t current_gamestate_packet;
        std::byte unknown_615e4[36];
        std::uint64_t unknown_61608;
    };

    struct ClientStatic {
        std::int32_t quit;
        std::int32_t hunk_users_started;
        char servername[256];
        std::int32_t renderer_started;
        std::int32_t sound_started;
        std::int32_t in_update_sound;
        std::int32_t ui_started;
        std::int32_t frametime;
        float frametime_base;
        std::int32_t realtime;
        bool gpu_synced_prev_frame;
        bool input_updated_prev_frame;
    };

    enum class ClientMigState : std::int32_t {
        inactive,
        oldhostleaving,
        limbo,
        newhostconnect,
        count,
    };

    struct alignas(4) MigrationPers {
        std::byte unknown_0[92];
    };

    enum class MigrationVerboseState : std::int32_t {
        inactive,
        waiting,
        rating,
        sending,
        migrating,
        count,
    };

    enum class Connstate : std::int32_t {
        disconnected,
        active = 10,
    };

    struct ClientUIActive {
        bool active;
        bool is_running;
        bool cgame_initialized;
        bool cgame_init_called;
        ClientMigState migration_state;
        MigrationPers migration_pers;
        MigrationVerboseState verbose_migration_state;
        std::int32_t verbose_migration_data;
        std::int32_t key_catchers;
        Connstate connection_state;
        std::int32_t next_scroll_time;
        std::int32_t dpad_next_time;
        std::int32_t dpad_latest_key;
        bool invited;
        std::uint8_t items_unlocked[320];
        bool items_unlocked_inited;
        bool items_unlocked_last_game_dirty;
        std::uint16_t items_unlocked_last_game[16];
        std::int32_t items_unlocked_last_game_count;
        std::uint8_t* items_unlocked_buffer;
        std::int32_t items_unlocked_local_client_num;
        std::int32_t items_unlocked_controller_index;
        std::int32_t items_unlocked_stats_source;
    };

    struct GameTypeInfo {
        char game_type[12];
        char game_type_name[32];
        char customized_game_type_name[32];
        char customized_game_type_desc[32];
    };

    struct MapInfo {
        char map_name[32];
        char map_load_name[16];
        char map_description[32];
        char map_load_image[32];
        char map_custom_key[32][16];
        char map_custom_value[32][64];
        std::int32_t map_custom_count;
        char map_camo_types[2][16];
        std::int32_t is_aliens_map;
        std::int32_t map_pack;
        std::byte unknown_a9c[4];
        std::uint32_t game_types;
        std::byte unknown_aa4[1924];
    };

    enum class AutoMeleeState : std::int32_t {
        off,
        targeted,
        updating,
    };

    struct AimTweakables {
        float slowdown_region_width;
        float slowdown_region_height;
        float auto_melee_region_width;
        float auto_melee_region_height;
        float lock_on_region_width;
        float lock_on_region_height;
    };

    struct AimScreenTarget {
        std::int32_t ent_index;
        float clip_mins[2];
        float clip_maxs[2];
        float aim_pos[3];
        float velocity[3];
        float dist_sqr;
        float crosshair_dist_sqr;
        std::int32_t is_character;
    };

    struct AimAssistSharedGlobals {
        float eye_origin[3];
        float view_angles[3];
        std::int32_t prev_buttons;
        AimTweakables tweakables;
        AutoMeleeState auto_melee_state;
        std::int32_t auto_melee_target_ent;
        float auto_melee_pitch;
        float auto_melee_pitch_target;
        float auto_melee_yaw;
        float auto_melee_yaw_target;
        AimScreenTarget screen_targets[64];
        std::int32_t screen_target_count;
    };

    struct AimAssistSharedPlayerState {
        Weapon weapon;
        WeaponState weapon_state;
        PlayerWeaponFlags weap_flags;
        std::int32_t melee_charge_ent;
        PmFlags pm_flags;
        bool is_third_person;
        bool is_extended_melee;
    };

    struct AimAssistPlayerState {
        AimAssistSharedPlayerState shared_ps;
        float velocity[3];
        std::int32_t e_flags;
        std::int32_t link_flags;
        float f_weapon_pos_frac;
        float frametime;
        std::int32_t moving_platform_entity;
        std::int32_t command_time;
        float angle_velocity[3];
        bool has_ammo;
        bool is_dual_wielding;
    };

    struct alignas(16) AimAssistGlobals {
        AimAssistPlayerState ps;
        alignas(16) float screen_mtx[4][4];
        float inv_screen_mtx[4][4];
        bool initialized;
        float view_origin[3];
        float view_axis[3][3];
        float fov_turn_rate_scale;
        float fov_scale_inv;
        float ads_lerp;
        float pitch_delta;
        float yaw_delta;
        float screen_width;
        float screen_height;
        float aim_target_ext[64][3];
        bool aim_target_ext_valid[64];
        AimAssistSharedGlobals aa_shared_glob;
        std::int32_t lock_on_target_ent;
    };

    static_assert(sizeof(PlayerEntity) == 32 and offsetof(PlayerEntity, base_move_angles) == 20);
    static_assert(sizeof(Snapshot) == 225912 and offsetof(Snapshot, server_command_sequence) == 225904);
    static_assert(sizeof(GfxViewport) == 16 and offsetof(GfxViewport, height) == 12);
    static_assert(sizeof(RefdefView) == 60 and offsetof(RefdefView, z_near) == 56);
    static_assert(sizeof(GfxDepthOfField) == 32 and offsetof(GfxDepthOfField, far_blur) == 28);
    static_assert(sizeof(GfxFilm) == 60 and offsetof(GfxFilm, tint_light) == 48);
    static_assert(sizeof(GfxGlow) == 40 and offsetof(GfxGlow, alt_color_scale_b) == 36);
    static_assert(sizeof(GfxLightScale) == 8 and offsetof(GfxLightScale, specular_scale) == 4);
    static_assert(sizeof(GfxCompositeFx) == 108 and offsetof(GfxCompositeFx, script_enabled) == 105);
    static_assert(sizeof(GfxLight) == 112 and offsetof(GfxLight, unknown_50) == 80);
    static_assert(sizeof(RimLightingControls) == 36 and offsetof(RimLightingControls, rim_light_color) == 24);
    static_assert(sizeof(Refdef) == 229832 and offsetof(Refdef, unknown_37fd8) == 229336);
    static_assert(sizeof(Score) == 88 and offsetof(Score, unknown_48) == 72);
    static_assert(sizeof(XAnimParent) == 4 and offsetof(XAnimParent, children) == 2);
    static_assert(sizeof(XAnimEntry) == 16 and offsetof(XAnimEntry, parent) == 2);
    static_assert(sizeof(XAnim) == 24 and offsetof(XAnim, entries) == 8);
    static_assert(offsetof(XAnimTree, children) == 8);
    static_assert(sizeof(XAnimInfo) == 64 and offsetof(XAnimInfo, weight) == 52);
    static_assert(sizeof(WeaponXAnim) == 2008 and offsetof(WeaponXAnim, entries) == 24);
    static_assert(sizeof(WeaponHand) == 32 and offsetof(WeaponHand, has_anim_tree) == 28);
    static_assert(sizeof(ClientPlayerWeaponInfo) == 10080 and offsetof(ClientPlayerWeaponInfo, anims_turret) == 8072);
    static_assert(sizeof(ViewDamage) == 68 and offsetof(ViewDamage, type) == 64);
    static_assert(sizeof(Shellshock) == 48 and offsetof(Shellshock, loop_end_time) == 40);
    static_assert(sizeof(CgTestShock) == 8 and offsetof(CgTestShock, duration) == 4);
    static_assert(sizeof(PlayerDiveView) == 8 and offsetof(PlayerDiveView, roll) == 4);
    static_assert(sizeof(CameraCutData) == 56 and offsetof(CameraCutData, detached) == 53);
    static_assert(sizeof(CameraSceneData) == 1000 and offsetof(CameraSceneData, unknown_a2) == 162);
    static_assert(sizeof(CEntPlayerInfo) == 16 and offsetof(CEntPlayerInfo, anim_ctrl) == 12);
    static_assert(sizeof(CEntTurretAngles) == 8 and offsetof(CEntTurretAngles, yaw) == 4);
    static_assert(sizeof(CEntTurretInfo) == 40 and offsetof(CEntTurretInfo, was_overheat) == 33);
    static_assert(sizeof(CEntVehicleWheels) == 24 and offsetof(CEntVehicleWheels, wheel_surface_type) == 18);
    static_assert(sizeof(CEntVehicleRotors) == 22 and offsetof(CEntVehicleRotors, rotor_bone_index) == 10);
    static_assert(sizeof(CEntVehicleInfo) == 48 and offsetof(CEntVehicleInfo, tag_barrel) == 45);
    static_assert(sizeof(CEntFx) == 16 and offsetof(CEntFx, effect) == 8);
    static_assert(sizeof(Cpose) == 144 and offsetof(Cpose, unknown_48) == 72);
    static_assert(sizeof(VisionSetVarsBase) == 680);
    static_assert(sizeof(VisionSetLerpData) == 12 and offsetof(VisionSetLerpData, style) == 8);
    static_assert(sizeof(GfxFog) == 96);
    static_assert(
        sizeof(ClientVisionSetData) == 15084 and offsetof(ClientVisionSetData, script_fog_lerp_end_time) == 15080
    );
    static_assert(sizeof(CgLastFrame) == 4);
    static_assert(sizeof(TransPlayerState) == 48 and offsetof(TransPlayerState, unpredictable_events) == 32);
    static_assert(sizeof(HudElemSoundInfo) == 4);
    static_assert(sizeof(HudGrenade) == 32 and offsetof(HudGrenade, lerp_color_amount) == 24);
    static_assert(sizeof(HudSplash) == 16 and offsetof(HudSplash, optional_num_param) == 12);
    static_assert(sizeof(ShieldHitDelayedEvent) == 4);
    static_assert(sizeof(CachedPlayerCard) == 24 and offsetof(CachedPlayerCard, material) == 8);
    static_assert(
        sizeof(CgHudLightingState) == 60 and offsetof(CgHudLightingState, force_additive_change_duration) == 56
    );
    static_assert(sizeof(ContextLeanInfo) == 24 and offsetof(ContextLeanInfo, initial_lean_position) == 12);
    static_assert(sizeof(SpawnTraceRecord) == 20);
    static_assert(sizeof(WorkerTrace) == 80 and offsetof(WorkerTrace, end) == 60);
    static_assert(sizeof(SpawnWorkerTrace) == 128 and offsetof(SpawnWorkerTrace, record) == 80);
    static_assert(sizeof(SpawnTraceGlob) == 1536 and offsetof(SpawnTraceGlob, traces) == 768);
    static_assert(sizeof(ClientVehicleData) == 16);
    static_assert(sizeof(Cg) == 1113984 and offsetof(Cg, unknown_10ff28) == 1113896);
    static_assert(sizeof(ShellshockParmsScreenBlend) == 20 and offsetof(ShellshockParmsScreenBlend, type) == 16);
    static_assert(sizeof(ShellshockParmsView) == 12 and offsetof(ShellshockParmsView, kick_radius) == 8);
    static_assert(sizeof(ShellshockParmsSound) == 816 and offsetof(ShellshockParmsSound, loop_end_delay) == 812);
    static_assert(
        sizeof(ShellshockParmsLookControl) == 20 and offsetof(ShellshockParmsLookControl, max_yaw_speed) == 16
    );
    static_assert(sizeof(ShellshockParmsMovement) == 1);
    static_assert(sizeof(ShellshockParms) == 872 and offsetof(ShellshockParms, movement) == 868);
    static_assert(sizeof(Cgs) == 34768 and offsetof(Cgs, unknown_87c8) == 34760);
    static_assert(sizeof(Centity) == 568 and offsetof(Centity, prev_client_num) == 560);
    static_assert(sizeof(ClSnapshot) == 13496 and offsetof(ClSnapshot, server_command_num) == 13492);
    static_assert(
        sizeof(ClientArchiveData) == 140 and offsetof(ClientArchiveData, player_veh_state_client_archive) == 36
    );
    static_assert(sizeof(ClientActive) == 57416 and offsetof(ClientActive, parse_omnvars_count) == 57408);
    static_assert(sizeof(ClientConnection) == 398864 and offsetof(ClientConnection, unknown_61608) == 398856);
    static_assert(sizeof(ClientStatic) == 296 and offsetof(ClientStatic, input_updated_prev_frame) == 293);
    static_assert(sizeof(MigrationPers) == 92);
    static_assert(sizeof(ClientUIActive) == 512 and offsetof(ClientUIActive, items_unlocked_stats_source) == 504);
    static_assert(sizeof(GameTypeInfo) == 108 and offsetof(GameTypeInfo, customized_game_type_desc) == 76);
    static_assert(sizeof(MapInfo) == 4648 and offsetof(MapInfo, game_types) == 2720);
    static_assert(sizeof(AimTweakables) == 24 and offsetof(AimTweakables, lock_on_region_height) == 20);
    static_assert(sizeof(AimScreenTarget) == 56 and offsetof(AimScreenTarget, is_character) == 52);
    static_assert(
        sizeof(AimAssistSharedGlobals) == 3664 and offsetof(AimAssistSharedGlobals, screen_target_count) == 3660
    );
    static_assert(
        sizeof(AimAssistSharedPlayerState) == 24 and offsetof(AimAssistSharedPlayerState, is_extended_melee) == 21
    );
    static_assert(sizeof(AimAssistPlayerState) == 76 and offsetof(AimAssistPlayerState, is_dual_wielding) == 73);
    static_assert(sizeof(AimAssistGlobals) == 4800 and offsetof(AimAssistGlobals, lock_on_target_ent) == 4784);
    static_assert(
        offsetof(AimAssistGlobals, screen_mtx) == 80 and offsetof(AimAssistGlobals, aa_shared_glob) == 1120
    );
}
