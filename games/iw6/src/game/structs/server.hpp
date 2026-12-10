#pragma once

#include <cstddef>
#include <cstdint>

#include "game/structs/shared.hpp"

namespace crystal::game {
    struct AiCommon;
    struct Gagent;
    struct Gclient;
    struct OmnvarClientData;
    struct OmnvarGameData;
    struct Sentient;
    struct TagInfo;
    struct Turret;
    struct Vehicle;

    struct EntHandle {
        std::uint16_t number;
        std::uint16_t info_index;
    };

    struct EntityShared {
        std::uint8_t is_linked;
        std::uint8_t model_type;
        std::uint8_t sv_flags;
        std::uint8_t is_in_use;
        Bounds box;
        std::int32_t contents;
        Bounds abs_box;
        float current_origin[3];
        float current_angles[3];
        EntHandle owner_num;
        std::int32_t event_time;
    };

    struct ItemEnt {
        std::int32_t ammo_count;
        std::int32_t clip_ammo_count[2];
        Weapon weapon;
        bool dual_wield_item;
    };

    struct SpawnerEnt {
        std::int32_t team;
        std::int32_t timestamp;
        std::int32_t index;
    };

    struct TriggerEnt {
        std::int32_t threshold;
        std::int32_t accumulate;
        std::int32_t timestamp;
        std::int32_t single_user_ent_index;
        std::int32_t damage;
        bool require_look_at;
    };

    struct MoverPositions {
        float decel_time;
        float speed;
        float mid_time;
        float pos1[3];
        float pos2[3];
        float pos3[3];
    };

    struct MoverSlidedata {
        Bounds bounds;
        float velocity[3];
    };

    struct MoverEnt {
        union {
            MoverPositions pos;
            MoverSlidedata slide;
        };
        MoverPositions angle;
    };

    struct CorpseEnt {
        std::int32_t death_anim_start_time;
    };

    struct MissileFieldsGrenade {
        float predict_land_pos[3];
        std::int32_t predict_land_time;
        float wobble_cycle;
        float curve;
    };

    enum class MissileStage : std::int32_t {
        softlaunch,
        ascent,
        descent,
    };

    struct MissileFieldsNonGrenade {
        float curvature[3];
        float target_ent_offset[3];
        float target_pos[3];
        float launch_origin[3];
        MissileStage stage;
    };

    struct MissileEnt {
        std::int32_t timestamp;
        float time;
        std::int32_t time_of_birth;
        float travel_dist;
        float surface_normal[3];
        Team team;
        std::int32_t flags;
        std::int32_t antilag_time_offset;
        union {
            MissileFieldsGrenade grenade;
            MissileFieldsNonGrenade non_grenade;
        };
    };

    struct BlendEnt {
        float pos[3];
        float vel[3];
        float view_quat[4];
        bool changed;
        float accel_time;
        float decel_time;
        float start_time;
        float total_time;
    };

    enum class EntityFlags : std::int32_t {
        god_mode = 1 << 0,
        demi_god_mode = 1 << 1,
    };

    struct Gentity {
        EntityState s;
        EntityShared r;
        std::byte unknown_160[8];
        Gclient* client;
        Turret* turret;
        Gagent* agent;
        Sentient* sentient;
        Vehicle* vehicle;
        std::int64_t phys_obj_id;
        std::uint16_t model;
        std::uint8_t physics_object;
        std::uint8_t takedamage;
        std::uint8_t active;
        std::uint8_t handler;
        std::uint8_t team;
        bool free_after_event;
        std::uint16_t disconnected_links;
        ScrString classname;
        ScrString script_classname;
        ScrString script_link_name;
        ScrString target;
        ScrString targetname;
        std::uint32_t attach_ignore_collision;
        std::int32_t spawnflags;
        EntityFlags flags;
        std::int32_t event_time;
        std::int32_t clipmask;
        std::int32_t processed_frame;
        EntHandle parent;
        EntHandle track_moving_platform_entity;
        std::int32_t nextthink;
        std::int32_t health;
        std::int32_t max_health;
        union {
            ItemEnt item[2];
            SpawnerEnt spawner;
            TriggerEnt trigger;
            MoverEnt mover;
            CorpseEnt corpse;
            MissileEnt missile;
            BlendEnt blend;
        };
        EntHandle missile_target_ent;
        EntHandle remote_controlled_owner;
        std::byte unknown_24c[12];
        TagInfo* tag_info;
        Gentity* tag_children;
        std::uint16_t attach_model_names[19];
        ScrString attach_tag_names[19];
        std::int32_t use_count;
        Gentity* next_free;
        std::int32_t birth_time;
    };

    enum class SessionState : std::int32_t {
        playing,
        dead,
        spectator,
        intermission,
    };

    enum class ClientConnected : std::int32_t {
        disconnected,
        connecting,
        connected,
    };

    struct PlayerTeamState {
        std::int32_t location;
    };

    struct ClientSession {
        SessionState session_state;
        std::int32_t force_spectator_client;
        std::int32_t is_in_killcam;
        std::int32_t kill_cam_entity;
        std::int32_t kill_cam_look_at_entity;
        std::int32_t archive_time;
        std::uint16_t script_pers_id;
        ClientConnected connected;
        Usercmd cmd;
        Usercmd oldcmd;
        std::int32_t local_client;
        char newnetname[16];
        std::int32_t max_health;
        std::int32_t enter_time;
        PlayerTeamState team_state;
        std::int32_t vote_count;
        std::int32_t team_vote_count;
        float move_speed_scale_multiplier;
        std::int32_t viewmodel_index;
        std::int32_t no_spectate;
        ClientState cs;
        ScoreInfo scores;
        std::int32_t ps_offset_time;
        std::int32_t has_radar;
        std::int32_t is_radar_blocked;
        std::int32_t radar_strength;
        std::int32_t radar_show_enemy_direction;
        std::int32_t radar_mode;
        std::int32_t sighted_players;
        std::int32_t last_death_time;
        std::int32_t weapon_hud_icon_overrides[9];
        std::uint32_t unusable_ent_flags[64];
        float spectate_default_pos[3];
        float spectate_default_angles[3];
        float mlg_camera_pos[4][3];
        float mlg_camera_angles[4][3];
        std::int32_t unknown_374;
        float clan_wars_xp_modifier;
        OmnvarData* omnvars;
    };

    struct AntilagAimHistoryFrame {
        float offset[3];
        float angle_offset;
    };

    struct ViewClamp {
        float start[2];
        float current[2];
        float goal[2];
    };

    struct ViewClampState {
        ViewClamp min_;
        ViewClamp max_;
        float accel_time;
        float decel_time;
        float total_time;
        float start_time;
    };

    enum class HintType : std::int32_t {
        none,
        noicon,
        activate,
        health,
        friendly,
        weapon,
        num_hints,
    };

    enum class ClientFlags : std::int32_t {
        noclip = 1 << 0,
        ufo = 1 << 1,
    };

    struct Gclient {
        PlayerState ps;
        ClientSession sess;
        ClientFlags flags;
        std::int32_t spectator_client;
        std::int32_t cycle_spectator_client;
        std::int32_t cycle_spectator_time;
        std::int32_t last_cmd_time;
        std::int32_t buttons;
        std::int32_t oldbuttons;
        std::int32_t latched_buttons;
        std::int32_t buttons_since_last_frame;
        float old_origin[3];
        float f_gun_pitch;
        float f_gun_yaw;
        AntilagAimHistoryFrame antilag_aim_history[8];
        std::int32_t damage_blood;
        std::int32_t damage_stun;
        float damage_from[3];
        std::int32_t damage_from_world;
        std::int32_t accurate_count;
        std::int32_t accuracy_shots;
        std::int32_t accuracy_hits;
        std::int32_t inactivity_time;
        std::int32_t inactivity_warning;
        std::int32_t last_voice_time;
        std::int32_t switch_team_time;
        float current_aim_spread_scale;
        float prev_linked_inv_quat[4];
        bool prev_link_angles_set;
        bool link_rotation_moves_eye_pos;
        bool link_do_collision;
        bool link_use_tag_angles_for_view_angles;
        bool link_use_base_angles_for_view_clamp;
        float link_angles_frac;
        ViewClampState link_view_clamp;
        Gentity* persistant_powerup;
        std::int32_t portal_id;
        std::int32_t drop_weapon_time;
        std::int32_t sniper_rifle_fired_time;
        float sniper_rifle_muzzle_yaw;
        std::int32_t pc_special_picked_up_count;
        EntHandle use_hold_entity;
        std::int32_t use_hold_time;
        std::int32_t use_button_done;
        std::int32_t i_last_compass_player_info_ent;
        std::int32_t compass_ping_time;
        std::int32_t damage_time;
        float v_dmg_roll;
        float v_dmg_pitch;
        float base_angles[3];
        float base_origin[3];
        float sway_view_angles[3];
        float sway_offset[3];
        float sway_angles[3];
        float recoil_angles[3];
        float recoil_speed[3];
        float f_last_idle_factor;
        std::int32_t last_server_time;
        Weapon last_weapon;
        std::uint32_t last_weapon_alt_status : 1;
        std::uint32_t previously_firing : 1;
        std::uint32_t previously_firing_left_hand : 1;
        std::uint32_t previously_using_night_vision : 1;
        std::uint32_t previously_sprinting : 1;
        std::uint32_t previously_sprint_sliding : 1;
        std::int32_t vision_duration[6];
        char vision_name[6][64];
        std::int32_t contact_entity;
        std::int32_t last_stand;
        std::int32_t last_stand_time;
        std::int32_t hud_elem_last_assigned_sound_id;
        float locked_target_offset[3];
        ScrString attach_shield_tag_name;
        HintType hint_forced_type;
        std::uint32_t hint_forced_string;
        float grenade_throw_speed_scale;
        float grenade_throw_speed_up_scale;
    };

    struct ClientHeader {
        std::int32_t state;
        std::int32_t send_as_active;
        std::int32_t delta_message;
        std::int32_t rate_delayed;
        std::int32_t has_acked_baseline_data;
        std::int32_t huge_snapshot_sent;
        Netchan netchan;
        float predicted_origin[3];
        std::int32_t predicted_origin_server_time;
        std::int32_t migration_state;
        std::uint32_t predicted_vehicle_spline_id;
        std::int32_t predicted_vehicle_target_entity;
        float predicted_vehicle_origin[3];
        std::int32_t predicted_vehicle_server_time;
        std::int32_t acked_message[32];
        std::uint32_t acked_message_count;
        std::int32_t sent_message[32];
        std::int32_t was_killcam[32];
        std::uint32_t send_message_count;
        bool override_delta_message;
        std::int32_t override_sequence_number;
        std::int32_t sequence_resume;
        std::int32_t is_in_killcam;
    };

    struct SvscmdInfo {
        std::int32_t time;
        std::int32_t type;
        char cmd[1024];
    };

    struct ClientNetBuffers {
        SvscmdInfo reliable_command_info[128];
        char netchan_outgoing_buffer[131072];
        char netchan_incoming_buffer[2048];
    };

    enum class LiveClientDropType : std::int32_t {
        none,
        disconnect,
        rmsg_lost,
        inactive,
        count,
    };

    enum class TestClientType : std::int32_t {
        none,
        test_client,
        bot,
        count,
    };

    struct ClientSnapshot {
        PlayerState ps;
        ScoreboardInfo scores;
        std::int32_t omnvars_idx;
        std::int32_t num_entities;
        std::int32_t num_clients;
        std::int32_t first_entity;
        std::int32_t first_client;
        std::int32_t message_sent;
        std::int32_t message_sent_sequence;
        std::int32_t message_acked;
        std::int32_t message_size;
        std::int32_t server_time;
        std::int32_t time_delta;
        std::int32_t baseline_snap;
        std::int32_t num_agents;
        std::int32_t first_agent;
        std::uint32_t scriptable_count;
        std::uint32_t scriptable_first_index;
    };

    struct Client {
        ClientHeader header;
        const char* drop_reason;
        char userinfo[1024];
        std::int32_t reliable_sequence;
        std::int32_t reliable_acknowledge;
        std::int32_t reliable_sent;
        std::int32_t message_acknowledge;
        std::int32_t large_command_sequence;
        std::int32_t gamestate_message_num;
        std::int32_t challenge;
        ClientNetBuffers net_buf;
        std::int32_t cumul_think_time;
        std::int32_t begin_cmd_index;
        std::int32_t curr_cmd_index;
        Usercmd last_usercmd;
        Usercmd cmds[8];
        std::int32_t last_client_command;
        char last_client_command_string[1024];
        Gentity* gentity;
        char name[16];
        std::int32_t last_packet_time;
        std::int32_t last_connect_time;
        std::int32_t next_snapshot_time;
        std::int32_t timeout_count;
        std::int32_t ping;
        std::int32_t min_ping;
        std::int32_t curr_frame_ping;
        std::int32_t snapshot_backoff_count;
        std::int32_t rate;
        std::int32_t pure_authentic;
        std::uint32_t stream_sync_wait_bits;
        std::uint32_t stream_sync_wait_timeout;
        LiveClientDropType live_drop_request;
        char player_guid[17];
        std::uint16_t script_id;
        std::int32_t b_is_splitscreen_client;
        TestClientType test_client;
        std::int32_t server_id;
        bool using_online_stats_offline;
        std::uint8_t stats[37888];
        std::uint8_t stats_modified_flags[4736];
        bool stats_modified;
        std::uint32_t stat_packets_received;
        std::int32_t unknown_4c55c;
        std::byte unknown_4c560[9240];
        std::int32_t unknown_4e978;
        std::uint8_t unknown_4e97c;
        std::uint8_t unknown_4e97d;
        std::uint64_t unknown_4e980;
        bool send_match_data;
        std::int32_t match_data_send_time;
        std::int32_t frame_pings[16];
        ClientSnapshot frames[16];
        std::byte unknown_83550[32];
    };

    enum class Teammode : std::int32_t {
        axis_allies,
        ffa,
        num_modes,
    };

    struct SpawnVar {
        bool spawn_vars_valid;
        std::int32_t num_spawn_vars;
        std::uint32_t spawn_vars_key[64];
        char* spawn_vars_value[64];
        std::int32_t num_spawn_var_chars;
        char spawn_var_chars[2048];
    };

    struct TriggerInfo {
        std::uint16_t entnum;
        std::uint16_t other_entnum;
        std::int32_t use_count;
        std::int32_t other_use_count;
    };

    struct ComParseMark {
        std::int32_t lines;
        const char* text;
        std::int32_t unget_token;
        std::int32_t backup_lines;
        const char* backup_text;
    };

    struct CachedTagMat {
        std::int32_t time;
        std::int32_t entnum;
        ScrString name;
        float tag_mat[4][3];
    };

    struct OutlineData {
        std::int32_t ref_count;
        std::uint8_t color_index_for_client[max_clients];
        bool depth_enable_for_client[max_clients];
        std::uint32_t enabled_for_client_mask;
    };

    struct LevelLocals {
        Gclient* clients;
        OmnvarClientData* client_omnvars;
        OmnvarGameData* game_omnvars;
        Gentity* gentities;
        std::int32_t num_entities;
        Gentity* first_free_ent;
        Gentity* last_free_ent;
        Turret* turrets;
        Sentient* sentients;
        std::int32_t i_search_frame;
        Gagent* agents;
        std::int32_t initializing;
        std::int32_t client_is_spawning;
        Objective objectives[32];
        std::int32_t maxclients;
        std::int32_t maxagents;
        std::int32_t framenum;
        std::int32_t time;
        std::int32_t previous_time;
        std::int32_t frametime;
        std::int32_t start_time;
        std::int32_t team_scores[4];
        Teammode teammode;
        std::int32_t ping_update_time;
        bool team_has_radar[4];
        bool team_radar_blocked[4];
        std::int32_t team_radar_strength[4];
        std::int32_t marked_for_eyes_on;
        std::int32_t manual_name_change;
        std::int32_t num_connected_clients;
        std::int32_t sorted_clients[max_clients];
        SpawnVar spawn_var;
        std::int32_t savepersist;
        EntHandle dropped_weapon_cue[32];
        float f_fog_opaque_dist;
        float f_fog_opaque_dist_sqrd;
        std::int32_t current_player_clone;
        std::int32_t current_agent_clone;
        TriggerInfo pending_trigger_list[256];
        TriggerInfo current_trigger_list[256];
        std::int32_t pending_trigger_list_size;
        std::int32_t current_trigger_list_size;
        std::int32_t finished;
        std::int32_t b_player_ignore_radius_damage;
        std::int32_t b_player_ignore_radius_damage_latched;
        std::int32_t current_entity_think;
        void* open_script_io_file_handles[1];
        char* open_script_io_file_buffers[1];
        ComParseMark current_script_io_line_mark[1];
        CachedTagMat cached_tag_mat;
        std::int32_t script_print_channel;
        float compass_map_upper_left[2];
        float compass_map_world_size[2];
        float compass_north[2];
        float pathnode_world_size[3];
        Vehicle* vehicles;
        std::int32_t hud_elem_last_assigned_sound_id;
        OutlineData outline_data[32];
    };

    struct CachedSnapshot {
        std::int32_t archived_frame;
        std::int32_t time;
        std::int32_t num_entities;
        std::int32_t first_entity;
        std::int32_t num_clients;
        std::int32_t first_client;
        std::int32_t num_agents;
        std::int32_t first_agent;
        std::uint32_t scriptable_count;
        std::uint32_t scriptable_first_index;
        std::int32_t uses_delta;
    };

    struct ArchivedSnapshot {
        std::int32_t start;
        std::int32_t size;
    };

    struct alignas(128) ServerArchive {
        std::uint8_t archived_snapshot_buffer[2097152];
        std::int32_t next_archived_snapshot_buffer;
        std::int32_t next_archived_snapshot_frames;
        ArchivedSnapshot archived_snapshot_frames[1200];
    };

    struct ServerStatic {
        CachedSnapshot cached_snapshot_frames[512];
        ArchivedEntity* cached_snapshot_entities;
        EntityState* snapshot_entities;
        EntityState* no_delta_entities;
        ServerArchive archive;
        std::int32_t time;
        std::int32_t loopback_process_stop_time;
        std::int32_t snap_flag_server_bit;
        std::int32_t client_count;
        Client clients[max_clients];
        std::int32_t num_snapshot_entities;
        std::int32_t num_snapshot_clients;
        std::int32_t num_no_delta_entities;
        std::int32_t next_no_delta_entity;
        std::int32_t next_snapshot_entities;
        std::int32_t next_snapshot_clients;
    };

    enum class ServerState : std::int32_t {
        dead,
        game,
    };

    struct SvEntity {
        std::uint16_t world_sector;
        std::uint16_t next_entity_in_world_sector;
        std::int32_t linkcontents;
        float linkmin[2];
        float linkmax[2];
    };

    struct RecentFrame {
        bool lagged;
    };

    struct ClientMatchData {
        char def[64];
        std::uint8_t data[1200];
    };

    struct ClientsPositionArchive {
        std::int32_t time;
        bool valid[36];
        float positions[36][3];
        float angles[36][3];
    };

    struct ServerTimeStats {
        float server_time_total;
        float server_time_total_exceed;
        float server_time_max;
        std::uint32_t server_time_count;
        std::int32_t server_time_exceed_count;
        float client_msg_time_total;
        std::int32_t client_msg_count;
        float client_msg_time_max;
    };

    struct Server {
        ServerState state;
        std::int32_t time_residual;
        bool in_frame;
        std::int32_t level_time;
        bool allow_net_packets;
        std::int32_t restarting;
        std::int32_t start_frame_time;
        Cmodel* models[1024];
        std::uint16_t empty_config_string;
        std::uint16_t configstrings[3314];
        SvEntity sv_entities[max_entities];
        std::int32_t checksum;
        Gentity* gentities;
        std::int32_t num_entities;
        PlayerState* game_clients;
        std::int32_t game_client_size;
        std::int32_t skel_time_stamp;
        std::int32_t skel_mem_pos;
        std::int32_t bps_total_bytes_for_frame;
        char gametype[64];
        bool kill_server;
        const char* kill_reason;
        RecentFrame recent_frame_info[400];
        std::int32_t current_frame_num;
        char match_data_def[64];
        std::uint8_t match_data[131328];
        ClientMatchData client_match_data;
        std::int32_t send_game_states;
        std::int32_t mapcrc;
        std::int32_t next_clients_position_archive;
        ClientsPositionArchive clients_position_archive[100];
        ServerTimeStats time_stats;
        std::uint32_t cached_net_data_checksum;
    };

    struct Sentient {
        Gentity* ent;
        AiCommon* ai;
        Team e_team;
        std::int32_t i_threat_bias;
        std::int32_t i_threat_bias_group_index;
        bool b_ignore_me;
        bool b_ignore_all;
        bool origin_changed;
        float old_origin[3];
        float max_visible_dist;
        float surprised_by_me_dist_sq;
        std::int32_t i_enemy_notify_time;
        std::int32_t attacker_count;
        EntHandle last_attacker;
        EntHandle synced_melee_ent;
        EntHandle target_ent;
        EntHandle script_target_ent;
        float entity_target_threat;
        std::int32_t melee_attacker_spot[4];
        float attacker_accuracy;
        bool ignore_random_bullet_damage;
        bool do_damage_to_all;
        bool turret_invulnerability;
        bool script_target_has_tag_eye;
        Pathnode* p_claimed_node;
        Pathnode* p_prev_claimed_node;
        Pathnode* p_nearest_node;
        std::uint8_t b_nearest_node_valid;
        std::uint8_t b_nearest_node_bad;
        bool b_only_good_nearest_nodes;
        bool inuse;
        bool expendable;
        std::int32_t ban_node_time;
    };

    static_assert(sizeof(EntHandle) == 4 and offsetof(EntHandle, info_index) == 2);
    static_assert(sizeof(EntityShared) == 88 and offsetof(EntityShared, event_time) == 84);
    static_assert(sizeof(ItemEnt) == 20 and offsetof(ItemEnt, dual_wield_item) == 16);
    static_assert(sizeof(SpawnerEnt) == 12 and offsetof(SpawnerEnt, index) == 8);
    static_assert(sizeof(TriggerEnt) == 24 and offsetof(TriggerEnt, require_look_at) == 20);
    static_assert(sizeof(MoverPositions) == 48 and offsetof(MoverPositions, pos3) == 36);
    static_assert(sizeof(MoverSlidedata) == 36 and offsetof(MoverSlidedata, velocity) == 24);
    static_assert(sizeof(MoverEnt) == 96 and offsetof(MoverEnt, angle) == 48);
    static_assert(sizeof(CorpseEnt) == 4);
    static_assert(sizeof(MissileFieldsGrenade) == 24 and offsetof(MissileFieldsGrenade, curve) == 20);
    static_assert(sizeof(MissileFieldsNonGrenade) == 52 and offsetof(MissileFieldsNonGrenade, stage) == 48);
    static_assert(sizeof(MissileEnt) == 92 and offsetof(MissileEnt, antilag_time_offset) == 36);
    static_assert(sizeof(BlendEnt) == 60 and offsetof(BlendEnt, total_time) == 56);
    static_assert(sizeof(Gentity) == 752 and offsetof(Gentity, birth_time) == 744);
    static_assert(sizeof(PlayerTeamState) == 4);
    static_assert(sizeof(ClientSession) == 904 and offsetof(ClientSession, omnvars) == 896);
    static_assert(sizeof(AntilagAimHistoryFrame) == 16 and offsetof(AntilagAimHistoryFrame, angle_offset) == 12);
    static_assert(sizeof(ViewClamp) == 24 and offsetof(ViewClamp, goal) == 16);
    static_assert(sizeof(ViewClampState) == 64 and offsetof(ViewClampState, start_time) == 60);
    static_assert(sizeof(Gclient) == 14952 and offsetof(Gclient, grenade_throw_speed_up_scale) == 14948);
    static_assert(sizeof(ClientHeader) == 2072 and offsetof(ClientHeader, is_in_killcam) == 2064);
    static_assert(sizeof(SvscmdInfo) == 1032 and offsetof(SvscmdInfo, cmd) == 8);
    static_assert(sizeof(ClientNetBuffers) == 265216 and offsetof(ClientNetBuffers, netchan_incoming_buffer) == 263168);
    static_assert(sizeof(ClientSnapshot) == 13496 and offsetof(ClientSnapshot, scriptable_first_index) == 13488);
    static_assert(sizeof(Client) == 537968 and offsetof(Client, unknown_83550) == 537936);
    static_assert(sizeof(SpawnVar) == 2832 and offsetof(SpawnVar, spawn_var_chars) == 780);
    static_assert(sizeof(TriggerInfo) == 12 and offsetof(TriggerInfo, other_use_count) == 8);
    static_assert(sizeof(ComParseMark) == 32 and offsetof(ComParseMark, backup_text) == 24);
    static_assert(sizeof(CachedTagMat) == 60 and offsetof(CachedTagMat, tag_mat) == 12);
    static_assert(sizeof(OutlineData) == 44 and offsetof(OutlineData, enabled_for_client_mask) == 40);
    static_assert(sizeof(LevelLocals) == 12264 and offsetof(LevelLocals, outline_data) == 10852);
    static_assert(sizeof(CachedSnapshot) == 44 and offsetof(CachedSnapshot, uses_delta) == 40);
    static_assert(sizeof(ArchivedSnapshot) == 8 and offsetof(ArchivedSnapshot, size) == 4);
    static_assert(sizeof(ServerArchive) == 2106880 and offsetof(ServerArchive, archived_snapshot_frames) == 2097160);
    static_assert(sizeof(ServerStatic) == 11813120 and offsetof(ServerStatic, next_snapshot_clients) == 11812996);
    static_assert(sizeof(SvEntity) == 24 and offsetof(SvEntity, linkmax) == 16);
    static_assert(sizeof(RecentFrame) == 1);
    static_assert(sizeof(ClientMatchData) == 1264 and offsetof(ClientMatchData, data) == 64);
    static_assert(sizeof(ClientsPositionArchive) == 904 and offsetof(ClientsPositionArchive, angles) == 472);
    static_assert(sizeof(ServerTimeStats) == 32 and offsetof(ServerTimeStats, client_msg_time_max) == 28);
    static_assert(sizeof(Server) == 287648 and offsetof(Server, cached_net_data_checksum) == 287640);
    static_assert(sizeof(Sentient) == 144 and offsetof(Sentient, ban_node_time) == 136);
}
