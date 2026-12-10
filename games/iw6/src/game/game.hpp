#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <safetyhook.hpp>
#include <windows.h>

#include "game/structs/assets.hpp"
#include "game/structs/client.hpp"
#include "game/structs/render.hpp"
#include "game/structs/server.hpp"
#include "game/structs/shared.hpp"
#include "gui/d3d11/api.hpp"
#include "memory/address.hpp"
#include "memory/hook.hpp"
#include "memory/patch.hpp"

namespace crystal::game {
    using memory::Address;
    using memory::Call;
    using memory::Mid;
    using Span = memory::CodeSpan;
    using Registers = safetyhook::Context;
    using memory::Symbol;

    inline constexpr Address image_base{0x140000000};

    enum class ErrorCode : std::int32_t {
        drop = 1,
    };

    enum class ClanTagStyle : std::uint8_t {
        none,
        plain,
        yellow,
        red,
    };

    enum class CriticalSection : std::int32_t {
        key_bindings = 12,
    };

    enum class KeyCatcher : std::int32_t {
        console = 1 << 0,
        location_selection = 1 << 3,
        ui = 1 << 4,
        message = 1 << 5,
        lui = 1 << 6,
    };

    enum class DvarType : std::uint8_t {
        boolean,
        floating,
        vec2,
        vec3,
        vec4,
        integer,
        enumeration,
        string,
        color,
        vec3_color,
    };

    enum class DvarFlags : std::uint32_t {
        none = 0u,
        archive = 1u << 0,
        latched = 1u << 1,
        cheat = 1u << 2,
        replicated = 1u << 3,
        script_info = 1u << 4,
        saved = 1u << 7,
        external = 1u << 8,
        user_info = 1u << 9,
        server_info = 1u << 10,
        write_protected = 1u << 11,
        read_only = 1u << 13,
        auto_exec = 1u << 15,
        watched = 1u << 17,
    };

    enum class DvarSetSource : std::int32_t {
        internal,
        external,
        script,
        ui_script,
        server_command,
    };

    enum class PMemType : std::uint32_t {
        high = 1,
        low = 4,
    };

    enum class PMemSource : std::int32_t {
        script = 5,
    };

    struct SlowMotionCommon {
        bool enable;
        std::int32_t type;
        float start_timescale;
        float end_timescale;
        std::int32_t start_msec;
        std::int32_t end_msec;
        float view_timescale;
        bool view_enable;
        std::int32_t view_type;
        float view_start_timescale;
        float view_end_timescale;
        std::int32_t view_start_msec;
        std::int32_t view_end_msec;
    };

    struct GfxWindowTarget {
        HWND window;
        IDXGISwapChain* swap_chain;
        ID3D11Resource* depth_stencil;
        std::int32_t width;
        std::int32_t height;
    };

    struct ZStream {
        const std::uint8_t* next_in;
        std::uint32_t avail_in;
        std::uint32_t total_in;
        std::uint8_t* next_out;
        std::uint32_t avail_out;
        std::uint32_t total_out;
        const char* msg;
        void* state;
        void* (*zalloc)(void*, std::uint32_t, std::uint32_t);
        void (*zfree)(void*, void*);
        void* opaque;
        std::int32_t data_type;
        std::uint32_t adler;
        std::uint32_t reserved;
    };

    static_assert(sizeof(ZStream) == 0x58);

    struct Sha256State {
        std::uint64_t length;
        std::array<std::uint32_t, 8> state;
        std::uint32_t curlen;
        std::array<std::uint8_t, 64> buf;
    };

    static_assert(offsetof(Sha256State, state) == 0x08);
    static_assert(offsetof(Sha256State, curlen) == 0x28);
    static_assert(offsetof(Sha256State, buf) == 0x2C);
    static_assert(sizeof(Sha256State) == 0x70);

    struct ApexCoreInstanceSlot {
        void* object;
        std::array<std::byte, 0x28> pad;
    };

    static_assert(sizeof(ApexCoreInstanceSlot) == 0x30);

    struct PartyData;
    struct HksCompilerSettings;
    struct HksGlobal;
    struct HksActivationRecord;
    struct HksInstruction;

    enum class LuaType : std::int32_t {
        none = -1,
        nil,
        boolean,
        light_user_data,
        number,
        string,
        table,
        function,
        user_data,
        thread,
        ifunction,
        cfunction,
        ui64,
        structure,
    };

    union HksValue {
        void* pointer;
        float number;
        std::int32_t boolean;
    };

    struct HksObject {
        LuaType type;
        HksValue value;
    };

    struct HksChunkHeader {
        std::uint32_t flags;
        HksChunkHeader* next;
    };

    struct HksCallStack {
        HksActivationRecord* records;
        HksActivationRecord* last_record;
        HksActivationRecord* current;
        const HksInstruction* current_lua_pc;
        const HksInstruction* hook_return_address;
        std::int32_t hook_level;
    };

    struct HksApiStack {
        HksObject* top;
        HksObject* base;
        HksObject* alloc_top;
        HksObject* bottom;
    };

    struct LuaState {
        HksChunkHeader header;
        HksGlobal* global;
        HksCallStack call_stack;
        HksApiStack api_stack;
    };

    using LuaReader = const char* (*)(LuaState*, void*, std::size_t*);
    using LuaFunction = std::int32_t (*)(LuaState*);

    struct LuaReg {
        const char* name;
        LuaFunction function;
    };

    struct CmdFunction {
        CmdFunction* next;
        const char* name;
        void (*function)();
    };

    enum class ScrVariableType : std::int32_t {
        undefined,
        pointer,
        string,
        istring,
        vector,
        floating,
        integer,
        codepos,
        precodepos,
        function,
        builtin_function,
        builtin_method,
        stack,
        animation,
        pre_animation,
        thread,
        notify_thread,
        time_thread,
        child_thread,
        object,
        dead_entity,
        entity,
        array,
        dead_thread,
    };

    union VariableUnion {
        std::uint32_t pointer;
        ScrString string;
        const float* vector;
        float floating;
        std::int32_t integer;
        const char* function;
    };

    struct VariableValue {
        VariableUnion u;
        ScrVariableType type;
    };

    struct FunctionStack {
        const char* pos;
        std::uint32_t local_id;
        std::uint32_t local_var_count;
        VariableValue* top;
        VariableValue* start_top;
    };

    struct FunctionFrame {
        FunctionStack fs;
        std::int32_t top_type;
    };

    struct ScrVmPub {
        std::uint32_t* local_vars;
        VariableValue* maxstack;
        std::int32_t function_count;
        FunctionFrame* function_frame;
        VariableValue* top;
        std::uint32_t inparamcount;
        std::uint32_t outparamcount;
        FunctionFrame function_frame_start[32];
    };

    struct ScrEntref {
        std::uint16_t number;
        std::uint16_t class_number;
    };

    struct GameHudelem;
    struct ClientFields;

    struct GameHudelemField {
        const ScrString* name;
        std::uint32_t canonical_string;
        std::int64_t offset;
        std::int32_t type;
        std::int32_t mask;
        std::int32_t shift;
        void (*setter)(GameHudelem*, std::int32_t);
        void (*getter)(GameHudelem*, std::int32_t);
    };

    using ScrBuiltinFunction = void (*)();
    using ScrBuiltinMethod = void (*)(ScrEntref);

    struct CmdArgs {
        std::int32_t nesting;
        std::int32_t local_client[8];
        std::int32_t controller[8];
        std::int32_t argc[8];
        const char** argv[8];
    };

    struct GamePad {
        bool enabled;
        bool keyboard_enabled;
        std::uint16_t digitals;
        std::uint16_t last_digitals;
        std::array<float, 2> analogs;
        std::array<float, 2> last_analogs;
        std::array<float, 4> sticks;
        std::array<float, 4> last_sticks;
        std::array<std::array<bool, 2>, 4> stick_down;
        std::array<std::array<bool, 2>, 4> stick_down_last;
        float low_rumble;
        float high_rumble;
        std::int32_t type;
        std::int32_t handle;
    };

    template<typename T>
    struct DvarRange {
        T min;
        T max;
    };

    struct DvarEnumeration {
        std::int32_t count;
        const char* const* strings;
    };

    struct DvarUnbounded {};

    union DvarValue {
        bool boolean;
        float floating;
        std::array<float, 2> vec2;
        std::array<float, 3> vec3;
        std::array<float, 4> vec4;
        std::int32_t integer;
        std::int32_t enumeration;
        const char* string;
        std::array<std::uint8_t, 4> color;
        std::array<float, 3> vec3_color;
    };

    union DvarLimits {
        DvarUnbounded boolean;
        DvarRange<float> floating;
        DvarRange<float> vec2;
        DvarRange<float> vec3;
        DvarRange<float> vec4;
        DvarRange<std::int32_t> integer;
        DvarEnumeration enumeration;
        DvarUnbounded string;
        DvarUnbounded color;
        DvarRange<float> vec3_color;
    };

    struct Dvar {
        const char* name;
        DvarFlags flags;
        DvarType type;
        bool modified;
        DvarValue current;
        DvarValue latched;
        DvarValue reset;
        DvarLimits domain;
        bool (*domain_function)(Dvar*, DvarValue);
        Dvar* hash_next;
    };

    struct ScriptableCallbacks;
    struct ScriptableDamageEvent;

    enum class ScriptableContext : std::int32_t {
        server,
    };

    struct ScriptableEventParams {
        ScriptableContext context;
        const ScriptableCallbacks* callbacks;
        ScriptableInstance* instance;
        const ScriptableDamageEvent* damage_event;
        std::uint32_t scriptable_index;
        std::uint32_t part_index;
        std::uint32_t object_index;
    };

    struct ScriptableWorldMap {
        std::uint16_t part_count;
        std::uint16_t indices[992];
    };

    enum class GlassPieceState : std::uint8_t {
        intact,
        damaged,
        destroyed,
        deleted,
    };

    struct CgGlassPieceChange {
        GlassPieceState state;
        std::uint8_t impact_dir;
        std::array<std::uint8_t, 2> impact_pos;
    };

    struct IwSteamClient {
        std::byte unknown_0[466];
        char persona_name[128];
    };

    struct StructuredDataBuffer {
        std::uint8_t* data;
        std::uint32_t size;
    };

    struct StructuredDataLookup {
        StructuredDataDef* def;
        StructuredDataType* type;
        std::uint32_t offset;
        std::int32_t error;
    };

    static_assert(sizeof(GfxWindowTarget) == 32 and offsetof(GfxWindowTarget, width) == 24);
    static_assert(sizeof(HksObject) == 16 and offsetof(HksObject, value) == 8);
    static_assert(sizeof(HksCallStack) == 48 and offsetof(HksCallStack, hook_level) == 40);
    static_assert(offsetof(LuaState, call_stack) == 24 and offsetof(LuaState, api_stack) == 72);
    static_assert(sizeof(LuaReg) == 16 and offsetof(LuaReg, function) == 8);
    static_assert(offsetof(IwSteamClient, persona_name) == 466);
    static_assert(sizeof(StructuredDataBuffer) == 16 and offsetof(StructuredDataBuffer, size) == 8);
    static_assert(sizeof(StructuredDataLookup) == 24 and offsetof(StructuredDataLookup, error) == 20);
    static_assert(sizeof(ScrEntref) == 4 and offsetof(ScrEntref, class_number) == 2);
    static_assert(sizeof(VariableValue) == 16 and offsetof(VariableValue, type) == 8);
    static_assert(sizeof(FunctionFrame) == 40 and offsetof(FunctionFrame, top_type) == 32);
    static_assert(offsetof(ScrVmPub, outparamcount) == 44 and offsetof(ScrVmPub, function_frame_start) == 48);
    static_assert(sizeof(GameHudelemField) == 56 and offsetof(GameHudelemField, getter) == 48);
    static_assert(sizeof(CmdArgs) == 168 and offsetof(CmdArgs, argv) == 104);
    static_assert(sizeof(GamePad) == 88 and offsetof(GamePad, sticks) == 24 and offsetof(GamePad, type) == 80);
    static_assert(sizeof(Dvar) == 96 and offsetof(Dvar, hash_next) == 88);
    static_assert(sizeof(SlowMotionCommon) == 52 and offsetof(SlowMotionCommon, view_end_msec) == 48);
    static_assert(sizeof(CgGlassPieceChange) == 4 and offsetof(CgGlassPieceChange, impact_pos) == 2);
    static_assert(sizeof(ScriptableEventParams) == 48 and offsetof(ScriptableEventParams, object_index) == 40);
    static_assert(sizeof(ScriptableWorldMap) == 1986 and offsetof(ScriptableWorldMap, indices) == 2);

    inline constexpr Symbol<void(AimAssistGlobals*, const AimScreenTarget*)> aim_assist_add_to_target_list{
        0x140176F60
    };
    inline constexpr Symbol<AimScreenTarget*(AimAssistSharedGlobals*, float, float, float)>
        aim_assist_get_best_target{0x1401780A0};
    inline constexpr Symbol<void(LocalClientNum, const float*, const float*, const float*, float, float)>
        aim_assist_update_screen_targets{0x140178780};
    inline constexpr Call aim_assist_update_screen_targets_add{0x140178C84, aim_assist_add_to_target_list};
    inline constexpr Symbol<AimAssistGlobals> aim_assist_globals{0x140C82410};
    inline constexpr Call bg_aim_assist_apply_auto_melee_best_target{0x140178F3F, aim_assist_get_best_target};
    inline constexpr Span bg_aim_assist_apply_auto_melee_extended_range{
        .begin = Address{0x140178F21},
        .end = Address{0x140178F2F},
    };
    inline constexpr Mid<PmFlags, const AimAssistSharedPlayerState*> bg_aim_assist_apply_auto_melee_charge_stance{
        .address = 0x140178F81,
        .operands = {&Registers::rcx, &Registers::rsi},
    };

    inline constexpr Symbol<void(const float*, float*, float*, float*)> angle_vectors{0x14052CB60};
    inline constexpr Symbol<void(const float*, float*)> vectoangles{0x14052C6D0};

    inline constexpr Symbol<void(std::int32_t, std::int32_t, PlayerState*)>
        bg_add_predictable_event_to_playerstate{0x14025B550};
    inline constexpr Symbol<bool(Weapon, bool, XAnimParts**, XAnimParts**)>
        bg_build_weapon_anim_arrays{0x14027FFA0};
    inline constexpr Symbol<void(WeaponMovementState*, float*, float*, std::int32_t)>
        bg_calculate_weapon_movement{0x14028D960};
    inline constexpr Symbol<void(WeaponMovementState*)> bg_calculate_weapon_movement_sway{0x14028EB50};
    inline constexpr Mid<Contents> bg_check_prone_valid_mask{
        .address = 0x14025BBBE,
        .operands = {&Registers::r14},
    };
    inline constexpr Symbol<void(const Trajectory*, std::int32_t, float*)> bg_evaluate_trajectory{0x14025C950};
    inline constexpr Symbol<Weapon(const char*)> bg_find_weapon_for_name{0x14027D1D0};
    inline constexpr Symbol<std::int32_t(const PlayerState*, Weapon, bool, PlayerHandIndex)>
        bg_get_ammo_in_clip_for_weapon{0x140271EA0};
    inline constexpr Symbol<std::int32_t(const PlayerState*, Weapon, bool)> bg_get_ammo_not_in_clip{0x140271F60};
    inline constexpr Symbol<std::int32_t(const PlayerState*, Weapon, bool)> bg_get_clip_size{0x1402828A0};
    inline constexpr Symbol<void(const PlayerState*, Weapon, bool, bool, std::int32_t*, std::int32_t*)>
        bg_get_fire_time{0x140283110};
    inline constexpr Symbol<float(const PlayerState*, Weapon, bool)> bg_get_melee_auto_aim_range{0x140284400};
    inline constexpr Symbol<void(const PlayerState*, bool, bool, std::int32_t*, std::int32_t*, WeapAnimFiles)>
        bg_get_melee_charge_time{0x140284540};
    inline constexpr Symbol<float(Weapon, bool)> bg_get_melee_height{0x1402847A0};
    inline constexpr Symbol<float(std::int32_t, Weapon, bool)> bg_get_melee_range{0x140284820};
    inline constexpr Symbol<void(const PlayerState*, bool, bool, std::int32_t*, std::int32_t*)>
        bg_get_melee_time{0x1402848C0};
    inline constexpr Symbol<float(Weapon, bool)> bg_get_melee_width{0x140284A60};
    inline constexpr Symbol<std::int32_t(const PlayerState*, std::uint8_t)>
        bg_melee_charge_should_lock_view{0x14025DEE0};
    inline constexpr Symbol<const ADSOverlay*(Weapon, bool)> bg_get_overlay{0x140284DD0};
    inline constexpr Symbol<void(const PlayerState*, float*, std::int32_t)> bg_get_player_eye_position{0x14025D4B0};
    inline constexpr Symbol<float(Weapon, bool, std::int32_t)> bg_get_surface_penetration_depth{0x14027D2C0};
    inline constexpr Symbol<Weapon(const PlayerState*)> bg_get_viewmodel_weapon{0x14027D510};
    inline constexpr Symbol<char*(Weapon, bool, char*, std::uint32_t)> bg_get_weapon_name_complete{0x14027D780};
    inline constexpr Symbol<bool(Weapon, bool)> bg_is_aim_down_sight{0x1402867F0};
    inline constexpr Symbol<bool(Weapon, bool)> bg_is_bolt_action{0x140286970};
    inline constexpr Symbol<const std::uint32_t> bg_last_parsed_weapon_index{0x141885680};
    inline constexpr Symbol<std::int32_t(Weapon, bool)> bg_max_ammo{0x140287960};
    inline constexpr Symbol<std::int32_t(const PlayerState*, Weapon)> bg_player_has_weapon{0x140222D90};
    inline constexpr Symbol<void(const PlayerState*, EntityState*, std::int32_t)>
        bg_player_state_to_entity_state{0x14025E340};
    inline constexpr Symbol<void(std::uint32_t, bool)> bg_setup_weapon_index{0x14027E120};
    inline constexpr Symbol<std::int32_t(Weapon, bool)> bg_start_ammo{0x14028AC70};
    inline constexpr Symbol<void(Pmove*, Pml*, std::int32_t)> bg_update_movement_dir{0x140256FF0};
    inline constexpr Symbol<bool(const PlayerState*)> bg_using_alternate{0x140272410};
    inline constexpr Symbol<std::int32_t(const PlayerState*, WeapAnimFiles, PlayerHandIndex, std::uint8_t)>
        bg_view_model_anim_exists{0x14028B680};
    inline constexpr Symbol<WeaponCompleteDef*> bg_weapon_complete_defs{0x141885690};
    inline constexpr Symbol<const WeaponDef*(Weapon, bool)> bg_weapon_def{0x1402601B0};
    inline constexpr Symbol<bool(Weapon)> bg_weapon_is_dual_wield{0x14028C9F0};
    inline constexpr Symbol<void(PlayerState*)> jump_apply_slowdown{0x140257370};
    inline constexpr Symbol<bool(Pmove*, Pml*)> jump_check{0x140257400};
    inline constexpr Symbol<void(PlayerState*)> jump_clear_state{0x140257890};
    inline constexpr Symbol<const float> jump_default_height{0x1407CD2F8};
    inline constexpr Symbol<float(Pmove*)> jump_get_jump_height{0x1402578B0};
    inline constexpr Symbol<const float> jump_ladder_push_speed{0x1407B3974};
    inline constexpr Symbol<void(PlayerState*, std::uint32_t)> pm_add_event{0x1402631B0};
    inline constexpr Symbol<void(Pmove*, std::int32_t)> pm_add_touch_ent{0x1402631C0};
    inline constexpr Symbol<void(Pmove*, Pml*)> pm_air_move{0x140263210};
    inline constexpr Symbol<const float> pm_back_speed_scale{0x1407B4490};
    inline constexpr Symbol<void(Pmove*, Weapon, bool, bool, std::uint32_t*)> pm_begin_weapon_change{0x140272CD0};
    inline constexpr Mid<bool, const Pmove*> pm_begin_weapon_change_instant{
        .address = 0x140272FF9,
        .operands = {&Registers::r14, memory::Operand{&Registers::rsp, 0xA0}},
    };
    inline constexpr Mid<Trace> pm_check_duck_stand_trace{
        .address = 0x140263C79,
        .operands = {memory::Operand{&Registers::rbp, -0x30}},
    };
    inline constexpr Symbol<float(Pmove*, Usercmd*)> pm_cmd_scale_walk{0x1402648C0};
    inline constexpr Symbol<void(PlayerState*, Pml*)> pm_crash_land{0x140264E30};
    inline constexpr Symbol<std::int32_t(const PlayerState*, std::int32_t)> pm_get_sprint_left{0x140265EC0};
    inline constexpr Symbol<void(Pmove*, Pml*)> pm_ground_trace{0x140265FC0};
    inline constexpr Span pm_ladder_move_pitch_scale{
        .begin = Address{0x1402669D7},
        .end = Address{0x1402669DC},
    };
    inline constexpr Symbol<void(PlayerState*)> pm_melee_charge_clear{0x1402674B0};
    inline constexpr Symbol<void(Pmove*, Pml*)> pm_melee_charge_start{0x1402674D0};
    inline constexpr Symbol<void(Pmove*, Pml*)> pm_melee_charge_update{0x1402675E0};
    inline constexpr Symbol<bool(const Pmove*, float*, float*)> pm_melee_get_entity_origin_velocity{0x1402678A0};
    inline constexpr Symbol<
        void(Pmove*, Trace*, const float*, const float*, const Bounds*, std::int32_t, Contents)
    > pm_player_trace{0x14026A1E0};
    inline constexpr std::array pm_check_ladder_move_traces{
        Call{0x140264449, pm_player_trace},
        Call{0x140264528, pm_player_trace},
    };
    inline constexpr std::array pm_jitter_point_traces{
        Call{0x140264CF7, pm_player_trace},
        Call{0x140264D4C, pm_player_trace},
    };
    inline constexpr Symbol<void(const float*, const float*, float*)> pm_project_velocity{0x140267CC0};
    inline constexpr Symbol<void(Pmove*, Pml*, std::int32_t, std::int32_t)> pm_step_slide_move{0x14026D2D0};
    inline constexpr std::array pm_step_slide_move_clear_jumps{
        Call{0x14026D356, jump_clear_state},
        Call{0x14026D3EC, jump_clear_state},
    };
    inline constexpr Call pm_step_slide_move_step_down_trace{0x14026D8BA, pm_player_trace};
    inline constexpr Symbol<const float> pm_strafe_speed_scale{0x1407B7750};
    inline constexpr Symbol<void(Pmove*, PlayerState*, float, Usercmd*, std::uint8_t)>
        pm_update_view_angles{0x140268A60};
    inline constexpr Symbol<void(Pmove*, Pml*)> pm_walk_move{0x140269E90};
    inline constexpr Symbol<std::uint32_t(const PlayerState*, Weapon, PlayerHandIndex, std::uint32_t)>
        pm_get_weapon_fire_button{0x1402736E0};
    inline constexpr Symbol<void(Pmove*, Pml*)> pm_weapon{0x1402744C0};
    inline constexpr Symbol<
        void(Pmove*, WeaponAnimNumber, std::uint32_t, float, std::uint32_t, PlayerHandIndex)
    > pm_weapon_begin_weapon_raise{0x1402761F0};
    inline constexpr Call pm_weapon_check_for_change_weapon_raise{0x140276788, pm_weapon_begin_weapon_raise};
    inline constexpr Call pm_weapon_check_for_off_hand_lock_view{0x140276B9B, bg_melee_charge_should_lock_view};
    inline constexpr Symbol<void(Pmove*, WeaponState, std::uint32_t*)> pm_weapon_finish_weapon_change{0x140277E60};
    inline constexpr Symbol<void(Pmove*, PlayerHandIndex)> pm_weapon_idle{0x1402789E0};
    inline constexpr Symbol<void(Pmove*, std::int32_t, PlayerState*, std::uint32_t*)> pm_weapon_melee_init{0x140279550};
    inline constexpr Call pm_weapon_melee_init_fire{0x14027971F, pm_add_event};
    inline constexpr Symbol<bool(Pmove*)> pm_weapon_melee_use_charge_anim{0x1402799C0};
    inline constexpr Symbol<void(Pmove*)> pm_weapon_off_hand_prepare{0x14027A500};
    inline constexpr Span pm_weapon_process_state_melee_miss_anim{
        .begin = Address{0x140275968},
        .end = Address{0x14027596D},
    };
    inline constexpr Mid<PlayerState*, PlayerHandIndex> pm_weapon_process_state_melee_result{
        .address = 0x1402758DE,
        .operands = {&Registers::rbx, &Registers::rbp},
    };
    inline constexpr Symbol<void(PlayerState*, Weapon, bool, std::int32_t, PlayerHandIndex)>
        pm_weapon_use_ammo{0x14027CE30};
    inline constexpr Symbol<void(Pmove*)> pmove{0x14026A4E0};
    inline constexpr Symbol<void(Pmove*)> pmove_single{0x14026A740};
    inline constexpr Symbol<PmoveHandler> pmove_handlers{0x140923470};
    inline constexpr Symbol<std::int32_t(const char*, ...)> printf{0x140191ED0};
    inline constexpr Symbol<std::int32_t(const char*, ...)> lui_interface_debug_print{0x14021CF90};
    inline constexpr Symbol<void(const char*)> lui_interface_warning{0x14021E640};
    inline constexpr Symbol<void(const float*, const float*, float*)> project_point_on_plane{0x14052ABA0};

    inline constexpr Symbol<void(LocalClientNum, void (*)(LocalClientNum))> cbuf_add_call{0x14043C260};
    inline constexpr Symbol<void(std::int32_t, const char*)> cbuf_add_text{0x14043C2E0};
    inline constexpr Symbol<void(std::int32_t, std::int32_t)> cbuf_execute{0x14043C3C0};
    inline constexpr Symbol<void()> cbuf_init{0x14043C6D0};
    inline constexpr Symbol<void(std::int32_t, const char*)> cbuf_insert_text{0x14043C710};
    inline constexpr Symbol<void()> cbuf_add_server_text_f{0x14043C2D0};
    inline constexpr Symbol<void(const char*, void (*)(), CmdFunction*)> cmd_add_command_internal{0x14043C7D0};
    inline constexpr Symbol<void(const char*, void (*)(), CmdFunction*)> cmd_add_server_command_internal{0x14043C840};
    inline constexpr Symbol<void(const char*)> cmd_remove_command{0x14043D3D0};
    inline constexpr Symbol<void()> cmd_com_error_cleanup{0x14043CA60};
    inline constexpr Symbol<void()> cmd_exec_f{0x14043CB30};
    inline constexpr Symbol<void(std::int32_t, std::int32_t, const char*)> cmd_execute_whitelisted_command{0x14043D060};
    inline constexpr Symbol<void()> cmd_wait_f{0x14043D980};
    inline constexpr Symbol<void(std::int32_t, std::int32_t, const char*)> cmd_execute_single_command{0x14043CCC0};
    inline constexpr Symbol<void(const char*)> cmd_tokenize_string{0x14043D500};
    inline constexpr Symbol<void()> cmd_end_tokenized_string{0x14043CAF0};
    inline constexpr Symbol<CmdArgs> cmd_args{0x14467E270};
    inline constexpr Symbol<CmdFunction*> cmd_functions{0x14467E3C8};
    inline constexpr Symbol<CmdArgs> sv_cmd_args{0x14467E320};

    inline constexpr Symbol<Cg> cg{0x1418BAF00};
    inline constexpr Symbol<Cgs> cgs{0x1419CAE80};
    inline constexpr Symbol<Centity> cg_entities{0x1419D3650};
    inline constexpr std::array action_slot_usage_allowed_weapon_state_checks{
        Span{
            .begin = Address{0x1402E9B2D},
            .end = Address{0x1402E9B4B},
        },
        Span{
            .begin = Address{0x1402E9B65},
            .end = Address{0x1402E9B7C},
        },
        Span{
            .begin = Address{0x1402E9BBF},
            .end = Address{0x1402E9BCD},
        },
    };
    inline constexpr Symbol<
        bool(LocalClientNum, BulletFireParams*, const WeaponDef*, const Centity*, BulletTraceResults*, std::int32_t)
    > cg_bullet_trace{0x1402EBAA0};
    inline constexpr Symbol<void(XAnimParts* const*, WeaponXAnim*)> cg_create_weapon_view_model_x_anim{0x1402EC710};
    inline constexpr Symbol<void(LocalClientNum, Weapon, ClientPlayerWeaponInfo*)>
        cg_create_weapon_view_model_x_anim_defs{0x1402EC860};
    inline constexpr Mid<Weapon> cg_create_weapon_view_model_x_anim_defs_alt_mode{
        .address = 0x1402ECA72,
        .operands = {&Registers::rbx},
    };
    inline constexpr Symbol<std::int32_t(LocalClientNum, std::int32_t, ScrString, float*)>
        cg_get_entity_world_tag_position{0x1402A9A60};
    inline constexpr Symbol<const Cpose*(LocalClientNum, std::int32_t)> cg_get_pose{0x1402A9C60};
    inline constexpr Symbol<void(const Cpose*, float*)> cg_get_pose_angles{0x1402A9CA0};
    inline constexpr Symbol<void(const Cpose*, float*)> cg_get_pose_origin{0x1402A9D10};
    inline constexpr Symbol<const PlayerState*(LocalClientNum)> cg_get_predicted_player_state{0x1402B6F40};
    inline constexpr Symbol<void(LocalClientNum)> cg_glass_apply_changes{0x1402B0F70};
    inline constexpr Symbol<CgGlassPieceChange> cg_glass_changes{0x1418A73F0};
    inline constexpr Symbol<void(bool)> cg_glass_init{0x1402B12C0};
    inline constexpr Symbol<void()> cg_glass_shutdown{0x1402B1670};
    inline constexpr Symbol<bool(LocalClientNum)> cg_is_player_reloading{0x1402EEDF0};
    inline constexpr Symbol<Pmove> cg_pmove{0x141AFADC0};
    inline constexpr Symbol<bool(LocalClientNum, Weapon, std::int32_t)> cg_select_weapon{0x1402EFF60};
    inline constexpr Symbol<void(LocalClientNum)> cg_add_view_weapon{0x1402EA850};
    inline constexpr Symbol<WeaponHand> cg_view_model_hand{0x141AF5650};
    inline constexpr Symbol<
        void(LocalClientNum, Weapon, PlayerHandIndex, WeapAnimFiles, WeapAnimFiles, float)
    > start_weapon_anim{0x1402F7A40};
    inline constexpr Symbol<void(LocalClientNum, const PlayerState*, PlayerHandIndex)>
        weapon_run_x_model_anims{0x1402F8A20};
    inline constexpr Symbol<float(const XAnimTree*, std::uint32_t)> x_anim_get_time{0x140557910};
    inline constexpr Symbol<void(XAnimTree*, std::uint32_t, float)> x_anim_set_time{0x140559610};
    inline constexpr Symbol<const XAnimInfo> x_anim_info{0x147A146A0};
    inline constexpr Symbol<PlayerHandIndex(const PlayerState*)> bg_player_last_weapon_hand_for_view_weapon{0x140287FA0};

    inline constexpr Symbol<const GfxBackEndData* const> front_end_data_out{0x14804CD80};
    inline constexpr Symbol<const GfxBackEndData> gfx_back_end_frame_a{0x14804CE00};
    inline constexpr Symbol<const GfxBackEndData> gfx_back_end_frame_b{0x148691E80};
    inline constexpr Symbol<ID3D11RasterizerState* const[32]> gfx_rasterizer_states{0x14801E880};
    inline constexpr Symbol<const GfxBackEndData*()> r_toggle_smp_frame{0x14064F870};
    inline constexpr Mid<GfxCmdBufSourceState*> r_derive_projection_matrix_depth_hack{
        .address = 0x140663061,
        .operands = {&Registers::rcx},
    };
    inline constexpr Symbol<std::int32_t(
        GfxDrawCallback*,
        const void*,
        GfxCmdBufSourceState*,
        const GfxSceneDef*,
        const GfxViewParms*,
        GfxDrawCallOutput*
    )> r_draw_call{0x140663460};
    inline constexpr Symbol<void(GfxCmdBufState*, const GfxDrawPrimArgs*)> r_draw_indexed_primitive{0x1406636C0};

    inline constexpr Symbol<void(std::int32_t, std::int32_t)> cl_char_event{0x140306710};
    inline constexpr Symbol<Usercmd*(Usercmd*, LocalClientNum)> cl_create_cmd{0x140305DB0};
    inline constexpr Symbol<void(std::int32_t, std::int32_t, std::int32_t, std::int32_t)> cl_exec_binding{0x140302D40};
    inline constexpr auto cl_executed_bindings = 97uz;
    inline constexpr Symbol<void(std::int32_t, const char*)> cl_forward_command_to_server{0x14030B3D0};
    inline constexpr Symbol<std::int32_t(std::int32_t, const char*, char*, std::int32_t)>
        cl_get_key_binding_internal{0x1403067D0};
    inline constexpr Symbol<void(std::int32_t, KeyNum, std::int32_t, std::uint32_t)>
        cl_gamepad_button_event_for_port{0x140301FC0};
    inline constexpr Symbol<void(std::int32_t, std::int32_t, KeyNum, std::int32_t, std::uint32_t)>
        cl_gamepad_button_event{0x140301B70};
    inline constexpr Symbol<void(std::int32_t, KeyNum, std::int32_t, std::uint32_t)> cl_key_event{0x140306970};
    inline constexpr Symbol<std::int32_t(std::int32_t, std::int32_t, std::int32_t, std::int32_t)>
        cl_mouse_event{0x140304D50};
    inline constexpr Symbol<
        char(std::int32_t, std::int32_t, const char*, std::int32_t, std::int32_t, char, std::int32_t)
    > cl_console_print_add_line{0x1402FEC60};
    inline constexpr Symbol<
        std::int32_t(LocalClientNum, std::int32_t, char*, std::int32_t, char*, std::int32_t, char)
    > cl_get_client_name_and_clan_tag_colorize{0x140313170};
    inline constexpr Symbol<std::int32_t(LocalClientNum, std::int32_t, char*, std::int32_t, char)>
        cl_get_client_name_colorize{0x1403133F0};
    inline constexpr Symbol<const char*(std::int32_t)> cl_get_config_string{0x1402FCE20};
    inline constexpr Symbol<void()> cl_live_start_private_match_host{0x14030CED0};
    inline constexpr Symbol<std::int32_t(LocalClientNum)> cl_is_cgame_initialized{0x1402FD980};
    inline constexpr Symbol<std::int32_t(LocalClientNum)> cl_local_client_is_in_game{0x1403137A0};
    inline constexpr Symbol<void(LocalClientNum)> cl_write_packet{0x140305960};
    inline constexpr Symbol<ClientUIActive> client_ui_active{0x141B358B0};
    inline constexpr Symbol<ClientActive> cl{0x141B35AB0};
    inline constexpr Symbol<ClientConnection> clc{0x141E09190};
    inline constexpr Symbol<ClientStatic> cls{0x141E6A7A0};
    inline constexpr Symbol<void()> scr_update_screen{0x140312EA0};
    inline constexpr Span scr_update_screen_frontend_throttle{
        .begin = Address{0x140312EBF},
        .end = Address{0x140312EEE},
    };

    inline constexpr auto bind_command_count = 101uz;
    inline constexpr Symbol<const std::array<const char*, bind_command_count>> bind_commands{0x1409252E0};
    inline constexpr Symbol<void()> key_bind_f{0x140307930};
    inline constexpr Symbol<std::int32_t(std::int32_t, KeyNum)> key_get_binding{0x140307A50};
    inline constexpr Symbol<const char*(std::int32_t, std::int32_t)> key_get_binding_command{0x1403068F0};
    inline constexpr Symbol<std::int32_t(const char*)> key_get_binding_for_cmd{0x140307A70};
    inline constexpr Symbol<std::int32_t(std::int32_t, const char*, KeyNum*)> key_get_command_assignment{0x140307AD0};
    inline constexpr Symbol<std::int32_t(std::int32_t, KeyNum)> key_is_down{0x140307B80};
    inline constexpr Symbol<bool(KeyNum)> key_is_valid_game_pad_char{0x140307BB0};
    inline constexpr Symbol<const char*(KeyNum, std::int32_t, std::int32_t)> key_keynum_to_string{0x140307BD0};
    inline constexpr Symbol<void(KeyNum, char*, std::int32_t, std::int32_t)> key_keynum_to_string_buf{0x140313800};
    inline constexpr Symbol<void(std::int32_t, KeyNum, std::int32_t)> key_set_binding{0x140307D90};
    inline constexpr Symbol<std::int32_t(const char*)> key_string_to_keynum{0x140307E70};
    inline constexpr Symbol<void()> key_unbind_f{0x140308110};
    inline constexpr Symbol<void()> key_unbindall_f{0x140308160};
    inline constexpr Symbol<void(std::int32_t, std::int64_t)> key_write_bindings{0x140308210};

    inline constexpr Symbol<GamePad> gamepads{0x147A09D00};
    inline constexpr Symbol<void()> gpad_update_all{0x1405444D0};
    inline constexpr Symbol<void(CriticalSection)> sys_enter_critical_section{0x140541B10};
    inline constexpr Symbol<void(CriticalSection)> sys_leave_critical_section{0x140541B80};
    inline constexpr Symbol<std::int32_t()> sys_milliseconds{0x14054A9C0};

    inline constexpr Symbol<void(Gentity*)> cmd_lui_notify_server_f{0x1403D85A0};
    inline constexpr Symbol<std::int32_t(NetConstStringType, std::uint32_t, const char**)>
        net_const_string_map_get_string_at_index{0x14024BA10};
    inline constexpr Symbol<void(std::int32_t)> client_begin{0x1403CD9D0};
    inline constexpr Symbol<void(std::int32_t)> client_command{0x1403D8880};
    inline constexpr Symbol<const char*(std::int32_t, std::uint16_t)> client_connect{0x1403CDAC0};
    inline constexpr Symbol<void(std::int32_t, const char*)> client_disconnect{0x1403CDD60};
    inline constexpr Symbol<void(Gentity*)> client_end_frame{0x1403C8BC0};
    inline constexpr Symbol<void(Gentity*, const float*, const float*)> client_spawn{0x1403CDFB0};
    inline constexpr Symbol<void(Gentity*, Usercmd*)> client_think_real{0x1403C9540};
    inline constexpr Call client_think_real_pmove{0x1403C9A7E, pmove};
    inline constexpr Symbol<void(const Gclient*, const ClientFields*)> client_scr_get_name{0x1403CD8B0};
    inline constexpr Symbol<void(std::int32_t)> client_userinfo_changed{0x1403CE530};
    inline constexpr Symbol<void(ScrEntref)> player_cmd_set_rank{0x1403D7250};
    inline constexpr Symbol<void(ScrEntref)> player_cmd_suicide{0x1403D6240};
    inline constexpr Symbol<void(Gentity*, const float*)> set_client_view_angle{0x1403CECC0};
    inline constexpr Symbol<std::int32_t(Gentity*)> stuck_in_client{0x1403CCE30};
    inline constexpr Symbol<void(Gentity*, Usercmd*)> spectator_think{0x1403CCC70};
    inline constexpr Symbol<void(Gentity*, const float*, const float*)> teleport_player{0x1403E8130};

    inline constexpr Symbol<void(const char*, char*, std::int32_t)> com_clean_name{0x14053DD80};
    inline constexpr Symbol<void(ErrorCode, const char*, ...)> com_error{0x140457950};
    inline constexpr Symbol<float> com_code_time_scale{0x144734D2C};
    inline constexpr Symbol<void()> com_frame_try_block_function{0x140458230};
    inline constexpr Symbol<void()> com_quit_f{0x140459C60};
    inline constexpr Symbol<void()> com_register_dvars{0x140458DC0};
    inline constexpr Symbol<void(float, float, std::int32_t)> com_set_slow_motion{0x14045AED0};
    inline constexpr Symbol<SlowMotionCommon> com_slow_motion{0x144734C58};

    inline constexpr Symbol<ClipMap> cm{0x144677F80};
    inline constexpr Symbol<std::int32_t(ScriptableInstance*)> scriptable_bg_update_current_model{0x14046DBE0};
    inline constexpr Symbol<void(LocalClientNum, std::uint32_t)> scriptable_cl_add_instance_to_update_list{0x140468B80};
    inline constexpr Symbol<ScriptableInstance*> scriptable_cl_instances{0x144819B98};
    inline constexpr Symbol<const ScriptableCallbacks> scriptable_sv_callbacks{0x14092D610};
    inline constexpr Symbol<void(const ScriptableEventParams*)> scriptable_sv_shutdown_active_events{0x14046E220};
    inline constexpr Symbol<void(std::uint32_t, std::uint32_t)> scriptable_sv_update_model_and_collision{0x140470720};
    inline constexpr Symbol<void(const ScriptableEventParams*)> scriptable_sv_update_part_visibility{0x14046E8B0};
    inline constexpr Symbol<ScriptableWorld> scriptable_sv_world{0x14481A3A0};
    inline constexpr Symbol<const ScriptableWorldMap> scriptable_sv_world_map{0x14481A5A0};

    inline constexpr Symbol<const XModel*(const DObj*, std::int32_t)> dobj_get_model{0x1405534F0};
    inline constexpr Symbol<std::int32_t(const DObj*)> dobj_get_num_models{0x140553640};

    inline constexpr Symbol<XAssetHeader(XAssetType, const char*, std::int32_t)> db_find_x_asset_header{0x140364910};
    inline constexpr Symbol<void(XAssetType, void (*)(XAssetHeader, void*), void*, bool)>
        db_enum_x_assets_fast_file{0x140364550};
    inline constexpr Symbol<void(const RawFile*, char*, std::int32_t)> db_get_raw_buffer{0x1403653F0};
    inline constexpr Symbol<std::int32_t(XAssetType, const char*)> db_is_x_asset_default{0x140365A30};
    inline constexpr Symbol<bool(XAssetType, const char*)> db_x_asset_exists{0x140369960};
    inline constexpr Symbol<ZStream> db_load_stream{0x1420486F8};
    inline constexpr Symbol<std::int32_t(ZStream*, std::int32_t, std::int32_t)> db_auth_load_inflate{0x140341340};
    inline constexpr Symbol<void(void*, void*, void*)> db_load_xfile{0x140341980};
    inline constexpr Symbol<std::int32_t(std::uint32_t)> db_inflate_init{0x140341F00};
    inline constexpr Symbol<std::int32_t()> db_inflate_init_force_no_secure{0x140341F40};
    inline constexpr Symbol<void()> db_wait_xfile_stage{0x140342130};
    inline constexpr Symbol<std::uint32_t(std::uint8_t*, std::uint32_t, std::int32_t)> db_read_xfile{0x140342260};
    inline constexpr Symbol<void*(XAssetType, void**)> db_link_xasset_entry1{0x140365EC0};
    inline constexpr Symbol<std::int32_t(ZStream*, std::int32_t)> db_inflate{0x140697820};
    inline constexpr Symbol<std::int32_t(ZStream*)> db_inflate_end{0x140697C70};
    inline constexpr Symbol<std::int32_t(ZStream*, std::int32_t, const char*, std::int32_t)> db_inflate_init2{
        0x140697CD0
    };
    inline constexpr Symbol<std::int32_t(Sha256State*, const std::uint8_t*, std::uint32_t)> sha256_process{0x140721610};
    inline constexpr Symbol<std::int32_t(Sha256State*, const std::uint8_t*)> sha256_compress{0x1407218C0};
    inline constexpr Symbol<std::int64_t(const void*, std::size_t, std::int64_t)> fs_write{0x1405270B0};

    inline constexpr Symbol<ID3D11Device*> dx_device{0x14801C228};
    inline constexpr Symbol<ID3D11DeviceContext*> dx_context{0x14801C230};
    inline constexpr Symbol<std::int32_t> dx_target_window_index{0x148023EEC};
    inline constexpr Symbol<GfxWindowTarget> dx_windows{0x148023EF8};

    inline constexpr std::size_t dvar_pool_size = 4352uz;
    inline constexpr Symbol<Dvar> dvar_pool{0x147835260};
    inline constexpr Symbol<const Dvar*(const char*)> dvar_find_var{0x1405355C0};
    inline constexpr Symbol<Dvar*(const char*)> dvar_find_malleable_var{0x1405354D0};
    inline constexpr Symbol<void(void (*)(const Dvar*, void*), void*)> dvar_for_each{0x1405355D0};
    inline constexpr Symbol<const char*(const Dvar*)> dvar_displayable_value{0x1405353C0};
    inline constexpr Symbol<const char*(const Dvar*, DvarValue)> dvar_value_to_string{0x140538E80};
    inline constexpr Symbol<void(const Dvar*, DvarSetSource)> dvar_reset{0x140537460};
    inline constexpr Symbol<void(const char*, const char*)> dvar_set_command{0x1405378E0};
    inline constexpr Symbol<const Dvar*(const char*, const char*, DvarSetSource)>
        dvar_set_from_string_by_name_from_source{0x140537D00};
    inline constexpr Symbol<void(const Dvar*, DvarValue, DvarSetSource)> dvar_set_variant{0x1405382B0};
    inline constexpr Symbol<
        const Dvar*(const char*, bool, DvarFlags, const char*)
    > dvar_register_bool{0x1405362A0};
    inline constexpr Symbol<
        const Dvar*(const char*, float, float, float, float, DvarFlags, const char*)
    > dvar_register_color{0x140536380};
    inline constexpr Symbol<
        const Dvar*(const char*, const char* const*, std::int32_t, DvarFlags, const char*)
    > dvar_register_enum{0x140536580};
    inline constexpr Symbol<
        const Dvar*(const char*, float, float, float, DvarFlags, const char*)
    > dvar_register_float{0x140536680};
    inline constexpr Symbol<
        const Dvar*(const char*, std::int32_t, std::int32_t, std::int32_t, DvarFlags, const char*)
    > dvar_register_int{0x1405367B0};
    inline constexpr Symbol<
        const Dvar*(const char*, DvarType, DvarFlags, DvarValue, DvarLimits)
    > dvar_register_new{0x1405368A0};
    inline constexpr Symbol<
        const Dvar*(const char*, const char*, DvarFlags, const char*)
    > dvar_register_string{0x140536BB0};
    inline constexpr Symbol<
        const Dvar*(const char*, float, float, float, float, DvarFlags, const char*)
    > dvar_register_vec2{0x140536C80};
    inline constexpr Symbol<
        const Dvar*(const char*, float, float, float, float, float, DvarFlags, const char*)
    > dvar_register_vec3{0x140536DA0};
    inline constexpr Symbol<
        const Dvar*(const char*, float, float, float, float, DvarFlags, const char*)
    > dvar_register_vec3_color{0x140536ED0};
    inline constexpr Symbol<
        const Dvar*(const char*, float, float, float, float, float, float, DvarFlags, const char*)
    > dvar_register_vec4{0x140536FF0};
    inline constexpr Symbol<
        void(Dvar*, const char*, DvarType, DvarFlags, DvarValue, DvarLimits)
    > dvar_reregister{0x140537130};

    inline constexpr Symbol<
        bool(BulletFireParams*, Weapon, bool, Gentity*, BulletTraceResults*, std::int32_t)
    > bullet_trace{0x1403BE260};
    inline constexpr Span fire_weapon_melee_miss{
        .begin = Address{0x14041F869},
        .end = Address{0x14041F885},
    };
    inline constexpr Call fire_weapon_melee_range{0x14041F535, bg_get_melee_range};
    inline constexpr Call fire_weapon_melee_width{0x14041F547, bg_get_melee_width};
    inline constexpr Call fire_weapon_melee_height{0x14041F558, bg_get_melee_height};
    inline constexpr Symbol<void(Gentity*, std::uint32_t, std::uint32_t)> g_add_event{0x14041C280};
    inline constexpr Symbol<std::int32_t(const Gentity*, ScrString, float*)> g_dobj_get_world_tag_pos{0x14041CBD0};
    inline constexpr Symbol<std::int32_t(Gentity*, Gentity*, ScrString)> g_ent_link_to{0x140422410};
    inline constexpr Symbol<void(Gentity*)> g_ent_unlink{0x140422530};
    inline constexpr Symbol<
        Gentity*(Gentity*, const float*, const float*, Weapon, std::int32_t, std::int32_t)
    > g_fire_grenade{0x1403E9BF0};
    inline constexpr Symbol<void(Gentity*)> g_free_entity{0x14041DA30};
    inline constexpr Symbol<ClientState*(std::int32_t)> g_get_client_state{0x1403E5010};
    inline constexpr Symbol<PlayerState*(Gentity*)> g_get_entity_player_state{0x14041E1B0};
    inline constexpr Symbol<std::int32_t(LocalClientNum, std::int32_t, ScrString, float*)>
        g_get_entity_world_tag_position{0x14041E240};
    inline constexpr Symbol<Weapon(const char*)> g_get_weapon_for_name{0x140420170};
    inline constexpr Symbol<void(const PlayerState*, float*)> g_get_player_view_origin{0x1403CEB70};
    inline constexpr Symbol<GGlassData*> g_glass_data{0x1443B1ED8};
    inline constexpr Symbol<GlassPieceState(std::uint32_t)> g_glass_get_piece_state{0x1403DD2D0};
    inline constexpr Symbol<void(Gentity*)> g_init_gentity{0x14041E390};
    inline constexpr Symbol<
        void(Trace*, const float*, const float*, std::int32_t, std::int32_t, std::uint8_t*)
    > g_locational_trace{0x1403E5AA0};
    inline constexpr Symbol<void(std::int32_t)> g_run_frame{0x1403E67A0};
    inline constexpr Symbol<void(std::int32_t, Weapon)> g_select_weapon{0x140420AF0};
    inline constexpr Symbol<void(Gentity*, const float*)> g_set_angle{0x14041E4F0};
    inline constexpr Symbol<void(Gentity*)> g_set_client_contents{0x1403CA780};
    inline constexpr Symbol<void(Gentity*, const char*)> g_set_model{0x14041E580};
    inline constexpr Symbol<void(Gentity*, const float*)> g_set_origin{0x14041E5C0};
    inline constexpr Symbol<Gentity*()> g_spawn{0x14041E600};
    inline constexpr Symbol<void(Gentity*, std::int32_t)> g_stop_following{0x1403D98D0};
    inline constexpr Symbol<void(Gentity*, Gclient*, std::uint32_t, std::uint8_t, std::int32_t)> handle_client_event{
        0x1403CB940
    };
    inline constexpr Symbol<Gentity> g_entities{0x1443DFFA0};
    inline constexpr Symbol<LevelLocals> level{0x1445AD6E0};
    inline constexpr Symbol<Bgs> level_bgs{0x1445582E0};

    inline constexpr Symbol<void(GameHudelem*, const GameHudelemField*, const char* const*, std::int32_t)>
        hud_elem_set_enum_string{0x1403E00E0};

    inline constexpr Symbol<
        std::int32_t(LuaState*, const HksCompilerSettings*, LuaReader, void*, const char*)
    > hks_load{0x1401D9700};
    inline constexpr Symbol<
        std::int32_t(LuaState*, const HksCompilerSettings*, const char*, std::size_t, const char*)
    > hksi_hksl_loadbuffer{0x1401DB930};
    inline constexpr Symbol<std::int32_t(LuaState*, std::int32_t, std::int32_t, std::int32_t)>
        hksi_lua_pcall{0x1401DEEB0};
    inline constexpr Symbol<void(LuaState*, const char*, std::size_t)> hksi_lua_pushlstring{0x1401DF0A0};
    inline constexpr Symbol<void(LuaState*, std::int32_t, std::int32_t)> hksi_lua_rawset_array{0x1401DFB60};
    inline constexpr Symbol<void(LuaState*, std::int32_t, const char*)> hksi_lua_setfield{0x1401DFFB0};
    inline constexpr Symbol<bool(LuaState*, std::int32_t)> hksi_lua_toboolean{0x1401E0500};
    inline constexpr Symbol<const char*(LuaState*, std::int32_t, std::size_t*)> hksi_lua_tolstring{0x1401E06D0};
    inline constexpr Symbol<LuaType(LuaState*, std::int32_t)> hksi_lua_type{0x1401E0AC0};
    inline constexpr Symbol<const char*(LuaState*, std::int32_t, std::size_t*)> hksi_lual_checklstring{0x1401DD1D0};
    inline constexpr Symbol<void(LuaState*, const char*, ...)> hksi_lual_error{0x1401DD2D0};
    inline constexpr Symbol<void(LuaState*, std::int32_t, std::int32_t)> lua_createtable{0x1401E5B00};
    inline constexpr Symbol<void(LuaState*, std::int32_t)> lua_remove{0x140209460};
    inline constexpr Symbol<std::int32_t(LuaState*, std::int32_t)> lual_checkinteger{0x1401E4EF0};
    inline constexpr Symbol<float(LuaState*, std::int32_t)> lual_checknumber{0x1401E4F80};
    inline constexpr Symbol<std::int32_t(LuaState*, std::int32_t, const char*, const char* const*)>
        lual_checkoption{0x1401E5010};
    inline constexpr Symbol<std::int32_t(LuaState*, const char*)> lual_loadfile_fast_file{0x140209330};
    inline constexpr Symbol<void(LuaState*, const char*, const LuaReg*)> lual_register{0x1401E5850};

    inline constexpr Symbol<void(bool)> lui_cod_init{0x14021AF60};
    inline constexpr Symbol<void(LuaState*)> lui_cod_register_modules{0x140241F70};
    inline constexpr Symbol<void(const char*)> lui_enter_critical_section{0x14020EB10};
    inline constexpr Symbol<void()> lui_leave_critical_section{0x140211660};
    inline constexpr Symbol<LuaState*> lui_lua_vm{0x141791550};
    inline constexpr Symbol<std::int32_t(LuaState*, LocalClientNum, std::int32_t)> lui_push_player_name{0x1402239D0};

    inline constexpr Symbol<BOOL()> db_wake_stream{0x14036F310};
    inline constexpr Symbol<const Dvar*> r_renderer_in_use{0x147F7DC78};
    inline constexpr Symbol<const Dvar*> r_load_for_renderer{0x147F7DF40};
    inline constexpr Symbol<void(const GfxDomainShaderLoadDef*, MaterialDomainShader*)> r_create_domain_shader{
        0x14063CCF0
    };
    inline constexpr Symbol<void(const GfxHullShaderLoadDef*, MaterialHullShader*)> r_create_hull_shader{0x14063CD50};
    inline constexpr Symbol<void(const GfxPixelShaderLoadDef*, MaterialPixelShader*)> r_create_pixel_shader{
        0x14063CDB0
    };
    inline constexpr Symbol<void(const GfxVertexShaderLoadDef*, MaterialVertexShader*)> r_create_vertex_shader{
        0x14063CE40
    };
    inline constexpr Symbol<void()> r_acquire_device_lock{0x14067F360};
    inline constexpr Symbol<void()> r_release_device_lock{0x14063FB30};
    inline constexpr Symbol<std::int32_t> r_remote_screen_update_nesting{0x14801C194};
    inline constexpr Symbol<void(std::int32_t, std::int32_t)> r_shutdown{0x140634280};
    inline constexpr Mid<std::int32_t> r_shutdown_apex{
        .address = 0x14063429F,
        .operands = {&Registers::rdi},
    };
    inline constexpr Symbol<std::array<ApexCoreInstanceSlot, 32>> apex_core_instances{0x140D8B270};
    inline constexpr Symbol<std::int32_t> apex_core_active_count{0x140D8B870};
    inline constexpr Symbol<std::uint32_t> apex_core_active_mask{0x140D8B878};
    inline constexpr Symbol<void*()> apex_clear_material_cache{0x140191A30};
    inline constexpr Symbol<std::int64_t()> apex_core_shutdown{0x1401A4A10};
    inline constexpr Symbol<std::int32_t()> apex_core_init{0x1401A4C90};
    inline constexpr Symbol<std::int64_t()> apex_shutdown{0x1401A4FB0};
    inline constexpr Symbol<void()> rb_swap_buffers{0x140677C60};
    inline constexpr Call rb_remote_screen_update_screen{0x140676CE5, scr_update_screen};
    inline constexpr Call rb_remote_screen_update_wake_stream{0x140676CEF, db_wake_stream};
    inline constexpr Span rb_process_shader_uploads_query_wait{
        .begin = Address{0x140695E2D},
        .end = Address{0x140695F50},
    };
    inline constexpr Span image_copy_upload_gpu_fence{
        .begin = Address{0x14062EF45},
        .end = Address{0x14062EFE7},
    };

    inline constexpr Symbol<void()> gscr_post_load_scripts{0x1404096B0};
    inline constexpr Symbol<void()> scr_load_game_type{0x140413420};
    inline constexpr Symbol<void()> scr_startup_game_type{0x140413DD0};

    inline constexpr Symbol<const char*(ScrString)> sl_convert_to_string{0x140475140};
    inline constexpr Symbol<ScrString(const char*, std::uint32_t)> sl_get_string{0x1404755F0};
    inline constexpr Symbol<void(ScrString, std::uint32_t)> sl_remove_ref_to_string_of_size{0x140475880};

    inline constexpr Symbol<void(std::uint8_t)> scr_free_scripts{0x140472270};
    inline constexpr Symbol<std::int32_t(const char*, std::uint32_t)> scr_get_function_handle{0x140472380};
    inline constexpr Symbol<std::uint32_t(const char*)> scr_load_script{0x140472500};
    inline constexpr Symbol<std::uint16_t(Gentity*, std::int32_t, std::uint32_t)> scr_exec_ent_thread{0x140418F40};
    inline constexpr Symbol<std::uint16_t(std::int32_t, std::uint32_t)> scr_exec_thread{0x14047C080};
    inline constexpr Symbol<void(std::uint16_t)> scr_free_thread{0x14047C120};
    inline constexpr Symbol<const char* const> scr_program_buffer{0x144E8BFF0};
    inline constexpr Symbol<void()> scr_run_current_threads{0x14047D3B0};

    inline constexpr Symbol<Gentity*(ScrEntref)> get_entity{0x140409D60};
    inline constexpr Symbol<void()> scr_add_array{0x14047B720};
    inline constexpr Symbol<void(ScrString)> scr_add_array_string_indexed{0x14047B770};
    inline constexpr Symbol<void(const Gentity*)> scr_add_entity{0x140418EF0};
    inline constexpr Symbol<void(std::int32_t, std::uint32_t)> scr_add_entity_num{0x14047B8B0};
    inline constexpr Symbol<void(float)> scr_add_float{0x14047B950};
    inline constexpr Symbol<void(std::int32_t)> scr_add_int{0x14047BA40};
    inline constexpr Symbol<void(const char*)> scr_add_string{0x14047BB20};
    inline constexpr Symbol<void()> scr_add_undefined{0x14047BC10};
    inline constexpr Symbol<void(const float*)> scr_add_vector{0x14047BCE0};
    inline constexpr Mid<const Gentity*, const char*> scr_construct_message_string_entity_name{
        .address = 0x1404130CB,
        .operands = {&Registers::rbx, &Registers::rdx},
    };
    inline constexpr Symbol<ScrVariableType(std::uint32_t)> get_object_type{0x140477520};
    inline constexpr Symbol<void(std::uint64_t)> large_local_reset_to_mark{0x14052DFA0};
    inline constexpr std::array scr_link_failures{
        Mid<const char*>{
            .address = 0x140471AA3,
            .operands = {&Registers::rcx},
        },
        Mid<const char*>{
            .address = 0x140471AF3,
            .operands = {&Registers::rcx},
        },
        Mid<const char*>{
            .address = 0x140471C38,
            .operands = {&Registers::rdi},
        },
    };
    inline constexpr Symbol<const FunctionStack> scr_function_stack{0x144EBC788};
    inline constexpr Symbol<const ScrVmPub> scr_vm_pub{0x144EB0010};
    inline constexpr Call vm_execute_error_reset{0x140480B61, large_local_reset_to_mark};
    inline constexpr Symbol<void()> scr_error_internal{0x14047C000};
    inline constexpr Symbol<ScrEntref(std::uint32_t)> scr_get_entity_ref{0x14047C640};
    inline constexpr Symbol<float(std::uint32_t)> scr_get_float{0x14047C710};
    inline constexpr Symbol<std::int32_t(std::uint32_t)> scr_get_int{0x14047C850};
    inline constexpr Symbol<std::uint32_t()> scr_get_num_param{0x14047C900};
    inline constexpr Symbol<const char*(std::uint32_t)> scr_get_string{0x14047CBB0};
    inline constexpr Symbol<ScrVariableType(std::uint32_t)> scr_get_type{0x14047CC60};
    inline constexpr Symbol<const VariableValue*(std::uint32_t)> scr_get_variable{0x14047CD50};
    inline constexpr Symbol<void(std::uint32_t, float*)> scr_get_vector{0x14047CDC0};
    inline constexpr Symbol<void()> scr_make_array{0x14047D1A0};
    inline constexpr Symbol<void(Gentity*, ScrString, std::uint32_t)> scr_notify{0x140419B30};
    inline constexpr Symbol<void(ScrString, std::uint32_t)> scr_notify_level{0x14047D350};
    inline constexpr std::array scr_function_table_references{
        Symbol<std::int32_t>{0x140471D46},
        Symbol<std::int32_t>{0x14047F7DE},
    };
    inline constexpr std::array scr_method_table_references{
        Symbol<std::int32_t>{0x140471D56},
        Symbol<std::int32_t>{0x14047F9F1},
    };

    inline constexpr Symbol<std::int32_t(std::int32_t)> sv_bot_is_bot{0x1404A3C30};
    inline constexpr Symbol<void(Client*, Usercmd*)> sv_bot_think{0x1404A6170};
    inline constexpr Symbol<void(Client*, Usercmd*)> sv_client_think{0x1404B4480};
    inline constexpr Symbol<void(Client*, Msg*, std::uint8_t*)> sv_end_client_snapshot{0x1404C8E60};
    inline constexpr Symbol<void(LocalClientNum)> sv_fast_restart{0x1404B2820};
    inline constexpr Symbol<std::uint8_t*(std::int32_t)> sv_get_client_loadout_data_buffer{0x1404B5F80};
    inline constexpr Symbol<std::uint8_t*(std::int32_t)> sv_get_client_persistent_data_buffer{0x1404B5FA0};
    inline constexpr Symbol<void(std::int32_t, Usercmd*)> sv_get_usercmd{0x1404B8BC0};
    inline constexpr Symbol<void(std::int32_t, char*, std::int32_t)> sv_get_userinfo{0x1404B9A30};
    inline constexpr Symbol<void(std::int32_t, const char*)> sv_kick_client_num{0x1404B2B10};
    inline constexpr Symbol<bool()> sv_loaded{0x1404BA580};
    inline constexpr Symbol<void()> sv_scr_update_agents{0x1404871E0};
    inline constexpr Symbol<std::int32_t(const char*)> sv_map_exists{0x1404B2B60};
    inline constexpr Symbol<void(Gentity*, std::int32_t, PlayerState*, std::int32_t)> sv_locate_game_data{0x1404B8DC0};
    inline constexpr Symbol<std::int32_t> sv_load_scripts{0x144F1DB48};
    inline constexpr Symbol<Server> sv{0x147604C28};
    inline constexpr Symbol<ServerStatic> svs{0x1463D8280};

    inline constexpr Symbol<const std::int32_t> ui_game_type_count{0x1476A3908};
    inline constexpr Symbol<const GameTypeInfo> ui_game_types{0x1476A390C};
    inline constexpr Symbol<void(LocalClientNum)> ui_map{0x140502070};
    inline constexpr Symbol<const std::int32_t> ui_map_count{0x1476A6998};
    inline constexpr Symbol<const MapInfo> ui_map_list{0x1476A699C};
    inline constexpr Symbol<void()> ui_update_arenas{0x1404FB090};

    inline constexpr Symbol<LRESULT(HWND, UINT, WPARAM, LPARAM)> main_wnd_proc{0x14054D7A0};

    inline constexpr Symbol<const char*(std::int32_t)> gamer_profile_get_clan_name{0x140316D00};
    inline constexpr Symbol<const char*(std::int32_t)> gamer_profile_get_elite_clan_tag_text{0x140316F50};
    inline constexpr Symbol<ClanTagStyle(std::int32_t)> gamer_profile_get_using_elite_clan_tag{0x1403171E0};
    inline constexpr Symbol<void(std::int32_t, const char*)> gamer_profile_set_clan_name{0x1403185C0};
    inline constexpr Symbol<void(std::int32_t, bool)> gamer_profile_set_using_elite_clan_tag{0x140318840};
    inline constexpr Symbol<void(std::int32_t)> gamer_profile_update_profile_and_save_if_needed{0x1403188D0};
    inline constexpr Symbol<void()> gamer_profile_update_system_dvars{0x140319390};
    inline constexpr Span gamer_profile_safe_area_copy{
        .begin = Address{0x1403193F8},
        .end = Address{0x14031943E},
    };

    inline constexpr Symbol<const char*(std::int32_t)> live_get_local_client_name{0x1405464A0};
    inline constexpr Symbol<std::int32_t(std::int32_t)> live_get_prestige_mp{0x140453B70};
    inline constexpr Symbol<std::int32_t(std::int32_t)> live_get_rank_mp{0x140453C20};
    inline constexpr Symbol<const IwSteamClient*> live_steam_client{0x147C8CFF0};
    inline constexpr Symbol<
        std::int32_t(const ScrString*, std::int32_t, const StructuredDataBuffer*, StatsGroup, const char*, std::uint32_t)
    > live_storage_data_get_internal_int_internal{0x140444C40};
    inline constexpr Symbol<
        const char*(const ScrString*, std::int32_t, const StructuredDataBuffer*, StatsGroup, const char*, std::uint32_t)
    > live_storage_data_get_internal_string_internal{0x140444DF0};
    inline constexpr Symbol<
        bool(
            const ScrString*,
            std::int32_t,
            const char*,
            StructuredDataBuffer*,
            std::uint8_t*,
            StatsGroup,
            const char*,
            std::uint32_t
        )
    > live_storage_data_set_internal_string_for_def{0x140444FC0};
    inline constexpr Symbol<std::uint8_t*(std::int32_t)> live_storage_get_persistent_loadout_data_buffer{0x140446350};
    inline constexpr Symbol<std::uint8_t*(std::int32_t)> live_storage_get_persistent_data_buffer{0x140446480};
    inline constexpr Symbol<std::int16_t(StatsGroup, StructuredDataBuffer*)> live_storage_get_squad_member_index{
        0x1404466B0
    };
    inline constexpr Symbol<StatsGroup()> live_storage_get_stats_group_for_game_mode{0x1404468D0};
    inline constexpr Symbol<void(StructuredDataDef*, StructuredDataLookup*, StatsGroup)>
        live_storage_initialize_structured_data_lookup_for_stats_group{0x140447590};
    inline constexpr Symbol<bool(std::int32_t, const ScrString*, std::int32_t, std::int32_t, StatsGroup)>
        live_storage_player_data_set_int_by_name_array{0x14044A840};
    inline constexpr Symbol<bool(std::uint8_t*, const char*, std::int32_t, std::uint8_t*, StatsGroup)>
        live_storage_player_data_set_reserved_int{0x14044AA30};
    inline constexpr Symbol<void(std::int32_t)> live_storage_stats_write_needed{0x14044F470};

    inline constexpr Symbol<StructuredDataDef*(const char*, std::uint32_t)> structured_data_def_get_asset{0x14052F6A0};
    inline constexpr Symbol<bool(StructuredDataLookup*, const ScrString*, std::int32_t, std::int32_t*)>
        structured_data_navigate_by_strings{0x1405305D0};

    inline constexpr Symbol<void(const char*, const StringTable**)> string_table_get_asset{0x14052F400};
    inline constexpr Symbol<const char*(const StringTable*, std::int32_t, std::int32_t)>
        string_table_get_column_value_for_row{0x14052F430};
    inline constexpr Symbol<const char*(const char*)> seh_string_ed_get_string{0x1404EA540};

    inline constexpr Symbol<std::int32_t(const PartyData*)> party_are_we_host{0x1403204D0};
    inline constexpr Symbol<PartyData> g_lobby_data{0x141F63190};

    inline constexpr Symbol<void*(std::size_t, std::size_t, PMemType, PMemSource)> pmem_alloc_from_source{0x14053C460};
    inline constexpr Symbol<std::size_t> script_memory_high_position{0x1479A6580};
}
