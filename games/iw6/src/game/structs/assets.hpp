#pragma once

#include <cstddef>
#include <cstdint>

#include "gui/d3d11/api.hpp"

namespace crystal::game {
    struct Extent {
        std::size_t count;
    };

    enum class ScrString : std::uint32_t {};

    enum class XAssetType : std::int32_t {
        physpreset = 0x0,
        physcollmap = 0x1,
        xanimparts = 0x2,
        xmodel_surfs = 0x3,
        xmodel = 0x4,
        material = 0x5,
        computeshader = 0x6,
        vertexshader = 0x7,
        hullshader = 0x8,
        domainshader = 0x9,
        pixelshader = 0xA,
        vertexdecl = 0xB,
        technique_set = 0xC,
        image = 0xD,
        sound = 0xE,
        sound_curve = 0xF,
        lpf_curve = 0x10,
        reverb_curve = 0x11,
        loaded_sound = 0x12,
        clipmap = 0x13,
        comworld = 0x14,
        glassworld = 0x15,
        pathdata = 0x16,
        vehicle_track = 0x17,
        map_ents = 0x18,
        fxworld = 0x19,
        gfxworld = 0x1A,
        light_def = 0x1B,
        ui_map = 0x1C,
        font = 0x1D,
        menulist = 0x1E,
        menu = 0x1F,
        animclass = 0x20,
        localize_entry = 0x21,
        attachment = 0x22,
        weapon = 0x23,
        snddriver_globals = 0x24,
        fx = 0x25,
        impact_fx = 0x26,
        surface_fx = 0x27,
        aitype = 0x28,
        mptype = 0x29,
        character = 0x2A,
        xmodelalias = 0x2B,
        rawfile = 0x2C,
        scriptfile = 0x2D,
        stringtable = 0x2E,
        leaderboard = 0x2F,
        structured_data_def = 0x30,
        tracer = 0x31,
        vehicle = 0x32,
        addon_map_ents = 0x33,
        net_const_strings = 0x34,
        reverb_preset = 0x35,
        lua_file = 0x36,
        scriptable = 0x37,
        colorization = 0x38,
        colorizationset = 0x39,
        tonemapping = 0x3A,
        equipment_snd_table = 0x3B,
        vectorfield = 0x3C,
        doppler_preset = 0x3D,
        particle_sim_animation = 0x3E,
        count = 0x3F,
        string = 0x3F,
        assetlist = 0x40,
    };

    enum class PhysPresetScaling : std::int32_t {
        linear,
        quadratic,
        count,
    };

    struct PhysPreset {
        const char* name;
        std::int32_t type;
        float mass;
        float bounce;
        float friction;
        float bullet_force_scale;
        float explosive_force_scale;
        const char* snd_alias_prefix;
        float pieces_spread_fraction;
        float pieces_upward_velocity;
        float min_momentum;
        float max_momentum;
        float min_volume;
        float max_volume;
        float min_pitch;
        float max_pitch;
        PhysPresetScaling volume_type;
        PhysPresetScaling pitch_type;
        bool temp_default_to_cylinder;
        bool per_surface_snd_alias;
    };

    struct Bounds {
        float mid_point[3];
        float half_size[3];
    };

    struct GfxDrawSurfFields {
        std::uint64_t object_id : 16;
        std::uint64_t reflection_probe_index : 8;
        std::uint64_t has_gfx_ent_index : 1;
        std::uint64_t custom_index : 5;
        std::uint64_t material_sorted_index : 13;
        std::uint64_t tessellation : 3;
        std::uint64_t prepass : 2;
        std::uint64_t use_hero_lighting : 1;
        std::uint64_t scene_light_env_index : 16;
        std::uint64_t view_model_render : 1;
        std::uint64_t surf_type : 4;
        std::uint64_t primary_sort_key : 6;
        std::uint64_t unused : 30;
    };

    struct Packed128 {
        std::uint64_t p0;
        std::uint64_t p1;
    };

    union GfxDrawSurf {
        GfxDrawSurfFields fields;
        Packed128 packed;
    };

    enum class MaterialTechniqueType : std::int32_t {
        depth_prepass,
        build_shadowmap_depth,
        unlit,
        emissive,
        emissive_dfog,
        emissive_shadow,
        emissive_shadow_dfog,
        lit,
        lit_dir,
        lit_dir_shadow,
        lit_spot,
        lit_spot_shadow,
        lit_spot_shadow_cucoloris,
        lit_omni,
        lit_omni_shadow,
        lit_dir_spot,
        lit_dir_spot_shadow,
        lit_dir_spot_shadow_cucoloris,
        lit_dir_omni,
        lit_dir_omni_shadow,
        lit_dir_shadow_spot,
        lit_dir_shadow_spot_shadow,
        lit_dir_shadow_spot_shadow_cucoloris,
        lit_dir_shadow_omni,
        lit_dir_shadow_omni_shadow,
        lit_spot_spot,
        lit_spot_spot_shadow,
        lit_spot_spot_shadow_cucoloris,
        lit_spot_omni,
        lit_spot_omni_shadow,
        lit_spot_shadow_spot,
        lit_spot_shadow_spot_shadow,
        lit_spot_shadow_spot_shadow_cucoloris,
        lit_spot_shadow_omni,
        lit_spot_shadow_omni_shadow,
        lit_spot_shadow_cucoloris_spot,
        lit_spot_shadow_cucoloris_spot_shadow,
        lit_spot_shadow_cucoloris_spot_shadow_cucoloris,
        lit_spot_shadow_cucoloris_omni,
        lit_spot_shadow_cucoloris_omni_shadow,
        lit_omni_omni,
        lit_omni_omni_shadow,
        lit_omni_shadow_omni,
        lit_omni_shadow_omni_shadow,
        lit_dynamic_branching_cucoloris,
        lit_sun_dynamic_branching_cucoloris,
        lit_dynamic_branching,
        lit_sun_dynamic_branching,
        lit_dfog,
        lit_dir_dfog,
        lit_dir_shadow_dfog,
        lit_spot_dfog,
        lit_spot_shadow_dfog,
        lit_spot_shadow_cucoloris_dfog,
        lit_omni_dfog,
        lit_omni_shadow_dfog,
        lit_dir_spot_dfog,
        lit_dir_spot_shadow_dfog,
        lit_dir_spot_shadow_cucoloris_dfog,
        lit_dir_omni_dfog,
        lit_dir_omni_shadow_dfog,
        lit_dir_shadow_spot_dfog,
        lit_dir_shadow_spot_shadow_dfog,
        lit_dir_shadow_spot_shadow_cucoloris_dfog,
        lit_dir_shadow_omni_dfog,
        lit_dir_shadow_omni_shadow_dfog,
        lit_spot_spot_dfog,
        lit_spot_spot_shadow_dfog,
        lit_spot_spot_shadow_cucoloris_dfog,
        lit_spot_omni_dfog,
        lit_spot_omni_shadow_dfog,
        lit_spot_shadow_spot_dfog,
        lit_spot_shadow_spot_shadow_dfog,
        lit_spot_shadow_spot_shadow_cucoloris_dfog,
        lit_spot_shadow_omni_dfog,
        lit_spot_shadow_omni_shadow_dfog,
        lit_spot_shadow_cucoloris_spot_dfog,
        lit_spot_shadow_cucoloris_spot_shadow_dfog,
        lit_spot_shadow_cucoloris_spot_shadow_cucoloris_dfog,
        lit_spot_shadow_cucoloris_omni_dfog,
        lit_spot_shadow_cucoloris_omni_shadow_dfog,
        lit_omni_omni_dfog,
        lit_omni_omni_shadow_dfog,
        lit_omni_shadow_omni_dfog,
        lit_omni_shadow_omni_shadow_dfog,
        lit_dynamic_branching_cucoloris_dfog,
        lit_sun_dynamic_branching_cucoloris_dfog,
        lit_dynamic_branching_dfog,
        lit_sun_dynamic_branching_dfog,
        light_spot,
        light_omni,
        light_spot_shadow,
        light_spot_shadow_cucoloris,
        fakelight_normal,
        fakelight_view,
        sunlight_preview,
        case_texture,
        wireframe_solid,
        wireframe_shaded,
        thermal,
        velocity_rigid,
        velocity_skinned,
        debug_bumpmap,
        instanced_depth_prepass,
        instanced_build_shadowmap_depth,
        instanced_unlit,
        instanced_emissive,
        instanced_emissive_dfog,
        instanced_emissive_shadow,
        instanced_emissive_shadow_dfog,
        instanced_lit,
        instanced_lit_dir,
        instanced_lit_dir_shadow,
        instanced_lit_spot,
        instanced_lit_spot_shadow,
        instanced_lit_spot_shadow_cucoloris,
        instanced_lit_omni,
        instanced_lit_omni_shadow,
        instanced_lit_dir_spot,
        instanced_lit_dir_spot_shadow,
        instanced_lit_dir_spot_shadow_cucoloris,
        instanced_lit_dir_omni,
        instanced_lit_dir_omni_shadow,
        instanced_lit_dir_shadow_spot,
        instanced_lit_dir_shadow_spot_shadow,
        instanced_lit_dir_shadow_spot_shadow_cucoloris,
        instanced_lit_dir_shadow_omni,
        instanced_lit_dir_shadow_omni_shadow,
        instanced_lit_spot_spot,
        instanced_lit_spot_spot_shadow,
        instanced_lit_spot_spot_shadow_cucoloris,
        instanced_lit_spot_omni,
        instanced_lit_spot_omni_shadow,
        instanced_lit_spot_shadow_spot,
        instanced_lit_spot_shadow_spot_shadow,
        instanced_lit_spot_shadow_spot_shadow_cucoloris,
        instanced_lit_spot_shadow_omni,
        instanced_lit_spot_shadow_omni_shadow,
        instanced_lit_spot_shadow_cucoloris_spot,
        instanced_lit_spot_shadow_cucoloris_spot_shadow,
        instanced_lit_spot_shadow_cucoloris_spot_shadow_cucoloris,
        instanced_lit_spot_shadow_cucoloris_omni,
        instanced_lit_spot_shadow_cucoloris_omni_shadow,
        instanced_lit_omni_omni,
        instanced_lit_omni_omni_shadow,
        instanced_lit_omni_shadow_omni,
        instanced_lit_omni_shadow_omni_shadow,
        instanced_lit_dynamic_branching_cucoloris,
        instanced_lit_sun_dynamic_branching_cucoloris,
        instanced_lit_dynamic_branching,
        instanced_lit_sun_dynamic_branching,
        instanced_lit_dfog,
        instanced_lit_dir_dfog,
        instanced_lit_dir_shadow_dfog,
        instanced_lit_spot_dfog,
        instanced_lit_spot_shadow_dfog,
        instanced_lit_spot_shadow_cucoloris_dfog,
        instanced_lit_omni_dfog,
        instanced_lit_omni_shadow_dfog,
        instanced_lit_dir_spot_dfog,
        instanced_lit_dir_spot_shadow_dfog,
        instanced_lit_dir_spot_shadow_cucoloris_dfog,
        instanced_lit_dir_omni_dfog,
        instanced_lit_dir_omni_shadow_dfog,
        instanced_lit_dir_shadow_spot_dfog,
        instanced_lit_dir_shadow_spot_shadow_dfog,
        instanced_lit_dir_shadow_spot_shadow_cucoloris_dfog,
        instanced_lit_dir_shadow_omni_dfog,
        instanced_lit_dir_shadow_omni_shadow_dfog,
        instanced_lit_spot_spot_dfog,
        instanced_lit_spot_spot_shadow_dfog,
        instanced_lit_spot_spot_shadow_cucoloris_dfog,
        instanced_lit_spot_omni_dfog,
        instanced_lit_spot_omni_shadow_dfog,
        instanced_lit_spot_shadow_spot_dfog,
        instanced_lit_spot_shadow_spot_shadow_dfog,
        instanced_lit_spot_shadow_spot_shadow_cucoloris_dfog,
        instanced_lit_spot_shadow_omni_dfog,
        instanced_lit_spot_shadow_omni_shadow_dfog,
        instanced_lit_spot_shadow_cucoloris_spot_dfog,
        instanced_lit_spot_shadow_cucoloris_spot_shadow_dfog,
        instanced_lit_spot_shadow_cucoloris_spot_shadow_cucoloris_dfog,
        instanced_lit_spot_shadow_cucoloris_omni_dfog,
        instanced_lit_spot_shadow_cucoloris_omni_shadow_dfog,
        instanced_lit_omni_omni_dfog,
        instanced_lit_omni_omni_shadow_dfog,
        instanced_lit_omni_shadow_omni_dfog,
        instanced_lit_omni_shadow_omni_shadow_dfog,
        instanced_lit_dynamic_branching_cucoloris_dfog,
        instanced_lit_sun_dynamic_branching_cucoloris_dfog,
        instanced_lit_dynamic_branching_dfog,
        instanced_lit_sun_dynamic_branching_dfog,
        instanced_light_spot,
        instanced_light_omni,
        instanced_light_spot_shadow,
        instanced_light_spot_shadow_cucoloris,
        instanced_fakelight_normal,
        instanced_fakelight_view,
        instanced_sunlight_preview,
        instanced_case_texture,
        instanced_wireframe_solid,
        instanced_wireframe_shaded,
        instanced_thermal,
        instanced_velocity_rigid,
        instanced_velocity_skinned,
        instanced_debug_bumpmap,
        subdiv_patch_depth_prepass,
        subdiv_patch_build_shadowmap_depth,
        subdiv_patch_unlit,
        subdiv_patch_emissive,
        subdiv_patch_emissive_dfog,
        subdiv_patch_emissive_shadow,
        subdiv_patch_emissive_shadow_dfog,
        subdiv_patch_lit,
        subdiv_patch_lit_dir,
        subdiv_patch_lit_dir_shadow,
        subdiv_patch_lit_spot,
        subdiv_patch_lit_spot_shadow,
        subdiv_patch_lit_spot_shadow_cucoloris,
        subdiv_patch_lit_omni,
        subdiv_patch_lit_omni_shadow,
        subdiv_patch_lit_dir_spot,
        subdiv_patch_lit_dir_spot_shadow,
        subdiv_patch_lit_dir_spot_shadow_cucoloris,
        subdiv_patch_lit_dir_omni,
        subdiv_patch_lit_dir_omni_shadow,
        subdiv_patch_lit_dir_shadow_spot,
        subdiv_patch_lit_dir_shadow_spot_shadow,
        subdiv_patch_lit_dir_shadow_spot_shadow_cucoloris,
        subdiv_patch_lit_dir_shadow_omni,
        subdiv_patch_lit_dir_shadow_omni_shadow,
        subdiv_patch_lit_spot_spot,
        subdiv_patch_lit_spot_spot_shadow,
        subdiv_patch_lit_spot_spot_shadow_cucoloris,
        subdiv_patch_lit_spot_omni,
        subdiv_patch_lit_spot_omni_shadow,
        subdiv_patch_lit_spot_shadow_spot,
        subdiv_patch_lit_spot_shadow_spot_shadow,
        subdiv_patch_lit_spot_shadow_spot_shadow_cucoloris,
        subdiv_patch_lit_spot_shadow_omni,
        subdiv_patch_lit_spot_shadow_omni_shadow,
        subdiv_patch_lit_spot_shadow_cucoloris_spot,
        subdiv_patch_lit_spot_shadow_cucoloris_spot_shadow,
        subdiv_patch_lit_spot_shadow_cucoloris_spot_shadow_cucoloris,
        subdiv_patch_lit_spot_shadow_cucoloris_omni,
        subdiv_patch_lit_spot_shadow_cucoloris_omni_shadow,
        subdiv_patch_lit_omni_omni,
        subdiv_patch_lit_omni_omni_shadow,
        subdiv_patch_lit_omni_shadow_omni,
        subdiv_patch_lit_omni_shadow_omni_shadow,
        subdiv_patch_lit_dynamic_branching_cucoloris,
        subdiv_patch_lit_sun_dynamic_branching_cucoloris,
        subdiv_patch_lit_dynamic_branching,
        subdiv_patch_lit_sun_dynamic_branching,
        subdiv_patch_lit_dfog,
        subdiv_patch_lit_dir_dfog,
        subdiv_patch_lit_dir_shadow_dfog,
        subdiv_patch_lit_spot_dfog,
        subdiv_patch_lit_spot_shadow_dfog,
        subdiv_patch_lit_spot_shadow_cucoloris_dfog,
        subdiv_patch_lit_omni_dfog,
        subdiv_patch_lit_omni_shadow_dfog,
        subdiv_patch_lit_dir_spot_dfog,
        subdiv_patch_lit_dir_spot_shadow_dfog,
        subdiv_patch_lit_dir_spot_shadow_cucoloris_dfog,
        subdiv_patch_lit_dir_omni_dfog,
        subdiv_patch_lit_dir_omni_shadow_dfog,
        subdiv_patch_lit_dir_shadow_spot_dfog,
        subdiv_patch_lit_dir_shadow_spot_shadow_dfog,
        subdiv_patch_lit_dir_shadow_spot_shadow_cucoloris_dfog,
        subdiv_patch_lit_dir_shadow_omni_dfog,
        subdiv_patch_lit_dir_shadow_omni_shadow_dfog,
        subdiv_patch_lit_spot_spot_dfog,
        subdiv_patch_lit_spot_spot_shadow_dfog,
        subdiv_patch_lit_spot_spot_shadow_cucoloris_dfog,
        subdiv_patch_lit_spot_omni_dfog,
        subdiv_patch_lit_spot_omni_shadow_dfog,
        subdiv_patch_lit_spot_shadow_spot_dfog,
        subdiv_patch_lit_spot_shadow_spot_shadow_dfog,
        subdiv_patch_lit_spot_shadow_spot_shadow_cucoloris_dfog,
        subdiv_patch_lit_spot_shadow_omni_dfog,
        subdiv_patch_lit_spot_shadow_omni_shadow_dfog,
        subdiv_patch_lit_spot_shadow_cucoloris_spot_dfog,
        subdiv_patch_lit_spot_shadow_cucoloris_spot_shadow_dfog,
        subdiv_patch_lit_spot_shadow_cucoloris_spot_shadow_cucoloris_dfog,
        subdiv_patch_lit_spot_shadow_cucoloris_omni_dfog,
        subdiv_patch_lit_spot_shadow_cucoloris_omni_shadow_dfog,
        subdiv_patch_lit_omni_omni_dfog,
        subdiv_patch_lit_omni_omni_shadow_dfog,
        subdiv_patch_lit_omni_shadow_omni_dfog,
        subdiv_patch_lit_omni_shadow_omni_shadow_dfog,
        subdiv_patch_lit_dynamic_branching_cucoloris_dfog,
        subdiv_patch_lit_sun_dynamic_branching_cucoloris_dfog,
        subdiv_patch_lit_dynamic_branching_dfog,
        subdiv_patch_lit_sun_dynamic_branching_dfog,
        subdiv_patch_light_spot,
        subdiv_patch_light_omni,
        subdiv_patch_light_spot_shadow,
        subdiv_patch_light_spot_shadow_cucoloris,
        subdiv_patch_fakelight_normal,
        subdiv_patch_fakelight_view,
        subdiv_patch_sunlight_preview,
        subdiv_patch_case_texture,
        subdiv_patch_wireframe_solid,
        subdiv_patch_wireframe_shaded,
        subdiv_patch_thermal,
        subdiv_patch_velocity_rigid,
        subdiv_patch_velocity_skinned,
        subdiv_patch_debug_bumpmap,
        no_displacement_depth_prepass,
        no_displacement_build_shadowmap_depth,
        no_displacement_unlit,
        no_displacement_emissive,
        no_displacement_emissive_dfog,
        no_displacement_emissive_shadow,
        no_displacement_emissive_shadow_dfog,
        no_displacement_lit,
        no_displacement_lit_dir,
        no_displacement_lit_dir_shadow,
        no_displacement_lit_spot,
        no_displacement_lit_spot_shadow,
        no_displacement_lit_spot_shadow_cucoloris,
        no_displacement_lit_omni,
        no_displacement_lit_omni_shadow,
        no_displacement_lit_dir_spot,
        no_displacement_lit_dir_spot_shadow,
        no_displacement_lit_dir_spot_shadow_cucoloris,
        no_displacement_lit_dir_omni,
        no_displacement_lit_dir_omni_shadow,
        no_displacement_lit_dir_shadow_spot,
        no_displacement_lit_dir_shadow_spot_shadow,
        no_displacement_lit_dir_shadow_spot_shadow_cucoloris,
        no_displacement_lit_dir_shadow_omni,
        no_displacement_lit_dir_shadow_omni_shadow,
        no_displacement_lit_spot_spot,
        no_displacement_lit_spot_spot_shadow,
        no_displacement_lit_spot_spot_shadow_cucoloris,
        no_displacement_lit_spot_omni,
        no_displacement_lit_spot_omni_shadow,
        no_displacement_lit_spot_shadow_spot,
        no_displacement_lit_spot_shadow_spot_shadow,
        no_displacement_lit_spot_shadow_spot_shadow_cucoloris,
        no_displacement_lit_spot_shadow_omni,
        no_displacement_lit_spot_shadow_omni_shadow,
        no_displacement_lit_spot_shadow_cucoloris_spot,
        no_displacement_lit_spot_shadow_cucoloris_spot_shadow,
        no_displacement_lit_spot_shadow_cucoloris_spot_shadow_cucoloris,
        no_displacement_lit_spot_shadow_cucoloris_omni,
        no_displacement_lit_spot_shadow_cucoloris_omni_shadow,
        no_displacement_lit_omni_omni,
        no_displacement_lit_omni_omni_shadow,
        no_displacement_lit_omni_shadow_omni,
        no_displacement_lit_omni_shadow_omni_shadow,
        no_displacement_lit_dynamic_branching_cucoloris,
        no_displacement_lit_sun_dynamic_branching_cucoloris,
        no_displacement_lit_dynamic_branching,
        no_displacement_lit_sun_dynamic_branching,
        no_displacement_lit_dfog,
        no_displacement_lit_dir_dfog,
        no_displacement_lit_dir_shadow_dfog,
        no_displacement_lit_spot_dfog,
        no_displacement_lit_spot_shadow_dfog,
        no_displacement_lit_spot_shadow_cucoloris_dfog,
        no_displacement_lit_omni_dfog,
        no_displacement_lit_omni_shadow_dfog,
        no_displacement_lit_dir_spot_dfog,
        no_displacement_lit_dir_spot_shadow_dfog,
        no_displacement_lit_dir_spot_shadow_cucoloris_dfog,
        no_displacement_lit_dir_omni_dfog,
        no_displacement_lit_dir_omni_shadow_dfog,
        no_displacement_lit_dir_shadow_spot_dfog,
        no_displacement_lit_dir_shadow_spot_shadow_dfog,
        no_displacement_lit_dir_shadow_spot_shadow_cucoloris_dfog,
        no_displacement_lit_dir_shadow_omni_dfog,
        no_displacement_lit_dir_shadow_omni_shadow_dfog,
        no_displacement_lit_spot_spot_dfog,
        no_displacement_lit_spot_spot_shadow_dfog,
        no_displacement_lit_spot_spot_shadow_cucoloris_dfog,
        no_displacement_lit_spot_omni_dfog,
        no_displacement_lit_spot_omni_shadow_dfog,
        no_displacement_lit_spot_shadow_spot_dfog,
        no_displacement_lit_spot_shadow_spot_shadow_dfog,
        no_displacement_lit_spot_shadow_spot_shadow_cucoloris_dfog,
        no_displacement_lit_spot_shadow_omni_dfog,
        no_displacement_lit_spot_shadow_omni_shadow_dfog,
        no_displacement_lit_spot_shadow_cucoloris_spot_dfog,
        no_displacement_lit_spot_shadow_cucoloris_spot_shadow_dfog,
        no_displacement_lit_spot_shadow_cucoloris_spot_shadow_cucoloris_dfog,
        no_displacement_lit_spot_shadow_cucoloris_omni_dfog,
        no_displacement_lit_spot_shadow_cucoloris_omni_shadow_dfog,
        no_displacement_lit_omni_omni_dfog,
        no_displacement_lit_omni_omni_shadow_dfog,
        no_displacement_lit_omni_shadow_omni_dfog,
        no_displacement_lit_omni_shadow_omni_shadow_dfog,
        no_displacement_lit_dynamic_branching_cucoloris_dfog,
        no_displacement_lit_sun_dynamic_branching_cucoloris_dfog,
        no_displacement_lit_dynamic_branching_dfog,
        no_displacement_lit_sun_dynamic_branching_dfog,
        no_displacement_light_spot,
        no_displacement_light_omni,
        no_displacement_light_spot_shadow,
        no_displacement_light_spot_shadow_cucoloris,
        no_displacement_fakelight_normal,
        no_displacement_fakelight_view,
        no_displacement_sunlight_preview,
        no_displacement_case_texture,
        no_displacement_wireframe_solid,
        no_displacement_wireframe_shaded,
        no_displacement_thermal,
        no_displacement_velocity_rigid,
        no_displacement_velocity_skinned,
        no_displacement_debug_bumpmap,
        count,
        total_count,
        none,
    };

    enum class MaterialGameFlags : std::uint8_t {
        none = 0x0,
        emissive = 0x2,
    };

    enum class MaterialSortKey : std::uint8_t {};

    enum class SurfaceTypeBits : std::uint32_t {
        bark = 0x00000001,
        brick = 0x00000002,
        carpet = 0x00000004,
        cloth = 0x00000008,
        concrete = 0x00000010,
        dirt = 0x00000020,
        flesh = 0x00000040,
        foliage = 0x00000080,
        glass = 0x00000100,
        grass = 0x00000200,
        gravel = 0x00000400,
        ice = 0x00000800,
        metal = 0x00001000,
        metal_grate = 0x00002000,
        mud = 0x00004000,
        paper = 0x00008000,
        plaster = 0x00010000,
        rock = 0x00020000,
        sand = 0x00040000,
        snow = 0x00080000,
        water = 0x00100000,
        wood = 0x00200000,
        asphalt = 0x00400000,
        ceramic = 0x00800000,
        plastic = 0x01000000,
        rubber = 0x02000000,
        fruit = 0x04000000,
        paintedmetal = 0x08000000,
        riotshield = 0x10000000,
        slush = 0x20000000,
        cushion = 0x40000000,
    };

    enum class MaterialSurfType : std::int32_t {
        default_,
        bark,
        brick,
        carpet,
        cloth,
        concrete,
        dirt,
        flesh,
        foliage,
        glass,
        grass,
        gravel,
        ice,
        metal,
        metal_grate,
        mud,
        paper,
        plaster,
        rock,
        sand,
        snow,
        water,
        wood,
        asphalt,
        ceramic,
        plastic,
        rubber,
        fruit,
        paintedmetal,
        riotshield,
        slush,
        count,
    };

    struct MaterialInfo {
        const char* name;
        std::uint8_t game_flags;
        std::uint8_t sort_key;
        std::uint8_t texture_atlas_row_count;
        std::uint8_t texture_atlas_column_count;
        std::uint8_t texture_atlas_frame_blend;
        std::uint8_t texture_atlas_as_array;
        std::uint8_t render_flags;
        GfxDrawSurf draw_surf;
        std::uint32_t surface_type_bits;
        std::uint16_t hash_index;
    };

    enum class MaterialConstSource : std::int32_t {
        light_position,
        light_diffuse,
        light_specular,
        light_spotdir,
        light_spotfactors,
        light_falloff_placement,
        light_cucoloris_anim,
        light_position1,
        light_diffuse1,
        light_specular1,
        light_spotdir1,
        light_spotfactors1,
        light_falloff_placement1,
        light_cucoloris_anim1,
        light_position2,
        light_diffuse2,
        light_specular2,
        light_spotdir2,
        light_spotfactors2,
        light_falloff_placement2,
        light_cucoloris_anim2,
        light_position3,
        light_diffuse3,
        light_specular3,
        light_spotdir3,
        light_spotfactors3,
        light_falloff_placement3,
        light_cucoloris_anim3,
        light_position_db_array_0,
        light_position_db_array_1,
        light_position_db_array_2,
        light_position_db_array_3,
        light_diffuse_db_array_0,
        light_diffuse_db_array_1,
        light_diffuse_db_array_2,
        light_diffuse_db_array_3,
        light_specular_db_array_0,
        light_specular_db_array_1,
        light_specular_db_array_2,
        light_specular_db_array_3,
        light_spotdir_db_array_0,
        light_spotdir_db_array_1,
        light_spotdir_db_array_2,
        light_spotdir_db_array_3,
        light_spotfactors_db_array_0,
        light_spotfactors_db_array_1,
        light_spotfactors_db_array_2,
        light_spotfactors_db_array_3,
        light_cucoloris_anim_db_array_0,
        light_cucoloris_anim_db_array_1,
        light_cucoloris_anim_db_array_2,
        light_cucoloris_anim_db_array_3,
        light_falloff_placement_db_array_0,
        light_falloff_placement_db_array_1,
        light_falloff_placement_db_array_2,
        light_falloff_placement_db_array_3,
        light_dyn_count,
        light_dyn_types,
        light_dyn_shadow_types,
        particle_cloud_color,
        gametime,
        generic_material_data,
        eyeoffset,
        model_motionblur_velocity_parms,
        hud_outline_parms,
        postfx_control0,
        postfx_control1,
        postfx_control2,
        postfx_control3,
        postfx_control4,
        postfx_control5,
        postfx_control6,
        postfx_control7,
        postfx_control8,
        postfx_control9,
        postfx_controla,
        postfx_controlb,
        postfx_controlc,
        postfx_controld,
        postfx_controle,
        postfx_controlf,
        filter_tap_0,
        filter_tap_1,
        filter_tap_2,
        filter_tap_3,
        filter_tap_4,
        filter_tap_5,
        filter_tap_6,
        filter_tap_7,
        filter_tap_8,
        filter_tap_9,
        filter_tap_10,
        filter_tap_11,
        color_matrix_r,
        color_matrix_g,
        color_matrix_b,
        render_target_size,
        render_source_size,
        bloom_hq_radius,
        bloom_hq_metering_sensitivity,
        bloom_hq_iris_params,
        bloom_hq_falloff_1,
        bloom_hq_falloff_2,
        fxaa_rcpframeopt,
        volume_light_scatter_1,
        volume_light_scatter_2,
        volume_light_scatter_3,
        model_lightmap_params,
        avg_luminance_params,
        ssao_power_bb_sharpness_step,
        ssao_color_coeff,
        ssao_falloff_depth_scale,
        ssao_uv_to_rot_scale_and_fade,
        ssao_sample_mat_scale,
        ssao_depth_offset_reject,
        lit2d_lightdirx2,
        lit2d_spechalfangledirx2,
        lit2d_ambientcolor,
        lit2d_diffusecolor,
        lit2d_speccolor_specexponent,
        lit2d_additivecolor,
        lit2d_bloodspatter_ambientcolor,
        lit2d_bloodspatter_diffusecolor,
        lit2d_bloodspatter_speccolor_specexponent,
        lit2d_bloodspatter_additivecolor,
        dof_equation_viewmodel_and_far_blur,
        dof_equation_scene,
        dof_lerp_scale,
        dof_lerp_bias,
        dof_row_delta,
        motion_matrix_x,
        motion_matrix_y,
        motion_matrix_w,
        ssr_prev_frame_viewprojection_matrix_r0,
        ssr_prev_frame_viewprojection_matrix_r1,
        ssr_prev_frame_viewprojection_matrix_r2,
        ssr_prev_frame_viewprojection_matrix_r3,
        prev_eyeposition_transform,
        screen_space_reflection_fade,
        clip_space_lookup_scale_and_offset,
        ssr_clip_to_fade_scale_offset_ps,
        msaa_alpha_test_offsets_ps,
        distortion_sample_limits_ps,
        scope_sample_limits_ps,
        mb_uv_to_prev_scaled_clip_mat_c0_ps,
        mb_uv_to_prev_scaled_clip_mat_c1_ps,
        mb_uv_to_prev_scaled_clip_mat_c3_ps,
        prev_frame_viewprojection_matrix_r0,
        prev_frame_viewprojection_matrix_r1,
        prev_frame_viewprojection_matrix_r2,
        prev_frame_viewprojection_matrix_r3,
        scene_eyeoffset,
        prev_frame_eyeoffset,
        motion_blur_hq_params,
        motion_blur_hq_tile_max_params,
        motion_blur_hq_decode_scale_bias,
        static_motionblur_velocity_parms,
        shadowmap_switch_partition,
        shadowmap_scale,
        znear,
        lighting_lookup_scale,
        inv_scene_projection,
        rim_light_0_dir,
        rim_light_0_color,
        rim_light_1_dir,
        rim_light_1_color,
        rim_light_technique,
        const_scr_code_hdr_sky_intensity,
        debug_bumpmap,
        material_color,
        fog,
        fog_color_linear,
        fog_color_gamma,
        fog_sun_consts,
        fog_sun_color_linear,
        fog_sun_color_gamma,
        fog_sun_dir,
        fog_height,
        fog_sky_dir,
        fog_depthhack,
        glow_setup,
        glow_apply,
        glow_setup_alt_color_scale,
        color_bias,
        color_tint_base,
        color_tint_delta,
        color_tint_quadratic_delta,
        mcolor_bias_and_range1,
        mcolor_contrast_scale1,
        mcolor_contrast_pow_and_sat1,
        mcolor_bias2_and_range_scale,
        mcolor_contrast_scale2,
        mcolor_contrast_pow_and_sat2,
        colorization_power_and_desaturation,
        colorization_scale,
        colorization_bias,
        colorization_power_and_desaturation_array,
        colorization_scale_array,
        colorization_bias_array,
        colorization_depth_scale_and_bias,
        colorization_power_and_desaturation_alternate,
        colorization_scale_alternate,
        colorization_bias_alternate,
        colorization_power_and_desaturation_alternate_array,
        colorization_scale_alternate_array,
        colorization_bias_alternate_array,
        colorization_low_and_high_end_points,
        colorization_mid_end_points,
        colorization_power_and_desaturation_low,
        colorization_scale_low,
        colorization_bias_low,
        colorization_power_and_desaturation_mid,
        colorization_scale_mid,
        colorization_bias_mid,
        colorization_power_and_desaturation_high,
        colorization_scale_high,
        colorization_bias_high,
        tone_mapping_toe_strength_toe_numerator,
        tone_mapping_toe_strength_toe_denominator,
        tone_mapping_toe_angle,
        tone_mapping_linear_strength,
        tone_mapping_linear_angle,
        tone_mapping_toe_shoulder_strength,
        tone_mapping_white_point,
        tone_mapping_exposure,
        tone_mapping_white_adaptation_rates,
        msaa_resolve_inv_tone_map_c0_ps,
        msaa_resolve_inv_tone_map_c1_ps,
        msaa_resolve_inv_tone_map_c2_ps,
        msaa_resolve_inv_tone_map_c3_ps,
        msaa_resolve_inv_tone_map_c4_ps,
        msaa_resolve_inv_tone_map_c5_ps,
        msaa_resolve_inv_tone_map_c6_ps,
        outdoor_feather_parms,
        envmap_parms,
        sun_shadowmap_pixel_adjust,
        spot_shadowmap_pixel_adjust,
        spot_shadowmap_pixel_adjust_1,
        spot_shadowmap_pixel_adjust_2,
        spot_shadowmap_pixel_adjust_array_0,
        spot_shadowmap_pixel_adjust_array_1,
        spot_shadowmap_pixel_adjust_array_2,
        spot_shadowmap_pixel_adjust_array_3,
        composite_fx_distortion,
        postfx_fade_effect,
        snowambientcolor,
        viewport_dimensions,
        framebuffer_read,
        thermal_color_offset,
        thermal_fade_control,
        thermal_fade_color,
        playlist_population_params,
        tessellation_parms,
        tessellation_parms2,
        black_level,
        base_lighting_coords,
        light_probe_ambient,
        nearplane_org,
        nearplane_dx,
        nearplane_dy,
        clip_space_lookup_scale,
        clip_space_lookup_offset,
        particle_cloud_matrix0,
        particle_cloud_matrix1,
        particle_cloud_matrix2,
        particle_cloud_spark_color0,
        particle_cloud_spark_color1,
        particle_cloud_spark_color2,
        particle_fountain_parm0,
        particle_fountain_parm1,
        lit2d_bloodspatter_fadesharpness,
        blur_scene_pixel_pos_to_uv,
        reactivemotion_centers_0,
        reactivemotion_centers_1,
        reactivemotion_centers_2,
        reactivemotion_centers_3,
        reactivemotion_centers_4,
        reactivemotion_centers_5,
        reactivemotion_centers_6,
        reactivemotion_centers_7,
        reactivemotion_centers_8,
        reactivemotion_centers_9,
        reactivemotion_centers_10,
        reactivemotion_centers_11,
        reactivemotion_centers_12,
        reactivemotion_centers_13,
        reactivemotion_centers_14,
        reactivemotion_centers_15,
        depth_from_clip,
        code_mesh_arg_0,
        code_mesh_arg_1,
        view_matrix,
        inverse_view_matrix,
        transpose_view_matrix,
        inverse_transpose_view_matrix,
        projection_matrix,
        inverse_projection_matrix,
        transpose_projection_matrix,
        inverse_transpose_projection_matrix,
        view_projection_matrix,
        inverse_view_projection_matrix,
        transpose_view_projection_matrix,
        inverse_transpose_view_projection_matrix,
        shadow_lookup_matrix,
        inverse_shadow_lookup_matrix,
        transpose_shadow_lookup_matrix,
        inverse_transpose_shadow_lookup_matrix,
        shadow_lookup_matrix1,
        inverse_shadow_lookup_matrix1,
        transpose_shadow_lookup_matrix1,
        inverse_transpose_shadow_lookup_matrix1,
        shadow_lookup_matrix2,
        inverse_shadow_lookup_matrix2,
        transpose_shadow_lookup_matrix2,
        inverse_transpose_shadow_lookup_matrix2,
        shadow_lookup_matrix3,
        inverse_shadow_lookup_matrix3,
        transpose_shadow_lookup_matrix3,
        inverse_transpose_shadow_lookup_matrix3,
        world_outdoor_lookup_matrix,
        inverse_world_outdoor_lookup_matrix,
        transpose_world_outdoor_lookup_matrix,
        inverse_transpose_world_outdoor_lookup_matrix,
        prev_frame_world_matrix,
        prev_frame_inverse_world_matrix,
        prev_frame_transpose_world_matrix,
        prev_frame_inverse_transpose_world_matrix,
        world_matrix0,
        inverse_world_matrix0,
        transpose_world_matrix0,
        inverse_transpose_world_matrix0,
        world_view_matrix0,
        inverse_world_view_matrix0,
        transpose_world_view_matrix0,
        inverse_transpose_world_view_matrix0,
        world_view_projection_matrix0,
        inverse_world_view_projection_matrix0,
        transpose_world_view_projection_matrix0,
        inverse_transpose_world_view_projection_matrix0,
        world_matrix1,
        inverse_world_matrix1,
        transpose_world_matrix1,
        inverse_transpose_world_matrix1,
        world_view_matrix1,
        inverse_world_view_matrix1,
        transpose_world_view_matrix1,
        inverse_transpose_world_view_matrix1,
        world_view_projection_matrix1,
        inverse_world_view_projection_matrix1,
        transpose_world_view_projection_matrix1,
        inverse_transpose_world_view_projection_matrix1,
        world_matrix2,
        inverse_world_matrix2,
        transpose_world_matrix2,
        inverse_transpose_world_matrix2,
        world_view_matrix2,
        inverse_world_view_matrix2,
        transpose_world_view_matrix2,
        inverse_transpose_world_view_matrix2,
        world_view_projection_matrix2,
        inverse_world_view_projection_matrix2,
        transpose_world_view_projection_matrix2,
        inverse_transpose_world_view_projection_matrix2,
        const_src_total_count,
        const_src_none,
    };

    enum class MaterialTextureSource : std::int32_t {
        black,
        white,
        identity_normal_map,
        model_lighting,
        lightmap_primary,
        lightmap_secondary,
        shadowmap_sun,
        shadowmap_spot,
        shadowmap_spot_1,
        shadowmap_spot_2,
        shadowmap_spot_3,
        feedback,
        resolved_post_sun,
        resolved_scene,
        hdr_scene_r11g11b10_mipmap,
        post_effect_0,
        post_effect_1,
        light_attenuation,
        light_cucoloris,
        light_attenuation1,
        light_cucoloris1,
        light_attenuation2,
        light_cucoloris2,
        light_attenuation3,
        light_cucoloris3,
        outdoor,
        floatz,
        processed_floatz,
        raw_floatz,
        floatz_stencil,
        raw_stencil,
        half_particles,
        half_particles_z,
        case_texture,
        cinematic_y,
        cinematic_cr,
        cinematic_cb,
        cinematic_a,
        reflection_probe,
        daltonize_clut,
        macroclut,
        pip_scene,
        blur_scene_save,
        character_scene,
        random_rotations,
        ssao,
        postfx_texture_0,
        postfx_texture_1,
        postfx_texture_2,
        postfx_texture_3,
        colorization_alternate_mask,
        color_grading_clut,
        depth_blur_0,
        depth_blur_1,
        scene_luminance,
        textures_src_code_default_depth,
        dynamic_iris_exposure,
        scene_velocity,
        scene_velocity_pass0,
        scene_velocity_pass1,
        generic_float_data,
        apex0_data,
        apex1_data,
        apex2_data,
        voxel_data,
        count,
    };

    enum class MaterialWorldVertexFormat : std::int32_t {
        t1,
        t2n1d0,
        t2n1d1,
        t2n1d2,
        t2n2d0,
        t2n2d1,
        t2n2d2,
        t3n1d0,
        t3n1d1,
        t3n1d2,
        t3n1d3,
        t3n2d0,
        t3n2d1,
        t3n2d2,
        t3n2d3,
        t3n3d0,
        t3n3d1,
        t3n3d2,
        t3n3d3,
        t4n1d0,
        t4n1d1,
        t4n1d2,
        t4n1d3,
        t4n1d4,
        t4n2d0,
        t4n2d1,
        t4n2d2,
        t4n2d3,
        t4n2d4,
        t4n3d0,
        t4n3d1,
        t4n3d2,
        t4n3d3,
        t4n3d4,
        t4n4d0,
        t4n4d1,
        t4n4d2,
        t4n4d3,
        t4n4d4,
        t5n1d0,
        t5n1d1,
        t5n1d2,
        t5n1d3,
        t5n1d4,
        t5n1d5,
        t5n2d0,
        t5n2d1,
        t5n2d2,
        t5n2d3,
        t5n2d4,
        t5n2d5,
        t5n3d0,
        t5n3d1,
        t5n3d2,
        t5n3d3,
        t5n3d4,
        t5n3d5,
        t5n4d0,
        t5n4d1,
        t5n4d2,
        t5n4d3,
        t5n4d4,
        t5n4d5,
        t5n5d0,
        t5n5d1,
        t5n5d2,
        t5n5d3,
        t5n5d4,
        t5n5d5,
        t6n1d0,
        t6n1d1,
        t6n1d2,
        t6n1d3,
        t6n1d4,
        t6n1d5,
        t6n1d6,
        t6n2d0,
        t6n2d1,
        t6n2d2,
        t6n2d3,
        t6n2d4,
        t6n2d5,
        t6n2d6,
        t6n3d0,
        t6n3d1,
        t6n3d2,
        t6n3d3,
        t6n3d4,
        t6n3d5,
        t6n3d6,
        t6n4d0,
        t6n4d1,
        t6n4d2,
        t6n4d3,
        t6n4d4,
        t6n4d5,
        t6n4d6,
        t6n5d0,
        t6n5d1,
        t6n5d2,
        t6n5d3,
        t6n5d4,
        t6n5d5,
        t6n5d6,
        t7n1d0,
        t7n1d1,
        t7n1d2,
        t7n1d3,
        t7n1d4,
        t7n1d5,
        t7n1d6,
        t7n1d7,
        t7n2d0,
        t7n2d1,
        t7n2d2,
        t7n2d3,
        t7n2d4,
        t7n2d5,
        t7n2d6,
        t7n2d7,
        t7n3d0,
        t7n3d1,
        t7n3d2,
        t7n3d3,
        t7n3d4,
        t7n3d5,
        t7n3d6,
        t7n3d7,
        t7n4d0,
        t7n4d1,
        t7n4d2,
        t7n4d3,
        t7n4d4,
        t7n4d5,
        t7n4d6,
        t7n4d7,
        t7n5d0,
        t7n5d1,
        t7n5d2,
        t7n5d3,
        t7n5d4,
        t7n5d5,
        t7n5d6,
        t7n5d7,
        t8n1d0,
        t8n1d1,
        t8n1d2,
        t8n1d3,
        t8n1d4,
        t8n1d5,
        t8n1d6,
        t8n1d7,
        t8n1d8,
        t8n2d0,
        t8n2d1,
        t8n2d2,
        t8n2d3,
        t8n2d4,
        t8n2d5,
        t8n2d6,
        t8n2d7,
        t8n2d8,
        t8n3d0,
        t8n3d1,
        t8n3d2,
        t8n3d3,
        t8n3d4,
        t8n3d5,
        t8n3d6,
        t8n3d7,
        t8n3d8,
        t8n4d0,
        t8n4d1,
        t8n4d2,
        t8n4d3,
        t8n4d4,
        t8n4d5,
        t8n4d6,
        t8n4d7,
        t8n4d8,
        t8n5d0,
        t8n5d1,
        t8n5d2,
        t8n5d3,
        t8n5d4,
        t8n5d5,
        t8n5d6,
        t8n5d7,
        t8n5d8,
        t9n1d0,
        t9n1d1,
        t9n1d2,
        t9n1d3,
        t9n1d4,
        t9n1d5,
        t9n1d6,
        t9n1d7,
        t9n1d8,
        t9n2d0,
        t9n2d1,
        t9n2d2,
        t9n2d3,
        t9n2d4,
        t9n2d5,
        t9n2d6,
        t9n2d7,
        t9n2d8,
        t9n3d0,
        t9n3d1,
        t9n3d2,
        t9n3d3,
        t9n3d4,
        t9n3d5,
        t9n3d6,
        t9n3d7,
        t9n3d8,
        t9n4d0,
        t9n4d1,
        t9n4d2,
        t9n4d3,
        t9n4d4,
        t9n4d5,
        t9n4d6,
        t9n4d7,
        t9n4d8,
        t9n5d0,
        t9n5d1,
        t9n5d2,
        t9n5d3,
        t9n5d4,
        t9n5d5,
        t9n5d6,
        t9n5d7,
        t9n5d8,
        count,
    };

    enum class MaterialVertexDeclType : std::int32_t {
        generic = 0,
        packed = 1,
        packed_vertlit = 4,
        packed_mlmap = 5,
        count = 249,
    };

    enum class MaterialStreamRoutingSource : std::int32_t {
        position = 0x0,
        color = 0x1,
        texcoord_0 = 0x2,
        normal = 0x3,
        tangent = 0x4,
        optional_begin = 0x5,
        pre_optional_begin = 0x4,
        texcoord_1 = 0x5,
        texcoord_2 = 0x6,
        texcoord_3 = 0x7,
        texcoord_4 = 0x8,
        vertex_lit_0 = 0x9,
        vertex_lit_1 = 0xA,
        vertex_lit_2 = 0xB,
        model_lmap_coords = 0xC,
        normal_transform_0 = 0xD,
        normal_transform_1 = 0xE,
        normal_transform_2 = 0xF,
        normal_transform_3 = 0x10,
        color2 = 0x11,
        texel_density_0 = 0x12,
        texel_density_1 = 0x13,
        displacement_weights_0 = 0x14,
        displacement_weights_1 = 0x15,
        count = 0x16,
    };

    struct GfxComputeShaderLoadDef {
        std::uint8_t* program;
        std::uint32_t program_size;
    };

    struct ComputeShaderProgram {
        ID3D11ComputeShader* cs;
        GfxComputeShaderLoadDef load_def;
    };

    struct ComputeShader {
        const char* name;
        ComputeShaderProgram prog;
    };

    struct GfxVertexShaderLoadDef {
        std::uint8_t* program;
        std::uint32_t program_size;
        std::uint16_t load_for_renderer;
        std::uint32_t micro_code_crc;
    };

    struct MaterialVertexShaderProgram {
        ID3D11VertexShader* vs;
        GfxVertexShaderLoadDef load_def;
    };

    struct MaterialVertexShader {
        const char* name;
        MaterialVertexShaderProgram prog;
    };

    struct MaterialStreamRouting {
        std::uint8_t source;
        std::uint8_t dest;
        std::uint8_t mask;
    };

    struct MaterialVertexStreamRouting {
        MaterialStreamRouting data[32];
        ID3D11InputLayout* decl[249];
    };

    struct MaterialVertexDeclaration {
        const char* name;
        std::uint8_t stream_count;
        bool has_optional_source;
        MaterialVertexStreamRouting routing;
    };

    struct GfxHullShaderLoadDef {
        std::uint8_t* program;
        std::uint32_t program_size;
        std::uint16_t load_for_renderer;
    };

    struct MaterialHullShaderProgram {
        ID3D11HullShader* hs;
        GfxHullShaderLoadDef load_def;
    };

    struct MaterialHullShader {
        const char* name;
        MaterialHullShaderProgram prog;
    };

    struct GfxDomainShaderLoadDef {
        std::uint8_t* program;
        std::uint32_t program_size;
        std::uint16_t load_for_renderer;
    };

    struct MaterialDomainShaderProgram {
        ID3D11DomainShader* ds;
        GfxDomainShaderLoadDef load_def;
    };

    struct MaterialDomainShader {
        const char* name;
        MaterialDomainShaderProgram prog;
    };

    struct GfxPixelShaderLoadDef {
        std::uint8_t* program;
        std::uint32_t program_size;
        std::uint16_t load_for_renderer;
        std::uint32_t micro_code_crc;
    };

    struct MaterialPixelShaderProgram {
        ID3D11PixelShader* ps;
        GfxPixelShaderLoadDef load_def;
    };

    struct MaterialPixelShader {
        const char* name;
        MaterialPixelShaderProgram prog;
    };

    struct MaterialArgumentCodeConst {
        std::uint16_t index;
        std::uint8_t first_row;
        std::uint8_t row_count;
    };

    union MaterialArgumentDef {
        const float* literal_const;
        MaterialArgumentCodeConst code_const;
        std::uint32_t code_sampler;
        std::uint32_t name_hash;
    };

    enum class MaterialShaderArgumentType : std::uint8_t {
        code_const,
        code_texture,
        code_sampler,
        material_const,
        literal_const,
        material_texture,
        material_sampler,
        count,
    };

    struct MaterialShaderArgument {
        std::uint8_t type;
        std::uint8_t shader;
        std::uint16_t dest;
        MaterialArgumentDef u;
    };

    enum class CustomSamplerFlags : std::uint8_t {
        reflection_probe = 0x1,
        lightmap_primary = 0x2,
        lightmap_secondary = 0x4,
    };

    enum class CustomBufferFlags : std::uint32_t {
        per_prim = 0x1,
        per_object = 0x2,
        per_stable = 0x4,
        material = 0x8,
        subdomain = 0x10,
        reactive_motion = 0x20,
        reactive_turbulence_effectors = 0x40,
        smodel_worldmatrix = 0x80,
        smodel_lighting = 0x100,
        smodel_ambient = 0x200,
        skinned_cached_prev_frame = 0x400,
        unknown800 = 0x800,
        subdiv_patch = 0x1000,
        regular_patch_flags = 0x2000,
        unknown4000 = 0x4000,
        unknown8000 = 0x8000,
    };

    enum class PrecompiledIndex : std::uint8_t {
        lit = 1,
        unlit = 2,
        ambient = 3,
        vertex_lit = 4,
        model_lmap = 5,
    };

    struct MaterialPass {
        MaterialVertexShader* vertex_shader;
        MaterialVertexDeclaration* vertex_decl;
        MaterialHullShader* hull_shader;
        MaterialDomainShader* domain_shader;
        MaterialPixelShader* pixel_shader;
        std::uint8_t pixel_output_mask;
        std::uint8_t per_prim_arg_count;
        std::uint8_t per_obj_arg_count;
        std::uint8_t stable_arg_count;
        std::uint16_t per_prim_arg_size;
        std::uint16_t per_obj_arg_size;
        std::uint16_t stable_arg_size;
        std::uint8_t zone;
        std::uint8_t per_prim_constant_buffer;
        std::uint8_t per_obj_constant_buffer;
        std::uint8_t stable_constant_buffer;
        std::uint32_t custom_buffer_flags;
        std::uint8_t custom_sampler_flags;
        std::uint8_t precompiled_index;
        std::uint8_t stage_config;
        MaterialShaderArgument* args;
    };

    struct MaterialTechniqueHeader {
        const char* name;
        std::uint16_t flags;
        std::uint16_t pass_count;
    };

    struct MaterialTechnique {
        MaterialTechniqueHeader hdr;
        MaterialPass pass_array[1];
    };

    struct MaterialTechniqueSet {
        const char* name;
        std::uint16_t flags;
        std::uint8_t world_vert_format;
        std::uint8_t pre_displacement_only_count;
        MaterialTechnique* techniques[412];
    };

    struct GfxImageLoadDef {
        char level_count;
        char num_elements;
        char unknown_2[2];
        std::int32_t flags;
        std::int32_t format;
        std::int32_t resource_size;
        char data[1];
    };

    struct GfxTexture {
        union {
            ID3D11Texture1D* linemap;
            ID3D11Texture2D* map;
            ID3D11Texture3D* volmap;
            ID3D11Texture2D* cubemap;
            GfxImageLoadDef* load_def;
        };
        ID3D11ShaderResourceView* shader_view;
        ID3D11ShaderResourceView* shader_view_alternate;
    };

    struct Picmip {
        std::uint8_t platform[2];
    };

    struct GfxImageStreamLevelCountAndSize {
        std::int32_t pixel_size : 26;
        std::int32_t level_count : 6;
    };

    struct GfxImageStreamData {
        std::uint16_t width;
        std::uint16_t height;
        GfxImageStreamLevelCountAndSize level_count_and_size;
    };

    enum class MapType : std::uint8_t {
        none,
        invalid1,
        maptype_1d,
        maptype_2d,
        maptype_3d,
        cube,
        array,
        count,
    };

    enum class ImgTs : std::uint8_t {
        ts_2d,
        function,
        color_map,
        detail_map,
        unused_2,
        normal_map,
        unused_3,
        unused_4,
        specular_map,
        unused_5,
        oceanflow_displacement_map,
        water_map,
        ocean_displacement_map,
        displacement_map,
        parallax_map,
        count,
    };

    enum class ImgCategory : std::uint8_t {
        unknown = 0x0,
        auto_generated = 0x1,
        lightmap = 0x2,
        load_from_file = 0x3,
        raw = 0x4,
        first_unmanaged = 0x5,
        water = 0x5,
        rendertarget = 0x6,
        temp = 0x7,
    };

    struct GfxImage {
        GfxTexture texture;
        DXGI_FORMAT image_format;
        MapType map_type;
        std::uint8_t semantic;
        std::uint8_t category;
        std::uint8_t flags;
        Picmip picmip;
        char unknown_22[2];
        std::uint32_t data_len1;
        std::uint32_t data_len2;
        std::uint16_t width;
        std::uint16_t height;
        std::uint16_t depth;
        std::uint16_t num_elements;
        std::uint8_t level_count;
        std::uint8_t streamed;
        char unknown_36[2];
        std::uint8_t* pixel_data;
        GfxImageStreamData streams[4];
        const char* name;
    };

    struct GfxColorFloat {
        float array[4];
    };

    struct GfxLightImage {
        GfxImage* image;
        std::uint8_t sampler_state;
    };

    struct GfxLightDef {
        const char* name;
        GfxLightImage attenuation;
        GfxLightImage cucoloris;
        std::int32_t lmap_lookup_start;
    };

    struct WaterWritable {
        float float_time;
    };

    struct Water {
        WaterWritable writable;
        float* h0_x;
        float* h0_y;
        float* w_term;
        std::int32_t m;
        std::int32_t n;
        float lx;
        float lz;
        float gravity;
        float windvel;
        float winddir[2];
        float amplitude;
        GfxImage* image;
        GfxImage* staging_image;
    };

    union MaterialTextureDefInfo {
        GfxImage* image;
        Water* water;
    };

    struct MaterialTextureDef {
        std::uint32_t name_hash;
        char name_start;
        char name_end;
        std::uint8_t sampler_state;
        std::uint8_t semantic;
        MaterialTextureDefInfo u;
    };

    struct MaterialConstantDef {
        std::uint32_t name_hash;
        char name[12];
        float literal[4];
    };

    enum class GfxStateBitRawBits0 : std::uint32_t {
        atest_disable = 0x1,
        atest_shift = 0x1,
        atest_gt_0 = 0x2,
        atest_lt_128 = 0x4,
        atest_ge_128 = 0x6,
        atest_mask = 0x6,
        cull_shift = 0x3,
        cull_none = 0x8,
        cull_back = 0x10,
        cull_front = 0x18,
        cull_mask = 0x18,
        polymode_line = 0x20,
        gammawrite = 0x40,
        stencil_ref_shift = 0x8,
        stencil_ref_zero = 0x0,
        stencil_ref_bit_0 = 0x100,
        stencil_ref_bit_1 = 0x200,
        stencil_ref_bit_2 = 0x400,
        stencil_ref_bit_3 = 0x800,
        stencil_ref_bit_4 = 0x1000,
        stencil_ref_bit_5 = 0x2000,
        stencil_ref_bit_6 = 0x4000,
        stencil_ref_bit_7 = 0x8000,
        stencil_ref_mask = 0xFF00,
    };

    enum class GfxStateBitRawBits1 : std::uint32_t {
        depthwrite = 0x1,
        depthtest_disable = 0x2,
        depthtest_shift = 0x2,
        depthtest_always = 0x0,
        depthtest_less = 0x4,
        depthtest_equal = 0x8,
        depthtest_lessequal = 0xC,
        depthtest_mask = 0xC,
        polygon_offset_shift = 0x4,
        polygon_offset_0 = 0x0,
        polygon_offset_1 = 0x10,
        polygon_offset_2 = 0x20,
        polygon_offset_shadowmap = 0x30,
        polygon_offset_mask = 0x30,
        stencil_front_enable = 0x40,
        stencil_back_enable = 0x80,
        stencil_mask = 0xC0,
        stencil_front_pass_shift = 0x8,
        stencil_front_fail_shift = 0xB,
        stencil_front_zfail_shift = 0xE,
        stencil_front_func_shift = 0x11,
        stencil_front_mask = 0xFFF00,
        stencil_back_pass_shift = 0x14,
        stencil_back_fail_shift = 0x17,
        stencil_back_zfail_shift = 0x1A,
        stencil_back_func_shift = 0x1D,
        stencil_back_mask = 0xFFF00000,
        stencilfunc_frontback_mask = 0xE00E0000,
        stencilop_frontback_mask = 0x1FF1FF00,
    };

    enum class GfxStateBitRawBits2 : std::uint32_t {
        srcblend_rgb_shift = 0x0,
        srcblend_rgb_mask = 0xF,
        dstblend_rgb_shift = 0x4,
        dstblend_rgb_mask = 0xF0,
        blendop_rgb_shift = 0x8,
        blendop_rgb_mask = 0x700,
        blend_rgb_mask = 0x7FF,
        srcblend_alpha_shift = 0xC,
        srcblend_alpha_mask = 0xF000,
        dstblend_alpha_shift = 0x10,
        dstblend_alpha_mask = 0xF0000,
        blendop_alpha_shift = 0x14,
        blendop_alpha_mask = 0x700000,
        blend_alpha_mask = 0x7FF000,
        blend_colorwrite_shift = 0x18,
        blend_colorwrite_r = 0x1000000,
        blend_colorwrite_g = 0x2000000,
        blend_colorwrite_b = 0x4000000,
        blend_colorwrite_a = 0x8000000,
        blend_colorwrite_rgb = 0x7000000,
        blend_colorwrite_mask = 0xF000000,
        gfxs2_depthwrite_opaque = 0x10000000,
    };

    enum class GfxStencilOp : std::int32_t {
        keep = 0x0,
        zero = 0x1,
        replace = 0x2,
        incrsat = 0x3,
        decrsat = 0x4,
        invert = 0x5,
        incr = 0x6,
        decr = 0x7,
        count = 0x8,
        mask = 0x7,
    };

    enum class GfxStencilFunc : std::int32_t {
        never = 0x0,
        less = 0x1,
        equal = 0x2,
        lessequal = 0x3,
        greater = 0x4,
        notequal = 0x5,
        greaterequal = 0x6,
        always = 0x7,
        count = 0x8,
        mask = 0x7,
    };

    struct GfxStatebitsFlags {
        GfxStateBitRawBits0 loadbit0;
        GfxStateBitRawBits1 loadbit1;
        GfxStateBitRawBits2 loadbit2;
    };

    union GfxStateBitsRaw {
        GfxStatebitsFlags flags;
        std::uint32_t load_bits[3];
    };

    enum class GfxStateBitRawBitsIndex : std::uint32_t {
        cull_index,
        depth_stencil_index,
        blend_index,
    };

    enum class GfxDepthStencilMode : std::int32_t {
        default_ = 0x0,
        hud_outline = 0x1,
        hud_outline_zfail = 0x2,
        motion_blur_hq = 0x3,
        depth_hack = 0x4,
        force_depth_write = 0x5,
        force_depth_write_hud_outline = 0x6,
        force_depth_write_hud_outline_zfail = 0x7,
        cached_spot_stencil_incr_sat = 0x8,
        cached_spot_stencil_incr_sat_clear_depth = 0x9,
        cached_spot_stencil_full_mask = 0xA,
        count = 0xB,
        gfx_depth_stencil_first_force_depth = 0x5,
    };

    enum class RasterizerState : std::uint8_t {
        cull_shift = 0x0,
        cull_none = 0x1,
        cull_back = 0x2,
        cull_front = 0x3,
        cull_mask = 0x3,
        polygon_offset_shift = 0x2,
        polygon_offset_mask = 0xC,
        polymode_line_shift = 0x4,
        polymode_line_mask = 0x10,
        index_mask = 0x1F,
        atest_shift = 0x5,
        atest_mask = 0x60,
        gammawrite_shift = 0x7,
        gammawrite_mask = 0x80,
    };

    struct GfxStateBits {
        std::uint32_t load_bits[3];
        std::uint8_t zone;
        std::uint8_t depth_stencil_state[11];
        std::uint8_t blend_state;
        std::uint8_t rasterizer_state;
    };

    struct MaterialConstantBufferDef {
        std::uint32_t vs_data_size;
        std::uint32_t hs_data_size;
        std::uint32_t ds_data_size;
        std::uint32_t ps_data_size;
        std::uint32_t vs_offset_data_size;
        std::uint32_t hs_offset_data_size;
        std::uint32_t ds_offset_data_size;
        std::uint32_t ps_offset_data_size;
        std::uint8_t* vs_data;
        std::uint8_t* hs_data;
        std::uint8_t* ds_data;
        std::uint8_t* ps_data;
        std::uint16_t* vs_offset_data;
        std::uint16_t* hs_offset_data;
        std::uint16_t* ds_offset_data;
        std::uint16_t* ps_offset_data;
        ID3D11Buffer* vs_constant_buffer;
        ID3D11Buffer* hs_constant_buffer;
        ID3D11Buffer* ds_constant_buffer;
        ID3D11Buffer* ps_constant_buffer;
    };

    enum class MaterialStateFlags : std::uint8_t {
        cull_back = 0x1,
        cull_front = 0x2,
        cull_mask = 0x3,
        decal = 0x4,
        writes_depth = 0x8,
        uses_depth_buffer = 0x10,
        uses_stencil_buffer = 0x20,
    };

    enum class GfxCameraRegionType : std::uint8_t {
        lit_opaque = 0x0,
        lit_decal = 0x1,
        lit_trans = 0x2,
        emissive = 0x3,
        depth_hack = 0x4,
        light_map_opaque = 0x5,
        hud_outline = 0x6,
        motionblur = 0x7,
        count = 0x8,
        none = 0x8,
    };

    enum class MaterialType : std::uint8_t {
        default_ = 0x0,
        model_first = 0x1,
        model = 0x1,
        model_vertcol = 0x2,
        model_vertcol_grey = 0x3,
        model_quantized = 0x4,
        model_quantized_vertcol = 0x5,
        model_quantized_vertcol_grey = 0x6,
        model_vertlit = 0x7,
        model_vertlit_vertcol = 0x8,
        model_vertlit_vertcol_grey = 0x9,
        model_vertlit_quantized = 0xA,
        model_vertlit_quantized_vertcol = 0xB,
        model_vertlit_quantized_vertcol_grey = 0xC,
        model_lmap = 0xD,
        model_lmap_vertcol = 0xE,
        model_lmap_vertcol_grey = 0xF,
        model_lmap_quantized = 0x10,
        model_lmap_quantized_vertcol = 0x11,
        model_lmap_quantized_vertcol_grey = 0x12,
        model_last = 0x12,
        model_subdiv_first = 0x13,
        model_subdiv = 0x13,
        model_subdiv_vertcol = 0x14,
        model_subdiv_tension = 0x15,
        model_subdiv_vertlit = 0x16,
        model_subdiv_vertlit_vertcol = 0x17,
        model_subdiv_lmap = 0x18,
        model_subdiv_lmap_vertcol = 0x19,
        model_subdiv_last = 0x19,
        world_first = 0x1A,
        world = 0x1A,
        world_vertcol = 0x1B,
        world_last = 0x1B,
        count = 0x1C,
    };

    enum class MaterialAssetFlags : std::uint8_t {
        none,
    };

    struct Material {
        MaterialInfo info;
        std::uint8_t state_bits_entry[412];
        std::uint8_t texture_count;
        std::uint8_t constant_count;
        std::uint8_t state_bits_count;
        std::uint8_t state_flags;
        std::uint8_t camera_region;
        std::uint8_t material_type;
        std::uint8_t layer_count;
        std::uint8_t asset_flags;
        char unknown_1cc[4];
        MaterialTechniqueSet* technique_set;
        MaterialTextureDef* texture_table;
        MaterialConstantDef* constant_table;
        GfxStateBits* state_bits_table;
        std::uint8_t constant_buffer_index[412];
        char unknown_38c[4];
        MaterialConstantBufferDef* constant_buffer_table;
        std::uint8_t constant_buffer_count;
        char unknown_399[7];
        const char** sub_materials;
    };

    union XAnimDynamicFrames {
        std::uint8_t (*bytes)[3];
        std::uint16_t (*shorts)[3];
    };

    union XAnimDynamicIndices {
        std::uint8_t bytes[1];
        std::uint16_t shorts[1];
    };

    struct XAnimPartTransFrames {
        float mins[3];
        float size[3];
        XAnimDynamicFrames frames;
        XAnimDynamicIndices indices;
    };

    union XAnimPartTransData {
        XAnimPartTransFrames frames;
        float frame0[3];
    };

    struct XAnimPartTrans {
        std::uint16_t size;
        std::uint8_t small_trans;
        XAnimPartTransData u;
    };

    struct XAnimDeltaPartQuatDataFrames2 {
        std::int16_t (*frames)[2];
        XAnimDynamicIndices indices;
    };

    union XAnimDeltaPartQuatData2 {
        XAnimDeltaPartQuatDataFrames2 frames;
        std::int16_t frame0[2];
    };

    struct XAnimDeltaPartQuat2 {
        std::uint16_t size;
        XAnimDeltaPartQuatData2 u;
    };

    struct XAnimDeltaPartQuatDataFrames {
        std::int16_t (*frames)[4];
        XAnimDynamicIndices indices;
    };

    union XAnimDeltaPartQuatData {
        XAnimDeltaPartQuatDataFrames frames;
        std::int16_t frame0[4];
    };

    struct XAnimDeltaPartQuat {
        std::uint16_t size;
        XAnimDeltaPartQuatData u;
    };

    struct XAnimDeltaPart {
        XAnimPartTrans* trans;
        XAnimDeltaPartQuat2* quat2;
        XAnimDeltaPartQuat* quat;
    };

    union XAnimIndices {
        std::uint8_t* bytes;
        std::uint16_t* shorts;
        void* data;
    };

    struct XAnimNotifyInfo {
        ScrString name;
        float time;
    };

    enum class XAnimPartsFlags : std::int32_t {
        loop = 0x1,
        delta = 0x2,
        delta_3d = 0x4,
        default_ = 0x8,
        shmem = 0x10,
    };

    struct XAnimParts {
        const char* name;
        std::uint16_t data_byte_count;
        std::uint16_t data_short_count;
        std::uint16_t data_int_count;
        std::uint16_t random_data_byte_count;
        std::uint16_t random_data_int_count;
        std::uint16_t numframes;
        std::uint8_t flags;
        std::uint8_t bone_count[10];
        std::uint8_t notify_count;
        std::uint8_t asset_type;
        std::uint8_t ik_type;
        std::uint32_t random_data_short_count;
        std::uint32_t index_count;
        float framerate;
        float frequency;
        ScrString* names;
        char* data_byte;
        std::int16_t* data_short;
        std::int32_t* data_int;
        std::int16_t* random_data_short;
        std::uint8_t* random_data_byte;
        std::int32_t* random_data_int;
        XAnimIndices indices;
        XAnimNotifyInfo* notify;
        XAnimDeltaPart* delta_part;
    };

    struct DObjAnimMat {
        float quat[4];
        float trans[3];
        float trans_weight;
    };

    struct ReactiveMotionModelPart {
        float center[3];
        float stiffness;
    };

    struct XSurfaceCollisionAabb {
        std::uint16_t mins[3];
        std::uint16_t maxs[3];
    };

    struct XSurfaceCollisionNode {
        XSurfaceCollisionAabb aabb;
        std::uint16_t child_begin_index;
        std::uint16_t child_count;
    };

    struct XSurfaceCollisionLeaf {
        std::uint16_t triangle_begin_index;
    };

    struct XSurfaceCollisionTree {
        float trans[3];
        float scale[3];
        std::uint32_t node_count;
        XSurfaceCollisionNode* nodes;
        std::uint32_t leaf_count;
        XSurfaceCollisionLeaf* leafs;
    };

    struct XRigidVertList {
        std::uint16_t bone_offset;
        std::uint16_t vert_count;
        std::uint16_t tri_offset;
        std::uint16_t tri_count;
        XSurfaceCollisionTree* collision_tree;
    };

    union PackedUnitVec {
        std::uint32_t packed;
    };

    union PackedTexCoords {
        std::uint32_t packed;
    };

    union GfxColor {
        std::uint8_t array[4];
        std::uint32_t packed;
    };

    struct GfxQuantizedNoColorMotionVertex {
        std::int16_t xyz[3];
        std::int16_t binormal_sign_and_height;
        PackedUnitVec normal;
        PackedUnitVec tangent;
        PackedTexCoords tex_coord;
        GfxColor piece_index;
    };

    struct GfxQuantizedNoColorVertex {
        std::int16_t xyz[3];
        std::int16_t binormal_sign;
        PackedUnitVec normal;
        PackedUnitVec tangent;
        PackedTexCoords tex_coord;
    };

    struct GfxQuantizedVertex {
        std::int16_t xyz[3];
        std::int16_t binormal_sign;
        PackedUnitVec normal;
        PackedUnitVec tangent;
        PackedTexCoords tex_coord;
        GfxColor color;
    };

    struct GfxQuantizedMotionVertex {
        std::int16_t xyz[3];
        std::int16_t binormal_sign_and_height;
        PackedUnitVec normal;
        PackedUnitVec tangent;
        PackedTexCoords tex_coord;
        GfxColor piece_index;
    };

    struct GfxPackedVertex {
        float xyz[3];
        float binormal_sign;
        GfxColor color;
        PackedTexCoords tex_coord;
        PackedUnitVec normal;
        PackedUnitVec tangent;
    };

    struct GfxPackedMotionVertex {
        float xyz[3];
        float binormal_sign_and_height;
        GfxColor piece_index;
        PackedTexCoords tex_coord;
        PackedUnitVec normal;
        PackedUnitVec tangent;
    };

    union GfxVertexUnion0 {
        GfxQuantizedNoColorVertex* quantized_no_color_verts0;
        GfxQuantizedNoColorMotionVertex* quantized_no_color_motion_verts0;
        GfxQuantizedVertex* quantized_verts0;
        GfxQuantizedMotionVertex* quantized_motion_verts0;
        GfxPackedVertex* packed_verts0;
        GfxPackedMotionVertex* packed_motion_verts0;
        void* verts0;
    };

    struct Face {
        std::uint16_t v1;
        std::uint16_t v2;
        std::uint16_t v3;
    };

    struct XSubdivRigidVertList {
        std::uint32_t first_face;
        std::uint32_t face_count;
        std::uint32_t first_regular_patch;
        std::uint32_t regular_patch_count;
    };

    struct XSurfaceSubdivLevel {
        XSubdivRigidVertList* rigid_vert_lists;
        std::uint32_t face_count;
        std::uint32_t regular_patch_count;
        std::uint32_t regular_patch_offset;
        std::uint32_t face_point_count;
        std::uint32_t face_point_valence4_count;
        std::uint32_t face_point_buffer_size;
        std::uint32_t edge_point_count;
        std::uint32_t edge_point_smooth_end;
        std::uint32_t edge_point_uv_border_end;
        std::uint32_t vertex_point_count;
        std::uint32_t vertex_point_valence4_count;
        std::uint32_t vertex_point_buffer_size;
        std::uint32_t normal_count;
        std::uint32_t normal_buffer_size;
        std::uint32_t transition_point_count;
        std::uint32_t vert_count;
        std::uint32_t vert_offset;
        std::uint16_t* face_indices;
        std::uint16_t* regular_patch_indices;
        std::uint32_t* regular_patch_flags;
        std::uint32_t* face_points;
        std::uint32_t* edge_points;
        std::uint32_t* vertex_points;
        std::uint32_t* normals;
        std::uint32_t* transition_points;
        float* regular_patch_cones;
        ID3D11Buffer* regular_patch_index_buffer;
        ID3D11Buffer* face_index_buffer;
        ID3D11ShaderResourceView* regular_patch_index_buffer_view;
        ID3D11ShaderResourceView* regular_patch_flags_view;
        ID3D11ShaderResourceView* face_points_view;
        ID3D11ShaderResourceView* edge_points_view;
        ID3D11ShaderResourceView* vertex_points_view;
        ID3D11ShaderResourceView* normals_view;
        ID3D11ShaderResourceView* transition_points_view;
        ID3D11ShaderResourceView* regular_patch_cones_view;
    };

    struct GfxSubdivCache {
        std::uint32_t size;
        ID3D11Buffer* subdiv_cache_buffer;
        ID3D11ShaderResourceView* subdiv_cache_view;
    };

    struct XSurfaceSubdivInfo {
        XSurfaceSubdivLevel* levels;
        std::int32_t flags;
        std::int32_t total_vert_count;
        std::int32_t total_regular_patch_count;
        std::int32_t unknown_14;
        std::int32_t unknown_18;
        std::int32_t unknown_1c;
        GfxSubdivCache cache;
    };

    struct BlendVertsUnknown {
        std::uint16_t b[15];
        std::uint16_t blend_vert_count_index;
    };

    using XBlendInfo = std::uint16_t;

    enum class SurfaceFlags : std::int32_t {
        vertcol_grey = 0x1,
        vertcol_none = 0x2,
        skinned = 0x4,
        reactive_motion = 0x8,
        lightmap_coords = 0x10,
        tension = 0x20,
    };

    struct XSurface {
        std::uint16_t flags;
        std::uint16_t vert_count;
        std::uint16_t tri_count;
        std::uint8_t rigid_vert_list_count;
        std::uint8_t subdiv_level_count;
        std::int16_t blend_vert_counts[8];
        GfxVertexUnion0 verts0;
        Face* tri_indices;
        ID3D11Buffer* vb0;
        ID3D11ShaderResourceView* vb0_view;
        ID3D11Buffer* index_buffer;
        XRigidVertList* rigid_vert_lists;
        XBlendInfo* blend_verts;
        BlendVertsUnknown* blend_verts_table;
        ID3D11Buffer* blend_verts_buffer;
        ID3D11ShaderResourceView* blend_verts_view;
        float (*lmap_unwrap)[2];
        ID3D11Buffer* vblmap_buffer;
        ID3D11ShaderResourceView* vblmap_view;
        XSurfaceSubdivInfo* subdiv;
        float* tension_data;
        std::uint16_t* tension_accum_table;
        ID3D11Buffer* tension_accum_table_buffer;
        ID3D11ShaderResourceView* tension_accum_table_view;
        ID3D11Buffer* tension_data_buffer;
        ID3D11ShaderResourceView* tension_data_view;
        ID3D11ShaderResourceView* index_buffer_view;
        std::uint32_t vertex_lighting_index;
        std::int32_t part_bits[8];
    };

    struct XModelSurfs {
        const char* name;
        XSurface* surfs;
        std::uint16_t numsurfs;
        std::int32_t part_bits[8];
    };

    struct XModelLodInfo {
        float dist;
        std::uint16_t numsurfs;
        std::uint16_t surf_index;
        XModelSurfs* model_surfs;
        std::int32_t part_bits[8];
        XSurface* surfs;
        std::int32_t subdiv_lod_valid_mask;
        char flags;
        char unknown_3d[3];
    };

    struct XModelCollSurf {
        Bounds bounds;
        std::int32_t bone_idx;
        std::int32_t contents;
        std::int32_t surf_flags;
    };

    struct XBoneInfo {
        Bounds bounds;
        union {
            float radius_squared;
            std::uint32_t radius_squared_as_int;
        };
    };

    struct Cplane {
        float normal[3];
        float dist;
        std::uint8_t type;
    };

    struct Cbrushside {
        Cplane* plane;
        std::uint16_t material_num;
        std::uint8_t first_adjacent_side_offset;
        std::uint8_t edge_count;
    };

    using Cbrushedge = std::uint8_t;

    struct Cbrush {
        std::uint16_t numsides;
        std::uint16_t glass_piece_index;
        Cbrushside* sides;
        Cbrushedge* base_adjacent_side;
        std::int16_t axial_material_num[2][3];
        std::uint8_t first_adjacent_side_offsets[2][3];
        std::uint8_t edge_count[2][3];
    };

    struct BrushWrapper {
        Bounds bounds;
        Cbrush brush;
        std::int32_t total_edge_count;
        Cplane* planes;
    };

    enum class PhysicsGeomType : std::int32_t {
        none,
        box,
        brushmodel,
        brush,
        collmap,
        cylinder,
        capsule,
        glass,
        count,
    };

    struct PhysGeomInfo {
        BrushWrapper* brush_wrapper;
        std::int32_t type;
        float orientation[3][3];
        Bounds bounds;
    };

    struct PhysMass {
        float center_of_mass[3];
        float moments_of_inertia[3];
        float products_of_inertia[3];
    };

    struct PhysCollmap {
        const char* name;
        std::uint32_t count;
        PhysGeomInfo* geoms;
        PhysMass mass;
        Bounds bounds;
    };

    struct XModelAngle {
        std::int16_t x;
        std::int16_t y;
        std::int16_t z;
        std::int16_t base;
    };

    struct XModelTagPos {
        float x;
        float y;
        float z;
    };

    struct XModel {
        const char* name;
        std::uint8_t num_bones;
        std::uint8_t num_root_bones;
        std::uint8_t numsurfs;
        std::uint8_t num_reactive_motion_parts;
        float scale;
        char unknown_10[4];
        std::uint32_t no_scale_part_bits[6];
        ScrString* bone_names;
        std::uint8_t* parent_list;
        XModelAngle* tag_angles;
        XModelTagPos* tag_positions;
        std::uint8_t* part_classification;
        DObjAnimMat* base_mat;
        ReactiveMotionModelPart* reactive_motion_parts;
        Material** material_handles;
        XModelLodInfo lod_info[6];
        char max_loaded_lod;
        char num_lods;
        char coll_lod;
        std::uint8_t flags;
        std::int32_t num_coll_surfs;
        XModelCollSurf* coll_surfs;
        std::int32_t contents;
        XBoneInfo* bone_info;
        float radius;
        Bounds bounds;
        std::uint16_t* inv_high_mip_radius;
        std::int32_t mem_usage;
        PhysPreset* phys_preset;
        PhysCollmap* phys_collmap;
        float quantization;
        float subdiv_radius;
    };

    enum class SoundChannel : std::uint32_t {
        physics,
        ambdist1,
        ambdist2,
        alarm,
        auto_,
        auto2,
        auto2d,
        autodog,
        explosiondist1,
        explosiondist2,
        explosiveimpact,
        element,
        element_int,
        element_ext,
        foley_plr_mvmt,
        foley_plr_weap,
        foley_npc_mvmt,
        foley_npc_weap,
        foley_dog_mvmt,
        element_lim,
        element2d,
        voice_dog_dist,
        bulletflesh1npc_npc,
        bulletflesh2npc_npc,
        bulletimpact,
        bulletflesh1npc,
        bulletflesh2npc,
        bulletflesh1,
        bulletflesh2,
        vehicle,
        vehiclelimited,
        menu,
        menulim1,
        menulim2,
        bulletwhizbyin,
        bulletwhizbyout,
        body,
        body2d,
        reload,
        reload2d,
        foley_plr_step,
        foley_plr_step_unres,
        foley_npc_step,
        foley_dog_step,
        item,
        weapon_drone,
        explosion1,
        explosion2,
        explosion3,
        explosion4,
        explosion5,
        effects1,
        effects2,
        effects3,
        effects2d1,
        effects2d2,
        norestrict,
        norestrict2d,
        aircraft,
        vehicle2d,
        weapon_dist,
        weapon_mid,
        weapon,
        weapon2d,
        nonshock,
        nonshock2,
        effects2dlim,
        voice_dog,
        music_emitter,
        voice_dog_attack,
        voice,
        local,
        local2,
        local3,
        ambient,
        plr_weap_fire_2d,
        plr_weap_mech_2d,
        hurt,
        player1,
        player2,
        music,
        musicnopause,
        mission,
        missionfx,
        announcer,
        shellshock,
        count,
    };

    struct SoundAliasFlagsPacked {
        std::uint32_t looping : 1;
        std::uint32_t is_master : 1;
        std::uint32_t is_slave : 1;
        std::uint32_t full_dry_level : 1;
        std::uint32_t no_wet_level : 1;
        std::uint32_t random_looping : 1;
        std::uint32_t spatialize : 1;
        std::uint32_t type : 2;
        SoundChannel channel : 7;
    };

    union SoundAliasFlags {
        SoundAliasFlagsPacked packed;
        std::uint32_t int_value;
    };

    enum class SndAliasType : std::uint8_t {
        unknown,
        loaded,
        streamed,
        primed,
        count,
    };

    enum class ERiffAudioFormat : std::int8_t {
        invalid,
        pcm,
        xma2,
        adpcm,
        xwma,
        mp3,
        wiiudsp,
        flac,
        count,
    };

    struct RiffAudioInfo {
        std::uint32_t sample_rate;
        std::uint32_t data_byte_count;
        std::uint32_t num_samples;
        std::uint32_t avg_bytes_per_sec;
        std::uint16_t channels;
        std::uint16_t num_bits;
        std::uint16_t block_align;
        char format;
    };

    struct XA2Sound {
        char* data;
        char* seek_table;
        RiffAudioInfo format;
        std::int32_t loaded_size;
        std::int32_t seek_table_size;
    };

    struct LoadedSound {
        const char* name;
        XA2Sound sound;
    };

    struct StreamFileNameRaw {
        const char* dir;
        const char* name;
    };

    struct StreamFileNamePacked {
        std::uint64_t offset;
        std::uint64_t length;
    };

    union StreamFileInfo {
        StreamFileNameRaw raw;
        StreamFileNamePacked packed;
    };

    struct StreamFileName {
        std::uint16_t is_localized;
        std::uint16_t file_index;
        StreamFileInfo info;
    };

    struct StreamedSound {
        StreamFileName filename;
        std::uint32_t total_msec;
    };

    struct PrimedSound {
        StreamFileName filename;
        LoadedSound* loaded_part;
        std::int32_t data_offset;
        std::int32_t total_size;
        std::uint32_t primed_crc;
    };

    union SoundFileRef {
        LoadedSound* load_snd;
        StreamedSound stream_snd;
        PrimedSound primed_snd;
    };

    struct SoundFile {
        std::uint8_t type;
        std::uint8_t exists;
        SoundFileRef u;
    };

    struct SndCurve {
        bool is_default;
        const char* name;
        std::uint16_t knot_count;
        float knots[16][2];
    };

    struct SpeakerLevels {
        std::int32_t speaker;
        std::int32_t num_levels;
        float levels[2];
    };

    struct ChannelMap {
        std::int32_t speaker_count;
        SpeakerLevels speakers[6];
    };

    struct SpeakerMap {
        bool is_default;
        const char* name;
        ChannelMap channel_maps[2][2];
    };

    struct OcclusionShape {
        bool is_default;
        const char* name;
        std::int32_t shape_kind;
        float inner_angle;
        float outer_angle;
        float occluded_volume;
    };

    struct DopplerPreset {
        const char* name;
        float speed_of_sound;
        float player_velocity_scale;
        float min_pitch;
        float max_pitch;
        float smoothing;
    };

    enum class SoundVolMod : std::int16_t {
        foley,
        wpnai,
        wpnplyr,
        hud,
        interface_,
        interface_music,
        music,
        music_emitter,
        ambience,
        ambience_dist,
        element,
        emitter,
        physics,
        bodyfall,
        foley_plr,
        foleymp_plr,
        foley_npc,
        foleymp_npc,
        foley_wpn_plr,
        foley_wpn_npc,
        footstep_plr,
        footstep_npc,
        footstepmp_plr,
        footstepmp_npc,
        melee_plr,
        melee_npc,
        chatteral,
        chatterax,
        reactional,
        reactionax,
        voiceover,
        voiceover_radio,
        voiceover_critical,
        voiceover_amb,
        destruct,
        explosion,
        explosion_grenade,
        explosion_flashbang,
        explosion_rocket,
        explosion_car,
        rex_emitters,
        impact,
        impact_plr,
        impact_npc,
        impactmp,
        impactmp_plr,
        impactmp_npc,
        whizby,
        whizbymp,
        vehicle_plr,
        vehicle_npc,
        vehicle_wpn_plr,
        vehicle_wpn_npc,
        vehicle,
        grenadebounce,
        grenadebouncemp,
        shellcasings,
        shellcasingsmp,
        wpn_plr,
        wpnmp_plr,
        wpn_npc,
        wpnmp_npc,
        wpn_projectile,
        wpnmp_projectile,
        na,
        max_,
        scripted1,
        scripted2,
        scripted3,
        scripted4,
        scripted5,
        fullvolume,
        perkmp_quiet,
        deathsdoor,
        default_,
        count,
    };

    struct SndAlias {
        const char* name;
        const char* subtitle;
        const char* secondary_alias_name;
        const char* chain_alias_name;
        const char* mixer_group;
        SoundFile* sound_file;
        std::int32_t sequence;
        float vol_min;
        float vol_max;
        std::int32_t vol_mod_index;
        float pitch_min;
        float pitch_max;
        float dist_min;
        float dist_max;
        float velocity_min;
        std::int32_t flags;
        std::uint8_t master_priority;
        float master_percentage;
        float slave_percentage;
        float probability;
        float lfe_percentage;
        float center_percentage;
        std::int32_t start_delay;
        SndCurve* volume_falloff_curve;
        SndCurve* lpf_curve;
        SndCurve* reverb_send_curve;
        float envelop_min;
        float envelop_max;
        float envelop_percentage;
        SpeakerMap* speaker_map;
        float wet_mix_override;
        OcclusionShape* occlusion_shape;
        std::uint8_t allow_doppler;
        DopplerPreset* doppler_preset;
    };

    struct SndAliasList {
        const char* name;
        SndAlias* head;
        std::int32_t count;
    };

    struct ComPrimaryLight {
        std::uint8_t type;
        std::uint8_t can_use_shadow_map;
        std::uint8_t exponent;
        std::uint8_t unused;
        float color[3];
        float dir[3];
        float up[3];
        float origin[3];
        float radius;
        float cos_half_fov_outer;
        float cos_half_fov_inner;
        float cos_half_fov_expanded;
        float rotation_limit;
        float translation_limit;
        float cuc_rotation_offset_rad;
        float cuc_rotation_speed_rad;
        float cuc_scroll_vector[2];
        float cuc_scale_vector[2];
        float cuc_trans_vector[2];
        const char* def_name;
    };

    struct ComPrimaryLightEnv {
        std::uint16_t primary_light_indices[4];
        std::uint8_t num_indices;
    };

    struct ComWorld {
        const char* name;
        std::int32_t is_in_use;
        std::uint32_t primary_light_count;
        ComPrimaryLight* primary_lights;
        std::uint32_t primary_light_env_count;
        ComPrimaryLightEnv* primary_light_envs;
    };

    struct GGlassPiece {
        std::uint16_t damage_taken;
        std::uint16_t collapse_time;
        std::int32_t last_state_change_time;
        std::uint8_t impact_dir;
        std::uint8_t impact_pos[2];
    };

    struct GGlassName {
        char* name_str;
        ScrString name;
        std::uint16_t piece_count;
        std::uint16_t* piece_indices;
    };

    struct GGlassData {
        GGlassPiece* glass_pieces;
        std::uint32_t piece_count;
        std::uint16_t damage_to_weaken;
        std::uint16_t damage_to_destroy;
        std::uint32_t glass_name_count;
        GGlassName* glass_names;
        std::uint8_t unknown_20[108];
    };

    struct GlassWorld {
        const char* name;
        GGlassData* g_glass_data;
    };

    struct TriggerModel {
        std::int32_t contents;
        std::uint16_t hull_count;
        std::uint16_t first_hull;
    };

    struct TriggerHull {
        Bounds bounds;
        std::int32_t contents;
        std::uint16_t slab_count;
        std::uint16_t first_slab;
    };

    struct TriggerSlab {
        float dir[3];
        float mid_point;
        float half_size;
    };

    struct MapTriggers {
        std::uint32_t count;
        TriggerModel* models;
        std::uint32_t hull_count;
        TriggerHull* hulls;
        std::uint32_t slab_count;
        TriggerSlab* slabs;
    };

    struct ClientTriggerAabbNode {
        Bounds bounds;
        std::uint16_t first_child;
        std::uint16_t child_count;
    };

    enum class ClientTriggerType : std::int32_t {
        none = 0x0,
        visionset = 0x1,
        audio = 0x2,
        blend_vision = 0x4,
        blend_audio = 0x8,
        blend_all = 0xC,
        npc = 0x10,
    };

    struct ClientTriggers {
        MapTriggers trigger;
        std::uint16_t num_client_trigger_nodes;
        ClientTriggerAabbNode* client_trigger_aabb_tree;
        std::uint32_t trigger_string_length;
        char* trigger_string;
        std::int16_t* vision_set_triggers;
        char* trigger_type;
        float (*origins)[3];
        float* script_delay;
        std::int16_t* audio_triggers;
        std::int16_t* blend_lookup;
        std::int16_t* npc_triggers;
    };

    struct ClientTriggerBlendNode {
        float point_a[3];
        float point_b[3];
        std::uint16_t trigger_a;
        std::uint16_t trigger_b;
    };

    struct ClientTriggerBlend {
        std::uint16_t num_client_trigger_blend_nodes;
        ClientTriggerBlendNode* blend_nodes;
    };

    struct SpawnPointEntityRecord {
        std::uint16_t index;
        ScrString name;
        ScrString target;
        ScrString script_noteworthy;
        float origin[3];
        float angles[3];
    };

    struct SpawnPointRecordList {
        std::uint16_t spawns_count;
        SpawnPointEntityRecord* spawns;
    };

    struct SplinePointEntityRecord {
        std::int32_t spline_id;
        std::int32_t spline_node_id;
        char* spline_node_label;
        float spline_node_tension;
        float origin[3];
        float corridor_dims[2];
        float tangent[3];
        float dist_to_next_node;
        float (*position_cubic)[3];
        float (*tangent_quadratic)[3];
    };

    struct SplinePointRecordList {
        std::uint16_t spline_point_count;
        float spline_length;
        SplinePointEntityRecord* spline_points;
    };

    struct SplineRecordList {
        std::uint16_t spline_count;
        SplinePointRecordList* splines;
    };

    struct MapEnts {
        const char* name;
        char* entity_string;
        std::int32_t num_entity_chars;
        MapTriggers trigger;
        ClientTriggers client_trigger;
        ClientTriggerBlend client_trigger_blend;
        SpawnPointRecordList spawn_list;
        SplineRecordList spline_list;
    };

    struct FxEffectDef;

    struct FxGlassDef {
        float half_thickness;
        float tex_vecs[2][2];
        GfxColor color;
        Material* material;
        Material* material_shattered;
        PhysPreset* phys_preset;
        FxEffectDef* piece_break_effect;
        FxEffectDef* shatter_effect;
        FxEffectDef* shatter_small_effect;
        FxEffectDef* crack_decal_effect;
        SndAliasList* damaged_sound;
        SndAliasList* destroyed_sound;
        SndAliasList* destroyed_quiet_sound;
        float inv_high_mip_radius;
        float shattered_inv_high_mip_radius;
        std::int32_t num_crack_rings;
        bool is_opaque;
    };

    struct FxSpatialFrame {
        float quat[4];
        float origin[3];
    };

    struct FxGlassPiecePlacement {
        FxSpatialFrame frame;
        float radius;
    };

    union FxGlassPiecePlace {
        FxGlassPiecePlacement placement;
        std::uint32_t next_free;
    };

    struct FxGlassPieceState {
        float tex_coord_origin[2];
        std::uint32_t support_mask;
        std::uint16_t init_index;
        std::uint16_t geo_data_start;
        std::uint16_t lighting_index;
        std::uint8_t def_index;
        std::uint8_t unknown_13[3];
        std::uint8_t vert_count;
        std::uint8_t hole_data_count;
        std::uint8_t crack_data_count;
        std::uint8_t fan_data_count;
        std::uint16_t flags;
        float area_x2;
    };

    struct FxGlassPieceDynamics {
        std::int32_t fall_time;
        std::int64_t phys_obj_id;
        std::int64_t phys_joint_id;
        float vel[3];
        float avel[3];
    };

    struct FxGlassVertex {
        std::int16_t x;
        std::int16_t y;
    };

    struct FxGlassHoleHeader {
        std::uint16_t unique_vert_count;
        std::uint8_t touch_vert;
        std::uint8_t unknown_3[1];
    };

    struct FxGlassCrackHeader {
        std::uint16_t unique_vert_count;
        std::uint8_t begin_vert_index;
        std::uint8_t end_vert_index;
    };

    union FxGlassGeometryData {
        FxGlassVertex vert;
        FxGlassHoleHeader hole;
        FxGlassCrackHeader crack;
        std::uint8_t as_bytes[4];
        std::int16_t anonymous[2];
    };

    struct FxGlassInitPieceState {
        FxSpatialFrame frame;
        float radius;
        float tex_coord_origin[2];
        std::uint32_t support_mask;
        float area_x2;
        std::uint16_t lighting_index;
        std::uint8_t def_index;
        std::uint8_t vert_count;
        std::uint8_t fan_data_count;
        std::uint8_t unknown_35[1];
    };

    struct FxGlassSystem {
        std::int32_t time;
        std::int32_t prev_time;
        std::uint32_t def_count;
        std::uint32_t piece_limit;
        std::uint32_t piece_word_count;
        std::uint32_t init_piece_count;
        std::uint32_t cell_count;
        std::uint32_t active_piece_count;
        std::uint32_t first_free_piece;
        std::uint32_t geo_data_limit;
        std::uint32_t geo_data_count;
        std::uint32_t init_geo_data_count;
        FxGlassDef* defs;
        FxGlassPiecePlace* piece_places;
        FxGlassPieceState* piece_states;
        FxGlassPieceDynamics* piece_dynamics;
        FxGlassGeometryData* geo_data;
        std::uint32_t* is_in_use;
        std::uint32_t* cell_bits;
        std::uint8_t* vis_data;
        float (*link_org)[3];
        float* half_thickness;
        std::uint16_t* lighting_handles;
        FxGlassInitPieceState* init_piece_states;
        FxGlassGeometryData* init_geo_data;
        bool need_to_compact_data;
        std::uint8_t init_count;
        float effect_chance_accum;
        std::int32_t last_piece_deletion_time;
    };

    struct FxWorld {
        const char* name;
        FxGlassSystem glass_sys;
    };

    struct GfxSky {
        std::int32_t sky_surf_count;
        std::int32_t* sky_start_surfs;
        GfxImage* sky_image;
        std::uint8_t sky_sampler_state;
    };

    struct GfxWorldDpvsPlanes {
        std::int32_t cell_count;
        Cplane* planes;
        std::uint16_t* nodes;
        std::uint32_t* scene_ent_cell_bits;
    };

    struct GfxCellTreeCount {
        std::int32_t aabb_tree_count;
    };

    struct GfxAabbTree {
        Bounds bounds;
        std::uint16_t child_count;
        std::uint16_t surface_count;
        std::uint32_t start_surf_index;
        std::uint16_t smodel_index_count;
        std::uint16_t* smodel_indexes;
        std::int32_t children_offset;
    };

    struct GfxCellTree {
        GfxAabbTree* aabb_tree;
    };

    struct GfxPortal;

    struct GfxPortalWritable {
        bool is_queued;
        bool is_ancestor;
        std::uint8_t recursion_depth;
        std::uint8_t hull_point_count;
        float (*hull_points)[2];
        GfxPortal* queued_parent;
    };

    struct DpvsPlane {
        float coeffs[4];
    };

    struct GfxPortal {
        GfxPortalWritable writable;
        DpvsPlane plane;
        float (*vertices)[3];
        std::uint16_t cell_index;
        std::uint16_t close_distance;
        std::uint8_t vertex_count;
        float hull_axis[2][3];
    };

    struct GfxCell {
        Bounds bounds;
        std::int32_t portal_count;
        GfxPortal* portals;
        std::uint8_t reflection_probe_count;
        std::uint8_t* reflection_probes;
        std::uint8_t reflection_probe_reference_count;
        std::uint8_t* reflection_probe_references;
    };

    struct GfxReflectionProbeVolumeData {
        float volume_planes[6][4];
    };

    struct GfxReflectionProbe {
        float origin[3];
        GfxReflectionProbeVolumeData* probe_volumes;
        std::uint32_t probe_volume_count;
    };

    struct GfxReflectionProbeReferenceOrigin {
        float origin[3];
    };

    struct GfxReflectionProbeReference {
        std::uint8_t index;
    };

    struct GfxLightmapArray {
        GfxImage* primary;
        GfxImage* secondary;
    };

    struct GfxWorldVertex {
        float xyz[3];
        float binormal_sign;
        GfxColor color;
        float tex_coord[2];
        float lmap_coord[2];
        PackedUnitVec normal;
        PackedUnitVec tangent;
    };

    struct GfxWorldVertexData {
        GfxWorldVertex* vertices;
        ID3D11Buffer* world_vb;
    };

    struct GfxWorldVertexLayerData {
        std::uint8_t* data;
        ID3D11Buffer* layer_vb;
    };

    struct GfxWorldDraw {
        std::uint32_t reflection_probe_count;
        GfxImage** reflection_probes;
        GfxReflectionProbe* reflection_probe_origins;
        GfxTexture* reflection_probe_textures;
        std::uint32_t reflection_probe_reference_count;
        GfxReflectionProbeReferenceOrigin* reflection_probe_reference_origins;
        GfxReflectionProbeReference* reflection_probe_references;
        std::int32_t lightmap_count;
        GfxLightmapArray* lightmaps;
        GfxTexture* lightmap_primary_textures;
        GfxTexture* lightmap_secondary_textures;
        GfxImage* lightmap_override_primary;
        GfxImage* lightmap_override_secondary;
        std::uint32_t tris_type;
        std::uint32_t vertex_count;
        GfxWorldVertexData vd;
        std::uint32_t vertex_layer_data_size;
        GfxWorldVertexLayerData vld;
        std::uint32_t index_count;
        std::uint16_t* indices;
        ID3D11Buffer* index_buffer;
    };

    struct GfxLightGridEntry {
        std::uint32_t colors_index;
        std::uint16_t primary_light_env_index;
        std::uint8_t unused;
        std::uint8_t needs_trace;
    };

    struct GfxLightGridColors {
        std::uint8_t rgb[56][3];
    };

    struct GfxLightGridColorsHDR {
        float rgb[56][3];
    };

    struct GfxLightGridTree {
        std::uint8_t max_depth;
        std::int32_t node_count;
        std::int32_t leaf_count;
        std::int32_t coord_min_grid_space[3];
        std::int32_t coord_max_grid_space[3];
        std::int32_t coord_half_size_grid_space[3];
        std::int32_t default_color_index_bit_count;
        std::int32_t default_light_index_bit_count;
        std::uint32_t* p_node_table;
        std::int32_t leaf_table_size;
        std::uint8_t* p_leaf_table;
    };

    struct GfxLightGrid {
        bool has_light_regions;
        bool use_sky_for_low_z;
        std::uint32_t last_sun_primary_light_index;
        std::uint16_t mins[3];
        std::uint16_t maxs[3];
        std::uint32_t row_axis;
        std::uint32_t col_axis;
        std::uint16_t* row_data_start;
        std::uint32_t raw_row_data_size;
        std::uint8_t* raw_row_data;
        std::uint32_t entry_count;
        GfxLightGridEntry* entries;
        std::uint32_t color_count;
        GfxLightGridColors* colors;
        std::uint32_t missing_grid_color_index;
        std::int32_t table_version;
        std::int32_t palette_version;
        char range_exponent8_bits_encoding;
        char range_exponent12_bits_encoding;
        char range_exponent16_bits_encoding;
        std::uint8_t stage_count;
        float* stage_lighting_contrast_gain;
        std::uint32_t palette_entry_count;
        std::int32_t* palette_entry_address;
        std::uint32_t palette_bitstream_size;
        std::uint8_t* palette_bitstream;
        GfxLightGridColorsHDR sky_light_grid_colors;
        GfxLightGridColorsHDR default_light_grid_colors;
        GfxLightGridTree tree;
    };

    struct GfxBrushModelWritable {
        Bounds bounds;
    };

    struct GfxBrushModel {
        GfxBrushModelWritable writable;
        Bounds bounds;
        float radius;
        std::uint32_t start_surf_index;
        std::uint16_t surface_count;
    };

    struct MaterialMemory {
        Material* material;
        std::int32_t memory;
    };

    struct Sunflare {
        bool has_valid_data;
        Material* sprite_material;
        Material* flare_material;
        float sprite_size;
        float flare_min_size;
        float flare_min_dot;
        float flare_max_size;
        float flare_max_dot;
        float flare_max_alpha;
        std::int32_t flare_fade_in_time;
        std::int32_t flare_fade_out_time;
        float blind_min_dot;
        float blind_max_dot;
        float blind_max_darken;
        std::int32_t blind_fade_in_time;
        std::int32_t blind_fade_out_time;
        float glare_min_dot;
        float glare_max_dot;
        float glare_max_lighten;
        std::int32_t glare_fade_in_time;
        std::int32_t glare_fade_out_time;
        float sun_fx_position[3];
    };

    struct XModelDrawInfo {
        std::uint8_t has_gfx_ent_index;
        std::uint8_t lod;
        std::uint16_t surf_id;
    };

    struct GfxSceneDynModel {
        XModelDrawInfo info;
        std::uint16_t dyn_ent_id;
    };

    struct BModelDrawInfo {
        std::uint16_t surf_id;
    };

    struct GfxSceneDynBrush {
        BModelDrawInfo info;
        std::uint16_t dyn_ent_id;
    };

    struct GfxShadowGeometry {
        std::uint16_t surface_count;
        std::uint16_t smodel_count;
        std::uint32_t* sorted_surf_index;
        std::uint16_t* smodel_index;
    };

    struct GfxLightRegionAxis {
        float dir[3];
        float mid_point;
        float half_size;
    };

    struct GfxLightRegionHull {
        float kdop_mid_point[9];
        float kdop_half_size[9];
        std::uint32_t axis_count;
        GfxLightRegionAxis* axis;
    };

    struct GfxLightRegion {
        std::uint32_t hull_count;
        GfxLightRegionHull* hulls;
    };

    struct GfxStaticModelInst {
        Bounds bounds;
        float lighting_origin[3];
    };

    struct SrfTriangles {
        std::uint32_t vertex_layer_data;
        std::uint32_t first_vertex;
        float max_edge_length;
        std::uint16_t vertex_count;
        std::uint16_t tri_count;
        std::uint32_t base_index;
    };

    struct GfxSurfaceLightingAndFlagsFields {
        std::uint8_t lightmap_index;
        std::uint8_t reflection_probe_index;
        std::uint16_t primary_light_env_index;
        std::uint8_t flags;
        std::uint8_t unused[3];
    };

    union GfxSurfaceLightingAndFlags {
        GfxSurfaceLightingAndFlagsFields fields;
        std::uint64_t packed;
    };

    struct GfxSurface {
        SrfTriangles tris;
        Material* material;
        GfxSurfaceLightingAndFlags laf;
    };

    struct GfxSurfaceBounds {
        Bounds bounds;
        std::uint16_t mip_radius;
        std::uint8_t inv_high_mip_radius[6];
        char unknown_20[3];
        std::uint8_t flags;
    };

    struct GfxPackedPlacement {
        float origin[3];
        float axis[3][3];
        float scale;
    };

    struct GfxStaticModelVertexLighting {
        std::uint8_t visibility[4];
        std::uint16_t ambient_color_float16[4];
        std::uint16_t highlight_color_float16[4];
    };

    struct GfxStaticModelVertexLightingInfo {
        GfxStaticModelVertexLighting* lighting_values;
        ID3D11Buffer* lighting_values_vb;
        ID3D11Buffer* lighting_values_sb;
        GfxSubdivCache cache;
        std::int32_t flags;
        std::uint32_t num_lighting_values;
    };

    struct GfxStaticModelLightmapInfo {
        float offset[2];
        float scale[2];
        std::int32_t lightmap_index;
    };

    enum class StaticModelFlag : std::int32_t {
        no_cast_shadow = 0x10,
        ground_lighting = 0x20,
        lightgrid_lighting = 0x40,
        vertexlit_lighting = 0x80,
        lightmap_lighting = 0x100,
        allow_fxmark = 0x200,
        reactivemotion = 0x400,
        animated_verts = 0x800,
    };

    struct GfxStaticModelDrawInst {
        GfxPackedPlacement placement;
        XModel* model;
        float ground_lighting[4];
        GfxStaticModelVertexLightingInfo vertex_lighting_info;
        GfxStaticModelLightmapInfo model_lightmap_info;
        std::uint16_t lighting_handle;
        std::uint16_t cull_dist;
        std::uint16_t flags;
        std::uint16_t static_model_id;
        std::uint16_t primary_light_env_index;
        std::uint8_t reflection_probe_index;
        std::uint8_t first_mtl_skin_index;
        std::uint8_t sun_shadow_flags;
    };

    struct GfxWorldDpvsStatic {
        std::uint32_t smodel_count;
        std::uint32_t static_surface_count;
        std::uint32_t lit_opaque_surfs_begin;
        std::uint32_t lit_opaque_surfs_end;
        std::uint32_t lit_decal_surfs_begin;
        std::uint32_t lit_decal_surfs_end;
        std::uint32_t lit_trans_surfs_begin;
        std::uint32_t lit_trans_surfs_end;
        std::uint32_t shadow_caster_surfs_begin;
        std::uint32_t shadow_caster_surfs_end;
        std::uint32_t emissive_surfs_begin;
        std::uint32_t emissive_surfs_end;
        std::uint32_t smodel_vis_data_count;
        std::uint32_t surface_vis_data_count;
        std::uint32_t* smodel_vis_data[3];
        std::uint32_t* surface_vis_data[3];
        std::uint32_t* unknown_68[3];
        std::uint32_t* unknown_80[3];
        std::uint32_t* lod_data;
        std::uint32_t* tessellation_cutoff_vis_data[3];
        std::uint32_t* sorted_surf_index;
        GfxStaticModelInst* smodel_insts;
        GfxSurface* surfaces;
        GfxSurfaceBounds* surfaces_bounds;
        GfxStaticModelDrawInst* smodel_draw_insts;
        GfxDrawSurf* surface_materials;
        std::uint32_t* surface_casts_sun_shadow;
        std::uint32_t sun_shadow_opt_count;
        std::uint32_t sun_surf_vis_data_count;
        std::uint32_t* surface_casts_sun_shadow_opt;
        char** constant_buffers_lit;
        char** constant_buffers_ambient;
        volatile std::int32_t usage_count;
    };

    struct GfxWorldDpvsDynamic {
        std::uint32_t dyn_ent_client_word_count[2];
        std::uint32_t dyn_ent_client_count[2];
        std::uint32_t* dyn_ent_cell_bits[2];
        std::uint8_t* dyn_ent_vis_data[2][3];
    };

    struct GfxHeroOnlyLight {
        std::uint8_t type;
        std::uint8_t unused[3];
        float color[3];
        float dir[3];
        float up[3];
        float origin[3];
        float radius;
        float cos_half_fov_outer;
        float cos_half_fov_inner;
        std::int32_t exponent;
    };

    using UmbraTomePtr = void*;

    enum class FogTypes : std::int8_t {
        normal = 0x1,
        dfog = 0x2,
    };

    struct GfxWorld {
        const char* name;
        const char* base_name;
        std::uint32_t bsp_version;
        std::int32_t plane_count;
        std::int32_t node_count;
        std::uint32_t surface_count;
        std::int32_t sky_count;
        GfxSky* skies;
        std::uint32_t last_sun_primary_light_index;
        std::uint32_t primary_light_count;
        std::uint32_t primary_light_env_count;
        std::uint32_t sort_key_lit_decal;
        std::uint32_t sort_key_effect_decal;
        std::uint32_t sort_key_top_decal;
        std::uint32_t sort_key_effect_auto;
        std::uint32_t sort_key_distortion;
        GfxWorldDpvsPlanes dpvs_planes;
        GfxCellTreeCount* aabb_tree_counts;
        GfxCellTree* aabb_trees;
        GfxCell* cells;
        GfxWorldDraw draw;
        GfxLightGrid light_grid;
        std::int32_t model_count;
        GfxBrushModel* models;
        Bounds bounds;
        std::uint32_t checksum;
        std::int32_t material_memory_count;
        MaterialMemory* material_memory;
        Sunflare sun;
        float outdoor_lookup_matrix[4][4];
        GfxImage* outdoor_image;
        std::uint32_t* cell_caster_bits;
        std::uint32_t* cell_has_sun_lit_surfs_bits;
        GfxSceneDynModel* scene_dyn_model;
        GfxSceneDynBrush* scene_dyn_brush;
        std::uint32_t* primary_light_entity_shadow_vis;
        std::uint32_t* primary_light_dyn_ent_shadow_vis[2];
        std::uint16_t* non_sun_primary_light_for_model_dyn_ent;
        GfxShadowGeometry* shadow_geom;
        GfxShadowGeometry* shadow_geom_optimized;
        GfxLightRegion* light_region;
        GfxWorldDpvsStatic dpvs;
        GfxWorldDpvsDynamic dpvs_dyn;
        std::uint32_t map_vtx_checksum;
        std::uint32_t hero_only_light_count;
        GfxHeroOnlyLight* hero_only_lights;
        std::uint8_t fog_types_allowed;
        std::uint32_t umbra_tome_size;
        char* umbra_tome_data;
        UmbraTomePtr umbra_tome_ptr;
    };

    enum class CSurfaceFlags : std::uint32_t {
        default_ = 0x0,
        bark = 0x100000,
        brick = 0x200000,
        carpet = 0x300000,
        cloth = 0x400000,
        concrete = 0x500000,
        dirt = 0x600000,
        flesh = 0x700000,
        foliage = 0x800000,
        glass = 0x900000,
        grass = 0xA00000,
        gravel = 0xB00000,
        ice = 0xC00000,
        metal = 0xD00000,
        metal_grate = 0xE00000,
        mud = 0xF00000,
        paper = 0x1000000,
        plaster = 0x1100000,
        rock = 0x1200000,
        sand = 0x1300000,
        snow = 0x1400000,
        water = 0x1500000,
        wood = 0x1600000,
        asphalt = 0x1700000,
        ceramic = 0x1800000,
        plastic = 0x1900000,
        rubber = 0x1A00000,
        fruit = 0x1B00000,
        paintedmetal = 0x1C00000,
        riotshield = 0x1D00000,
        slush = 0x1E00000,
        cushion = 0x400000,
        opaqueglass = 0x900000,
        clipmissile = 0x0,
        ai_nosight = 0x0,
        clipshot = 0x0,
        playerclip = 0x0,
        monsterclip = 0x0,
        aiclipallowdeath = 0x0,
        vehicleclip = 0x0,
        itemclip = 0x0,
        nodrop = 0x0,
        nonsolid = 0x4000,
        detail = 0x0,
        structural = 0x0,
        portal = 0x80000000,
        canshootclip = 0x0,
        origin = 0x0,
        sky = 0x4,
        nocastshadow = 0x40000,
        physicsgeom = 0x0,
        lightportal = 0x0,
        outdoorbounds = 0x0,
        slick = 0x2,
        noimpact = 0x10,
        nomarks = 0x20,
        nopenetrate = 0x100,
        ladder = 0x8,
        nodamage = 0x1,
        mantleon = 0x2000000,
        mantleover = 0x4000000,
        stairs = 0x200,
        soft = 0x1000,
        nosteps = 0x2000,
        nodraw = 0x80,
        nolightmap = 0x400,
        nodlight = 0x20000,
    };

    struct ClipMaterial {
        const char* name;
        std::int32_t surface_flags;
        std::int32_t contents;
    };

    struct CLeafBrushNodeLeaf {
        std::uint16_t* brushes;
    };

    struct CLeafBrushNodeChildren {
        float dist;
        float range;
        std::uint16_t child_offset[2];
    };

    union CLeafBrushNodeData {
        CLeafBrushNodeLeaf leaf;
        CLeafBrushNodeChildren children;
    };

    struct CLeafBrushNode {
        std::uint8_t axis;
        std::int16_t leaf_brush_count;
        std::int32_t contents;
        CLeafBrushNodeData data;
    };

    struct ClipInfo {
        std::int32_t plane_count;
        Cplane* planes;
        std::uint32_t num_materials;
        ClipMaterial* materials;
        std::uint32_t num_brush_sides;
        Cbrushside* brushsides;
        std::uint32_t num_brush_edges;
        Cbrushedge* brush_edges;
        std::uint32_t leafbrush_nodes_count;
        CLeafBrushNode* leafbrush_nodes;
        std::uint32_t num_leaf_brushes;
        std::uint16_t* leafbrushes;
        std::uint16_t num_brushes;
        Cbrush* brushes;
        Bounds* brush_bounds;
        std::int32_t* brush_contents;
    };

    struct CStaticModel {
        XModel* xmodel;
        float origin[3];
        float inv_scaled_axis[3][3];
        Bounds abs_bounds;
    };

    struct CNode {
        Cplane* plane;
        std::int16_t children[2];
    };

    struct CLeaf {
        std::uint16_t first_coll_aabb_index;
        std::uint16_t coll_aabb_count;
        std::int32_t brush_contents;
        std::int32_t terrain_contents;
        Bounds bounds;
        std::int32_t leaf_brush_node;
    };

    struct CollisionBorder {
        float dist_eq[3];
        float z_base;
        float z_slope;
        float start;
        float length;
    };

    struct CollisionPartition {
        std::uint8_t tri_count;
        std::uint8_t border_count;
        std::uint8_t first_vert_segment;
        std::int32_t first_tri;
        CollisionBorder* borders;
    };

    union CollisionAabbTreeIndex {
        std::int32_t first_child_index;
        std::int32_t partition_index;
    };

    struct CollisionAabbTree {
        float mid_point[3];
        std::uint16_t material_index;
        std::uint16_t child_count;
        float half_size[3];
        CollisionAabbTreeIndex u;
    };

    struct Cmodel {
        Bounds bounds;
        float radius;
        ClipInfo* info;
        CLeaf leaf;
    };

    struct Stage {
        const char* name;
        float origin[3];
        std::uint16_t trigger_index;
        std::uint8_t sun_primary_light_index;
    };

    struct SModelAabbNode {
        Bounds bounds;
        std::uint16_t first_child;
        std::uint16_t child_count;
    };

    enum class DynEntityType : int {
        invalid,
        clutter,
        destruct,
        hinge,
        scriptableinst,
        scriptablephysics,
        linked,
        linked_noshadow,
        count,
    };

    struct GfxPlacement {
        float quat[4];
        float origin[3];
    };

    struct DynEntityHingeDef {
        float axis_origin[3];
        float axis_dir[3];
        bool is_limited;
        float angle_min;
        float angle_max;
        float moment_of_inertia;
        float friction;
    };

    struct DynEntityLinkToDef {
        std::int32_t anchor_index;
        float origin_offset[3];
        float angle_offset[3];
    };

    struct DynEntityDef {
        DynEntityType type;
        GfxPlacement pose;
        XModel* base_model;
        std::uint16_t brush_model;
        std::uint16_t physics_brush_model;
        std::uint16_t scriptable_index;
        std::uint16_t health;
        FxEffectDef* destroy_fx;
        PhysPreset* phys_preset;
        DynEntityHingeDef* hinge;
        DynEntityLinkToDef* link_to;
        PhysMass mass;
        std::int32_t contents;
    };

    struct DynEntityPose {
        GfxPlacement pose;
        float radius;
    };

    struct Hinge {
        float angle;
        float quat[4];
        float angular_vel;
        float torque_accum;
        bool active;
        float auto_disable_time_left;
        DynEntityHingeDef* def;
        PhysPreset* phys_preset;
        float center_of_mass_rel_to_axis_origin_at_angle_zero[3];
    };

    struct DynEntityClient {
        std::int64_t phys_obj_id;
        std::uint16_t flags;
        std::uint16_t lighting_handle;
        std::uint16_t health;
        Hinge* hinge;
        XModel* active_model;
        std::int32_t contents;
    };

    struct DynEntityColl {
        std::uint16_t sector;
        std::uint16_t next_ent_in_sector;
        float link_mins[2];
        float link_maxs[2];
    };

    enum class ScriptableEventType : int {
        model,
        fx,
        sound,
        animation,
        explode,
        healthdrain,
        physicslaunch,
        lightsettings,
        sunlightsettings,
        shake,
        statechange,
        count,
    };

    struct ScriptableEventStateChangeDef {
        std::uint8_t target_index;
        std::uint8_t delay_stream_index;
        std::uint16_t delay_min;
        std::uint16_t delay_max;
    };

    struct ScriptableEventModelDef {
        XModel* model;
    };

    struct ScriptableEventFxDef {
        FxEffectDef* handle;
        ScrString tag_name;
        std::uint16_t loop_time;
        std::uint8_t loop_time_stream_index;
        bool tag_use_angles;
    };

    struct ScriptableEventSoundDef {
        SndAliasList* alias;
        bool looping;
    };

    struct ScriptableEventAnimationDef {
        const char* anim_name;
        bool override;
        bool stateful;
        std::uint8_t anim_entry_index;
        std::uint8_t anim_playback_stream_index;
        std::uint16_t time_offset_min;
        std::uint16_t time_offset_max;
        std::uint16_t playback_rate_min;
        std::uint16_t playback_rate_max;
        std::uint16_t blend_time;
    };

    struct ScriptableEventExplodeDef {
        std::uint16_t force_min;
        std::uint16_t force_max;
        std::uint16_t radius;
        std::uint16_t damage_min;
        std::uint16_t damage_max;
        bool ai_avoid;
    };

    struct ScriptableEventHealthDef {
        std::uint16_t amount;
        std::uint16_t interval;
        std::uint16_t bad_place_radius;
        std::uint8_t stream_index;
    };

    struct ScriptableEventPhysicsDef {
        XModel* model;
        std::uint8_t launch_dir_x;
        std::uint8_t launch_dir_y;
        std::uint8_t launch_dir_z;
        std::uint16_t expl_force_scale;
        std::uint16_t bullet_force_scale;
    };

    struct ScriptableEventLightSettingsDef {
        std::uint8_t color[4];
        std::uint8_t light_index_const_index;
        std::uint8_t trans_state_stream_index;
        std::uint8_t use_color;
        std::uint8_t use_state_transition_time;
        std::uint16_t intensity_scale_min;
        std::uint16_t intensity_scale_max;
        std::uint16_t radius_scale_min;
        std::uint16_t radius_scale_max;
        const char* noteworthy;
        std::uint16_t transition_time_min;
        std::uint16_t transition_time_max;
    };

    struct ScriptableEventSunlightSettingsDef {
        std::uint8_t color[4];
        std::uint8_t trans_state_stream_index;
        std::uint8_t flags;
        std::uint16_t intensity_scale_min;
        std::uint16_t intensity_scale_max;
        std::uint16_t pitch_min;
        std::uint16_t pitch_max;
        std::uint16_t heading_min;
        std::uint16_t heading_max;
        std::uint16_t transition_time_min;
        std::uint16_t transition_time_max;
    };

    struct ScriptableEventShakeDef {
        const char* rumble_name;
        std::uint16_t duration;
        std::uint16_t duration_fade_up;
        std::uint16_t duration_fade_down;
        std::uint16_t radius;
        std::uint16_t exponent;
        std::uint16_t scale_earthquake;
        std::uint8_t scale_pitch;
        std::uint8_t scale_yaw;
        std::uint8_t scale_roll;
        std::uint8_t frequency_pitch;
        std::uint8_t frequency_yaw;
        std::uint8_t frequency_roll;
        std::uint8_t flags;
    };

    union ScriptableEventDataUnion {
        ScriptableEventStateChangeDef state_change;
        ScriptableEventModelDef set_model;
        ScriptableEventFxDef play_fx;
        ScriptableEventSoundDef play_sound;
        ScriptableEventAnimationDef play_anim;
        ScriptableEventExplodeDef do_explosion;
        ScriptableEventHealthDef health_drain;
        ScriptableEventPhysicsDef physics_launch;
        ScriptableEventLightSettingsDef light_settings;
        ScriptableEventSunlightSettingsDef sunlight_settings;
        ScriptableEventShakeDef shake;
    };

    struct ScriptableEventDef {
        ScriptableEventType type;
        ScriptableEventDataUnion data;
    };

    struct ScriptableStateDef {
        ScrString name;
        ScrString tag_name;
        ScriptableEventDef* on_enter_events;
        std::uint8_t on_enter_event_count;
        std::uint8_t damage_flags;
        std::uint8_t damage_parent_transfer_rate;
        std::uint8_t damage_parent_receive_rate;
        std::uint16_t max_health;
    };

    enum class ScriptablePartFlags : std::uint8_t {
        server = 1 << 0,
        replicated = 1 << 1,
    };

    struct ScriptablePartDef {
        ScriptableStateDef* states;
        ScrString name;
        std::uint8_t state_count;
        ScriptablePartFlags flags;
        std::uint8_t event_stream_time_remain_index;
        std::uint8_t event_stream_next_change_time_index;
    };

    enum class ScriptableNotetrackType : int {
        fx,
        sound,
        count,
    };

    struct ScriptableNotetrackFxDef {
        FxEffectDef* handle;
        ScrString tag_name;
        bool use_angles;
    };

    struct ScriptableNotetrackSoundDef {
        SndAliasList* alias;
    };

    union ScriptableNotetrackDataUnion {
        ScriptableNotetrackFxDef play_fx;
        ScriptableNotetrackSoundDef play_sound;
    };

    struct ScriptableNotetrackDef {
        ScrString name;
        ScriptableNotetrackType type;
        ScriptableNotetrackDataUnion data;
    };

    enum class ScriptableType : int {
        general,
        character,
        count,
    };

    struct ScriptableDef {
        const char* name;
        XModel* base_model;
        const char* base_collision_brush;
        const char* destroyed_collision_brush;
        ScriptablePartDef* parts;
        ScriptableNotetrackDef* notetracks;
        ScriptableType type;
        std::uint8_t flags;
        std::uint8_t part_count;
        std::uint8_t server_instance_part_count;
        std::uint8_t server_controlled_part_count;
        std::uint8_t notetrack_count;
        std::uint8_t event_stream_size;
        std::uint8_t event_constants_size;
    };

    struct ScriptableInstancePartState {
        std::uint16_t cur_health;
        std::uint8_t last_executed_state_index;
        std::uint8_t state_index;
    };

    enum class ScriptableInstanceFlags : std::uint8_t {
        model_changed = 1 << 2,
    };

    struct ScriptableInstance {
        ScriptableDef* def;
        std::uint8_t* event_constants_buf;
        float origin[3];
        float angles[3];
        ScrString targetname;
        std::uint16_t pre_brush_model;
        std::uint16_t post_brush_model;
        ScriptableInstanceFlags flags;
        XModel* current_model;
        ScriptableInstancePartState* part_states;
        std::uint8_t* event_stream_buf;
        std::uint32_t current_part_bits[8];
        std::uint32_t damage_owner_ent_handle;
        std::uint16_t update_next_instance;
        std::uint16_t linked_object;
    };

    struct ScriptableAnimationEntry {
        const char* anim_name;
        std::uint64_t runtime_buf;
    };

    struct ScriptableMapEnts {
        std::uint32_t instance_state_size;
        std::uint32_t instance_count;
        std::uint32_t reserved_instance_count;
        ScriptableInstance* instances;
        std::uint32_t anim_entry_count;
        ScriptableAnimationEntry* anim_entries;
        std::uint32_t replicated_instance_count;
    };

    struct ClipMap {
        const char* name;
        std::int32_t is_in_use;
        ClipInfo info;
        ClipInfo* p_info;
        std::uint32_t num_static_models;
        CStaticModel* static_model_list;
        std::uint32_t num_nodes;
        CNode* nodes;
        std::uint32_t num_leafs;
        CLeaf* leafs;
        std::uint32_t vert_count;
        float (*verts)[3];
        std::int32_t tri_count;
        std::uint16_t* tri_indices;
        std::uint8_t* tri_edge_is_walkable;
        std::int32_t border_count;
        CollisionBorder* borders;
        std::int32_t partition_count;
        CollisionPartition* partitions;
        std::int32_t aabb_tree_count;
        CollisionAabbTree* aabb_trees;
        std::uint32_t num_sub_models;
        Cmodel* cmodels;
        MapEnts* map_ents;
        Stage* stages;
        std::uint8_t stage_count;
        MapTriggers stage_trigger;
        std::uint16_t smodel_node_count;
        SModelAabbNode* smodel_nodes;
        std::uint16_t dyn_ent_count[2];
        DynEntityDef* dyn_ent_def_list[2];
        DynEntityPose* dyn_ent_pose_list[2];
        DynEntityClient* dyn_ent_client_list[2];
        DynEntityColl* dyn_ent_coll_list[2];
        std::uint32_t dyn_ent_anchor_count;
        ScrString* dyn_ent_anchor_names;
        ScriptableMapEnts scriptable_map_ents;
        std::uint32_t checksum;
        char unknown_214[108];
    };

    struct Glyph {
        std::uint16_t letter;
        char x0;
        char y0;
        std::uint8_t dx;
        std::uint8_t pixel_width;
        std::uint8_t pixel_height;
        float s0;
        float t0;
        float s1;
        float t1;
    };

    struct Font {
        const char* name;
        std::int32_t pixel_height;
        std::int32_t glyph_count;
        Material* material;
        Material* glow_material;
        Glyph* glyphs;
    };

    struct LocalizeEntry {
        const char* value;
        const char* name;
    };

    enum class FxElemType : std::uint8_t {
        sprite_billboard,
        sprite_oriented,
        tail,
        trail,
        flare,
        particle_sim_animation,
        apex_turbulence,
        nvidia_hair,
        cloud,
        spark_cloud,
        spark_fountain,
        model,
        omni_light,
        spot_light,
        sound,
        decal,
        runner,
        vectorfield,
    };

    enum class FxElemLitType : std::uint8_t {
        none,
        lightgrid_spawn_single,
        lightgrid_frame_single,
        lightgrid_frame_sprite,
        lightgrid_frame_vertex,
        count,
    };

    enum class FxElemDefFlags : std::uint32_t {
        spawn_relative_to_effect = 0x2,
        spawn_frustum_cull = 0x4,
        runner_uses_rand_rot = 0x8,
        spawn_offset_none = 0x0,
        spawn_offset_sphere = 0x10,
        spawn_offset_cylinder = 0x20,
        spawn_offset_mask = 0x30,
        run_relative_to_world = 0x0,
        run_relative_to_spawn = 0x40,
        run_relative_to_effect = 0x80,
        run_relative_to_offset = 0xC0,
        run_relative_to_camera = 0x100,
        run_mask = 0x1C0,
        die_on_touch = 0x200,
        draw_past_fog = 0x400,
        draw_with_viewmodel = 0x800,
        block_sight = 0x1000,
        draw_in_thermal_view_only = 0x2000,
        trail_orient_by_velocity = 0x4000,
        emit_bolt = 0x80000000,
        emit_orient_by_elem = 0x8000,
        use_occlusion_query = 0x10000,
        nodraw_in_thermal_view = 0x20000,
        thermal_mask = 0x22000,
        spawn_impact_fx_with_surface_name = 0x40000,
        receive_dynamic_light = 0x80000,
        volumetric_trail = 0x100000,
        use_collision = 0x200000,
        use_vectorfields = 0x400000,
        no_surface_hdr_scalar = 0x800000,
        has_velocity_graph_local = 0x1000000,
        has_velocity_graph_world = 0x2000000,
        has_gravity = 0x4000000,
        use_model_physics = 0x8000000,
        nonuniform_scale = 0x10000000,
        cloud_shape_cube = 0x0,
        cloud_shape_sphere_large = 0x20000000,
        cloud_shape_sphere_medium = 0x40000000,
        cloud_shape_sphere_small = 0x60000000,
        cloud_shape_mask = 0x60000000,
        fountain_disable_collision = 0x80000000,
    };

    enum class FxElemDefExtraFlags : std::uint32_t {};

    struct FxFloatRange {
        float base;
        float amplitude;
    };

    struct FxSpawnDefLooping {
        std::int32_t interval_msec;
        std::int32_t count;
    };

    struct FxIntRange {
        std::int32_t base;
        std::int32_t amplitude;
    };

    struct FxSpawnDefOneShot {
        FxIntRange count;
    };

    union FxSpawnDef {
        FxSpawnDefLooping looping;
        FxSpawnDefOneShot one_shot;
    };

    struct FxElemAtlas {
        std::uint8_t behavior;
        std::uint8_t index;
        std::uint8_t fps;
        std::uint8_t loop_count;
        std::uint8_t col_index_bits;
        std::uint8_t row_index_bits;
        std::int16_t entry_count;
    };

    union FxEffectDefRef {
        FxEffectDef* handle;
        const char* name;
    };

    struct FxElemVec3Range {
        float base[3];
        float amplitude[3];
    };

    struct FxElemVelStateInFrame {
        FxElemVec3Range velocity;
        FxElemVec3Range total_delta;
    };

    struct FxElemVelStateSample {
        FxElemVelStateInFrame local;
        FxElemVelStateInFrame world;
    };

    struct FxElemVisualState {
        float color[4];
        float unlit_hdr_scale;
        float rotation_delta;
        float rotation_total;
        float size[2];
        float scale;
    };

    struct FxElemVisStateSample {
        FxElemVisualState base;
        FxElemVisualState amplitude;
    };

    struct FxParticleSimAnimationHeader {
        float playback_rate;
        float duration;
        std::uint32_t frame_count;
        float min_x;
        float min_y;
        float min_z;
        float bounds_x_delta;
        float bounds_y_delta;
        float bounds_z_delta;
        float max_width;
        float max_height;
        std::uint32_t color_table_size;
        std::uint32_t particle_data_count;
        bool eval_vis_state_per_particle;
        bool sort_particles_at_runtime;
    };

    struct FxParticleSimAnimationParticleData {
        std::uint16_t x_normalized_pos;
        std::uint16_t y_normalized_pos;
        std::uint16_t z_normalized_pos;
        std::uint16_t x_normalized_width;
        std::uint16_t y_normalized_height;
        std::uint16_t orientation;
        std::uint16_t lifetime;
        std::uint16_t particle_id;
        std::uint16_t x_normalized_pos_next_frame;
        std::uint16_t y_normalized_pos_next_frame;
        std::uint16_t z_normalized_pos_next_frame;
        std::uint16_t x_normalized_width_next_frame;
        std::uint16_t y_normalized_height_next_frame;
        std::int16_t orientation_delta;
        std::uint16_t color_table_index;
        std::uint16_t next_color_table_index;
    };

    struct FxParticleSimAnimationFrame {
        std::uint32_t particle_data_offset;
        std::uint32_t num_active_particles;
    };

    struct FxParticleSimAnimation {
        const char* name;
        Material* material;
        FxParticleSimAnimationHeader header;
        FxParticleSimAnimationParticleData* particle_data;
        FxParticleSimAnimationFrame* frames;
        GfxColorFloat* color_table;
    };

    union FxElemVisuals {
        const void* anonymous;
        Material* material;
        XModel* model;
        FxEffectDefRef effect_def;
        const char* sound_name;
        const char* vector_field_name;
        GfxLightDef* light_def;
        FxParticleSimAnimation* particle_sim_animation;
    };

    struct FxElemMarkVisuals {
        Material* materials[3];
    };

    union FxElemDefVisuals {
        FxElemMarkVisuals* mark_array;
        FxElemVisuals* array;
        FxElemVisuals instance;
    };

    struct FxTrailVertex {
        float pos[2];
        float normal[2];
        float tex_coord[2];
    };

    struct FxTrailDef {
        std::int32_t scroll_time_msec;
        std::int32_t repeat_dist;
        float inv_split_dist;
        float inv_split_arc_dist;
        float inv_split_time;
        std::int32_t vert_count;
        FxTrailVertex* verts;
        std::int32_t ind_count;
        std::uint16_t* inds;
    };

    struct FxSparkFountainDef {
        float gravity;
        float bounce_frac;
        float bounce_rand;
        float spark_spacing;
        float spark_length;
        std::int32_t spark_count;
        float loop_time;
        float vel_min;
        float vel_max;
        float vel_cone_frac;
        float rest_speed;
        float boost_time;
        float boost_factor;
    };

    struct FxSpotLightDef {
        float fov_inner_fraction;
        float start_radius;
        float end_radius;
        float brightness;
        float max_length;
        std::int32_t exponent;
    };

    struct FxFlareDef {
        float position;
        std::int32_t angular_rot_count;
        std::int32_t flags;
        FxFloatRange depth_scale_range;
        FxFloatRange depth_scale_value;
        FxFloatRange radial_rot;
        FxFloatRange radial_scale_x;
        FxFloatRange radial_scale_y;
        float dir[3];
        std::int32_t intensity_x_interval_count;
        std::int32_t intensity_y_interval_count;
        std::int32_t src_cos_intensity_interval_count;
        std::int32_t src_cos_scale_interval_count;
        float* intensity_x;
        float* intensity_y;
        float* src_cos_intensity;
        float* src_cos_scale;
    };

    union FxElemExtendedDefPtr {
        FxTrailDef* trail_def;
        FxSparkFountainDef* spark_fountain_def;
        FxSpotLightDef* spot_light_def;
        FxFlareDef* flare_def;
        char* unknown_0;
    };

    struct FxElemDef {
        FxElemDefFlags flags;
        std::int32_t flags2;
        FxSpawnDef spawn;
        FxFloatRange spawn_range;
        FxFloatRange fade_in_range;
        FxFloatRange fade_out_range;
        float spawn_frustum_cull_radius;
        FxIntRange spawn_delay_msec;
        FxIntRange life_span_msec;
        FxFloatRange spawn_origin[3];
        FxFloatRange spawn_offset_radius;
        FxFloatRange spawn_offset_height;
        FxFloatRange spawn_angles[3];
        FxFloatRange angular_velocity[3];
        FxFloatRange initial_rotation;
        FxFloatRange gravity;
        FxFloatRange reflection_factor;
        FxElemAtlas atlas;
        FxElemType elem_type;
        FxElemLitType elem_lit_type;
        std::uint8_t visual_count;
        std::uint8_t vel_interval_count;
        std::uint8_t vis_state_interval_count;
        FxElemVelStateSample* vel_samples;
        FxElemVisStateSample* vis_samples;
        FxElemDefVisuals visuals;
        Bounds coll_bounds;
        FxEffectDefRef effect_on_impact;
        FxEffectDefRef effect_on_death;
        FxEffectDefRef effect_emitted;
        FxFloatRange emit_dist;
        FxFloatRange emit_dist_variance;
        FxElemExtendedDefPtr extended;
        std::uint8_t sort_order;
        std::uint8_t lighting_frac;
        std::uint8_t use_item_clip;
        std::uint8_t fade_info;
        std::int32_t random_seed;
        float lit_max_color_change_per_sec;
        float unlit_hdr_scalar;
        float lit_hdr_scalar;
        float lit_unlit_blend_factor;
    };

    struct FxEffectDef {
        const char* name;
        std::int32_t flags;
        std::int32_t total_size;
        std::int32_t msec_looping_life;
        std::int32_t elem_def_count_looping;
        std::int32_t elem_def_count_one_shot;
        std::int32_t elem_def_count_emission;
        float elem_max_radius;
        float occlusion_query_depth_bias;
        std::int32_t occlusion_query_fade_in;
        std::int32_t occlusion_query_fade_out;
        FxFloatRange occlusion_query_scale_range;
        FxElemDef* elem_defs;
    };

    enum class WeaponIconRatioType : std::int32_t {
        ratio_1to1,
        ratio_2to1,
        ratio_4to1,
    };

    enum class AmmoCounterClipType : std::int32_t {
        none,
        magazine,
        short_magazine,
        shotgun,
        rocket,
        belt_fed,
        alt_weapon,
    };

    enum class ImpactType : std::int32_t {
        none,
        bullet_small,
        bullet_large,
        bullet_ap,
        bullet_explode,
        shotgun,
        shotgun_explode,
        grenade_bounce,
        grenade_explode,
        rocket_explode,
        projectile_dud,
    };

    enum class PlayerAnimType : std::int32_t {
        none,
        other,
        pistol,
        smg,
        autorifle,
        mg,
        sniper,
        rocket_launcher,
        explosive,
        grenade,
        turret,
        c4,
        m203,
        hold,
        briefcase,
        riot_shield,
        laptop,
        throwing_knife,
        mortar,
        juggernaut_maniac,
        claymore,
        minigun,
        drill,
        dog_whistle,
        smg_bullpup,
        autorifle_bullpup,
        sniper_bullpup,
        killstreak_trigger,
        trophy_system,
    };

    enum class WeapType : std::int32_t {
        none,
        bullet,
        grenade,
        projectile,
        riot_shield,
    };

    enum class WeapClass : std::int32_t {
        rifle,
        sniper,
        mg,
        smg,
        shotgun,
        pistol,
        grenade,
        rocket_launcher,
        turret,
        throwing_knife,
        non_player,
        item,
    };

    enum class PenetrateType : std::int32_t {
        none,
        small_,
        medium,
        large,
    };

    enum class WeapInventoryType : std::int32_t {
        primary,
        offhand,
        item,
        alt_mode,
        exclusive,
        scavenger,
    };

    enum class WeapFireType : std::int32_t {
        full_auto,
        single_shot,
        burst_2,
        burst_3,
        burst_4,
        double_barrel,
    };

    enum class OffhandClass : std::int32_t {
        none,
        frag_grenade,
        smoke_grenade,
        flash_grenade,
        throwing_knife,
        other,
    };

    enum class WeapStance : std::int32_t {
        stand,
        duck,
        prone,
    };

    enum class ActiveReticleType : std::int32_t {
        none,
        pip_on_a_stick,
        bouncing_diamond,
    };

    enum class WeapOverlayReticle : std::int32_t {
        none,
        crosshair,
    };

    enum class WeapOverlayInterface : std::int32_t {
        none,
        javelin,
        turret_scope,
    };

    enum class WeapProjExplosion : std::int32_t {
        grenade,
        rocket,
        flashbang,
        none,
        dud,
        smoke,
        heavy,
    };

    enum class WeapStickinessType : std::int32_t {
        none,
        all,
        all_orient,
        ground,
        ground_with_yaw,
        knife,
    };

    enum class GuidedMissileType : std::int32_t {
        none,
        sidewinder,
        hellfire,
        javelin,
    };

    struct StateTimers {
        std::int32_t i_fire_delay;
        std::int32_t i_melee_delay;
        std::int32_t melee_charge_delay;
        std::int32_t i_detonate_delay;
        std::int32_t i_rechamber_time;
        std::int32_t rechamber_time_one_handed;
        std::int32_t i_rechamber_bolt_time;
        std::int32_t i_hold_fire_time;
        std::int32_t i_hold_prime_time;
        std::int32_t i_detonate_time;
        std::int32_t i_melee_time;
        std::int32_t melee_charge_time;
        std::int32_t i_reload_time;
        std::int32_t reload_show_rocket_time;
        std::int32_t i_reload_empty_time;
        std::int32_t i_reload_add_time;
        std::int32_t i_reload_empty_add_time;
        std::int32_t i_reload_start_time;
        std::int32_t i_reload_start_add_time;
        std::int32_t i_reload_end_time;
        std::int32_t i_drop_time;
        std::int32_t i_raise_time;
        std::int32_t i_alt_drop_time;
        std::int32_t quick_drop_time;
        std::int32_t quick_raise_time;
        std::int32_t i_breach_raise_time;
        std::int32_t i_empty_raise_time;
        std::int32_t i_empty_drop_time;
        std::int32_t sprint_in_time;
        std::int32_t sprint_loop_time;
        std::int32_t sprint_out_time;
        std::int32_t stunned_time_begin;
        std::int32_t stunned_time_loop;
        std::int32_t stunned_time_end;
        std::int32_t night_vision_wear_time;
        std::int32_t night_vision_wear_time_fade_out_end;
        std::int32_t night_vision_wear_time_power_up;
        std::int32_t night_vision_remove_time;
        std::int32_t night_vision_remove_time_power_down;
        std::int32_t night_vision_remove_time_fade_in_start;
        std::int32_t fuse_time;
        std::int32_t ai_fuse_time;
        std::int32_t prime_time;
        bool b_hold_full_prime;
        std::int32_t blast_front_time;
        std::int32_t blast_right_time;
        std::int32_t blast_back_time;
        std::int32_t blast_left_time;
        std::int32_t slide_in_time;
        std::int32_t slide_loop_time;
        std::int32_t slide_out_time;
    };

    struct ADSOverlay {
        Material* shader;
        Material* shader_low_res;
        Material* shader_emp;
        Material* shader_emp_low_res;
        WeapOverlayReticle reticle;
        float width;
        float height;
        float width_splitscreen;
        float height_splitscreen;
    };

    struct TracerDef {
        const char* name;
        Material* material;
        std::uint32_t draw_interval;
        float speed;
        float beam_length;
        float beam_width;
        float screw_radius;
        float screw_dist;
        float colors[5][4];
    };

    struct AddonMapEnts {
        const char* name;
        char* entity_string;
        std::int32_t num_entity_chars;
        MapTriggers trigger;
        ClipInfo* info;
        std::uint32_t num_sub_models;
        Cmodel* cmodels;
        GfxBrushModel* models;
    };

    enum class WeapAltModels : int {
        model0,
        model1,
        model2,
        model3,
        model4,
        model5,
        model6,
        model7,
        model8,
        model9,
        model10,
        model11,
        model12,
        model13,
        model14,
        model15,
        model16,
        model17,
        model18,
        model19,
        model20,
        model21,
        model22,
        model23,
        model24,
        model25,
        model26,
        model27,
        model28,
        model29,
        model30,
        model31,
        model32,
        model33,
        model34,
        model35,
        model36,
        model37,
        model38,
        model39,
        model40,
        model41,
        model42,
        model43,
        model44,
        model45,
        model46,
        model47,
        model48,
        model49,
        model50,
        model51,
        model52,
        model53,
        model54,
        model55,
        model56,
        model57,
        model58,
        model59,
        model60,
        model61,
        model62,
        model63,
        num_weap_altmodels,
    };

    struct WeaponDef {
        const char* sz_overlay_name;
        [[=Extent{64uz}]] XModel** gun_x_model;
        XModel* hand_x_model;
        XModel* camo_world_model;
        XModel* camo_view_model;
        Material* camo_world_model_material_override;
        Material* camo_view_model_material_override;
        Material** camo_material_target;
        XAnimParts** sz_x_anims_right_handed;
        XAnimParts** sz_x_anims_left_handed;
        const char* sz_mode_name;
        ScrString* notetrack_sound_map_keys;
        ScrString* notetrack_sound_map_values;
        ScrString* notetrack_rumble_map_keys;
        ScrString* notetrack_rumble_map_values;
        ScrString* notetrack_fx_map_keys;
        FxEffectDef** notetrack_fx_map_values;
        ScrString* notetrack_fx_map_tag_values;
        PlayerAnimType player_anim_type;
        WeapType weap_type;
        WeapClass weap_class;
        PenetrateType penetrate_type;
        WeapInventoryType inventory_type;
        WeapFireType fire_type;
        float burst_fire_cooldown;
        OffhandClass offhand_class;
        WeapStance stance;
        std::uint8_t rattle_sound_type;
        FxEffectDef* view_flash_effect;
        FxEffectDef* world_flash_effect;
        FxEffectDef* view_flash_ads_effect;
        SndAliasList* pickup_sound;
        SndAliasList* pickup_sound_player;
        SndAliasList* ammo_pickup_sound;
        SndAliasList* ammo_pickup_sound_player;
        SndAliasList* projectile_sound;
        SndAliasList* pullback_sound;
        SndAliasList* pullback_sound_player;
        SndAliasList* fire_sound;
        SndAliasList* fire_sound_player;
        SndAliasList* fire_sound_player_akimbo;
        SndAliasList* fire_loop_sound;
        SndAliasList* fire_loop_sound_player;
        SndAliasList* fire_stop_sound;
        SndAliasList* fire_stop_sound_player;
        SndAliasList* fire_last_sound;
        SndAliasList* fire_last_sound_player;
        SndAliasList* empty_fire_sound;
        SndAliasList* empty_fire_sound_player;
        SndAliasList* melee_swipe_sound;
        SndAliasList* melee_swipe_sound_player;
        SndAliasList* melee_hit_sound;
        SndAliasList* melee_miss_sound;
        SndAliasList* rechamber_sound;
        SndAliasList* rechamber_sound_player;
        SndAliasList* reload_sound;
        SndAliasList* reload_sound_player;
        SndAliasList* reload_empty_sound;
        SndAliasList* reload_empty_sound_player;
        SndAliasList* reload_start_sound;
        SndAliasList* reload_start_sound_player;
        SndAliasList* reload_end_sound;
        SndAliasList* reload_end_sound_player;
        SndAliasList* detonate_sound;
        SndAliasList* detonate_sound_player;
        SndAliasList* night_vision_wear_sound;
        SndAliasList* night_vision_wear_sound_player;
        SndAliasList* night_vision_remove_sound;
        SndAliasList* night_vision_remove_sound_player;
        SndAliasList* alt_switch_sound;
        SndAliasList* alt_switch_sound_player;
        SndAliasList* raise_sound;
        SndAliasList* raise_sound_player;
        SndAliasList* first_raise_sound;
        SndAliasList* first_raise_sound_player;
        SndAliasList* putaway_sound;
        SndAliasList* putaway_sound_player;
        SndAliasList* scan_sound;
        SndAliasList* change_variable_zoom_sound;
        SndAliasList** bounce_sound;
        SndAliasList** rolling_sound;
        FxEffectDef* view_shell_eject_effect;
        FxEffectDef* world_shell_eject_effect;
        FxEffectDef* view_last_shot_eject_effect;
        FxEffectDef* world_last_shot_eject_effect;
        FxEffectDef* view_mag_eject_effect;
        Material* reticle_center;
        Material* reticle_side;
        std::int32_t i_reticle_center_size;
        std::int32_t i_reticle_side_size;
        std::int32_t i_reticle_min_ofs;
        ActiveReticleType active_reticle_type;
        float v_stand_move[3];
        float v_stand_rot[3];
        float strafe_move[3];
        float strafe_rot[3];
        float v_ducked_ofs[3];
        float v_ducked_move[3];
        float v_ducked_rot[3];
        float v_prone_ofs[3];
        float v_prone_move[3];
        float v_prone_rot[3];
        float f_pos_move_rate;
        float f_pos_prone_move_rate;
        float f_stand_move_min_speed;
        float f_ducked_move_min_speed;
        float f_prone_move_min_speed;
        float f_pos_rot_rate;
        float f_pos_prone_rot_rate;
        float f_stand_rot_min_speed;
        float f_ducked_rot_min_speed;
        float f_prone_rot_min_speed;
        [[=Extent{64uz}]] XModel** world_model;
        XModel* world_clip_model;
        XModel* rocket_model;
        XModel* knife_model;
        XModel* world_knife_model;
        Material* hud_icon;
        WeaponIconRatioType hud_icon_ratio;
        Material* pickup_icon;
        WeaponIconRatioType pickup_icon_ratio;
        Material* ammo_counter_icon;
        WeaponIconRatioType ammo_counter_icon_ratio;
        AmmoCounterClipType ammo_counter_clip;
        std::int32_t i_start_ammo;
        const char* sz_ammo_name;
        std::int32_t i_ammo_index;
        const char* sz_clip_name;
        std::int32_t i_clip_index;
        std::int32_t i_max_ammo;
        std::int32_t shot_count;
        const char* sz_shared_ammo_cap_name;
        std::int32_t i_shared_ammo_cap_index;
        std::int32_t i_shared_ammo_cap;
        std::int32_t damage;
        std::int32_t player_damage;
        std::int32_t i_melee_damage;
        std::int32_t i_damage_type;
        StateTimers state_timers;
        StateTimers akimbo_state_timers;
        float auto_aim_range;
        float aim_assist_range;
        float aim_assist_range_ads;
        float aim_padding;
        float enemy_crosshair_range;
        float move_speed_scale;
        float ads_move_speed_scale;
        float sprint_duration_scale;
        float f_ads_zoom_in_frac;
        float f_ads_zoom_out_frac;
        ADSOverlay overlay;
        WeapOverlayInterface overlay_interface;
        float f_ads_bob_factor;
        float f_ads_view_bob_mult;
        float f_hip_spread_stand_min;
        float f_hip_spread_ducked_min;
        float f_hip_spread_prone_min;
        float hip_spread_stand_max;
        float hip_spread_ducked_max;
        float hip_spread_prone_max;
        float f_hip_spread_decay_rate;
        float f_hip_spread_fire_add;
        float f_hip_spread_turn_add;
        float f_hip_spread_move_add;
        float f_hip_spread_ducked_decay;
        float f_hip_spread_prone_decay;
        float f_hip_reticle_side_pos;
        float f_ads_idle_amount;
        float f_hip_idle_amount;
        float ads_idle_speed;
        float hip_idle_speed;
        float f_idle_crouch_factor;
        float f_idle_prone_factor;
        float f_gun_max_pitch;
        float f_gun_max_yaw;
        float ads_idle_lerp_start_time;
        float ads_idle_lerp_time;
        float sway_max_angle_steady_aim;
        float sway_max_angle;
        float sway_lerp_speed;
        float sway_pitch_scale;
        float sway_yaw_scale;
        float sway_horiz_scale;
        float sway_vert_scale;
        float sway_shell_shock_scale;
        float ads_sway_max_angle;
        float ads_sway_lerp_speed;
        float ads_sway_pitch_scale;
        float ads_sway_yaw_scale;
        float ads_sway_horiz_scale;
        float ads_sway_vert_scale;
        float ads_fire_rate_scale;
        float ads_damage_range_scale;
        float ads_fire_anim_frac;
        PhysCollmap* phys_collmap;
        float dual_wield_view_model_offset;
        float f_scope_drift_delay;
        float f_scope_drift_lerp_in_time;
        float f_scope_drift_steady_time;
        float f_scope_drift_lerp_out_time;
        float f_scope_drift_steady_factor;
        float f_scope_drift_unsteady_factor;
        WeaponIconRatioType kill_icon_ratio;
        std::int32_t i_reload_ammo_add;
        std::int32_t i_reload_start_add;
        std::int32_t ammo_drop_stock_min;
        std::int32_t ammo_drop_clip_percent_min;
        std::int32_t ammo_drop_clip_percent_max;
        std::int32_t i_explosion_radius;
        std::int32_t i_explosion_radius_min;
        std::int32_t i_explosion_inner_damage;
        std::int32_t i_explosion_outer_damage;
        float damage_cone_angle;
        float bullet_expl_dmg_mult;
        float bullet_expl_radius_mult;
        std::int32_t i_projectile_speed;
        std::int32_t i_projectile_speed_up;
        std::int32_t i_projectile_speed_forward;
        std::int32_t i_projectile_activate_dist;
        float proj_lifetime;
        float time_to_accelerate;
        float projectile_curvature;
        const char* projectile_name;
        XModel* projectile_model;
        WeapProjExplosion proj_explosion;
        FxEffectDef* proj_explosion_effect;
        FxEffectDef* proj_dud_effect;
        SndAliasList* proj_explosion_sound;
        SndAliasList* proj_dud_sound;
        WeapStickinessType stickiness;
        float low_ammo_warning_threshold;
        float ricochet_chance;
        bool riot_shield_enable_damage;
        std::int32_t riot_shield_health;
        float riot_shield_damage_mult;
        float* parallel_bounce;
        float* perpendicular_bounce;
        FxEffectDef* proj_trail_effect;
        FxEffectDef* proj_beacon_effect;
        float v_projectile_color[3];
        GuidedMissileType guided_missile_type;
        float max_steering_accel;
        std::int32_t proj_ignition_delay;
        FxEffectDef* proj_ignition_effect;
        SndAliasList* proj_ignition_sound;
        float f_ads_aim_pitch;
        float f_ads_crosshair_in_frac;
        float f_ads_crosshair_out_frac;
        bool ads_should_show_crosshair;
        std::int32_t ads_gun_kick_reduced_kick_bullets;
        float ads_gun_kick_reduced_kick_percent;
        float f_ads_gun_kick_pitch_min;
        float f_ads_gun_kick_pitch_max;
        float f_ads_gun_kick_yaw_min;
        float f_ads_gun_kick_yaw_max;
        float f_ads_gun_kick_mag_min;
        float f_ads_gun_kick_accel;
        float f_ads_gun_kick_speed_max;
        float f_ads_gun_kick_speed_decay;
        float f_ads_gun_kick_static_decay;
        float f_ads_view_kick_pitch_min;
        float f_ads_view_kick_pitch_max;
        float f_ads_view_kick_yaw_min;
        float f_ads_view_kick_yaw_max;
        float f_ads_view_kick_mag_min;
        float f_ads_view_scatter_min;
        float f_ads_view_scatter_max;
        float f_ads_spread;
        std::int32_t hip_gun_kick_reduced_kick_bullets;
        float hip_gun_kick_reduced_kick_percent;
        float f_hip_gun_kick_pitch_min;
        float f_hip_gun_kick_pitch_max;
        float f_hip_gun_kick_yaw_min;
        float f_hip_gun_kick_yaw_max;
        float f_hip_gun_kick_mag_min;
        float f_hip_gun_kick_accel;
        float f_hip_gun_kick_speed_max;
        float f_hip_gun_kick_speed_decay;
        float f_hip_gun_kick_static_decay;
        float f_hip_view_kick_pitch_min;
        float f_hip_view_kick_pitch_max;
        float f_hip_view_kick_yaw_min;
        float f_hip_view_kick_yaw_max;
        float f_hip_view_kick_mag_min;
        float f_hip_view_scatter_min;
        float f_hip_view_scatter_max;
        float fight_dist;
        float max_dist;
        const char* accuracy_graph_name[2];
        float (*original_accuracy_graph_knots[2])[2];
        std::uint16_t original_accuracy_graph_knot_count[2];
        std::int32_t i_position_reload_trans_time;
        float left_arc;
        float right_arc;
        float top_arc;
        float bottom_arc;
        float accuracy;
        float ai_spread;
        float player_spread;
        float min_turn_speed[2];
        float max_turn_speed[2];
        float pitch_convergence_time;
        float yaw_convergence_time;
        float suppress_time;
        float max_range;
        float f_anim_hor_rotate_inc;
        float f_player_position_dist;
        const char* sz_use_hint_string;
        const char* drop_hint_string;
        std::uint32_t i_use_hint_string_index;
        std::uint32_t drop_hint_string_index;
        float horiz_view_jitter;
        float vert_view_jitter;
        float scan_speed;
        float scan_accel;
        std::int32_t scan_pause_time;
        const char* sz_script;
        float f_oo_pos_anim_length[2];
        std::int32_t min_damage;
        std::int32_t min_player_damage;
        float f_max_damage_range;
        float f_min_damage_range;
        float destabilization_rate_time;
        float destabilization_curvature_max;
        std::int32_t destabilize_distance;
        float* location_damage_multipliers;
        const char* fire_rumble;
        const char* melee_impact_rumble;
        TracerDef* tracer_type;
        bool turret_ads_enabled;
        float turret_ads_time;
        float turret_fov;
        float turret_fov_ads;
        float turret_scope_zoom_rate;
        float turret_scope_zoom_min;
        float turret_scope_zoom_max;
        float turret_overheat_up_rate;
        float turret_overheat_down_rate;
        float turret_overheat_penalty;
        SndAliasList* turret_overheat_sound;
        FxEffectDef* turret_overheat_effect;
        const char* turret_barrel_spin_rumble;
        float turret_barrel_spin_speed;
        float turret_barrel_spin_up_time;
        float turret_barrel_spin_down_time;
        SndAliasList* turret_barrel_spin_max_snd;
        SndAliasList* turret_barrel_spin_up_snd[4];
        SndAliasList* turret_barrel_spin_down_snd[4];
        SndAliasList* missile_cone_sound_alias;
        SndAliasList* missile_cone_sound_alias_at_base;
        float missile_cone_sound_radius_at_top;
        float missile_cone_sound_radius_at_base;
        float missile_cone_sound_height;
        float missile_cone_sound_origin_offset;
        float missile_cone_sound_volumescale_at_core;
        float missile_cone_sound_volumescale_at_edge;
        float missile_cone_sound_volumescale_core_size;
        float missile_cone_sound_pitch_at_top;
        float missile_cone_sound_pitch_at_bottom;
        float missile_cone_sound_pitch_top_size;
        float missile_cone_sound_pitch_bottom_size;
        float missile_cone_sound_crossfade_top_size;
        float missile_cone_sound_crossfade_bottom_size;
        ScrString knife_attach_tag_override;
        bool knife_always_attached;
        bool melee_override_values;
        float aim_automelee_lerp;
        float aim_automelee_range;
        float aim_automelee_region_height;
        float aim_automelee_region_width;
        float player_melee_height;
        float player_melee_range;
        float player_melee_width;
        bool shared_ammo;
        bool lockon_supported;
        bool require_lockon_to_fire;
        bool is_airburst_weapon;
        bool big_explosion;
        bool no_ads_when_mag_empty;
        bool avoid_drop_cleanup;
        bool inherits_perks;
        bool crosshair_color_change;
        bool b_rifle_bullet;
        bool armor_piercing;
        bool b_bolt_action;
        bool aim_down_sight;
        bool can_hold_breath;
        bool melee_only;
        bool can_variable_zoom;
        bool b_rechamber_while_ads;
        bool b_bullet_explosive_damage;
        bool b_cook_off_hold;
        bool reticle_spin45;
        bool b_clip_only;
        bool no_ammo_pickup;
        bool ads_fire_only;
        bool cancel_auto_holster_when_empty;
        bool disable_switch_to_when_empty;
        bool suppress_ammo_reserve_display;
        bool laser_sight_during_nightvision;
        bool markable_viewmodel;
        bool no_dual_wield;
        bool flip_kill_icon;
        bool b_no_partial_reload;
        bool b_segmented_reload;
        bool b_multiple_reload;
        bool blocks_prone;
        bool silenced;
        bool is_rolling_grenade;
        bool proj_explosion_effect_force_normal_up;
        bool proj_explosion_effect_inherit_parent_direction;
        bool b_proj_impact_explode;
        bool b_proj_trajectory_events;
        bool b_proj_whiz_by_enabled;
        bool stick_to_players;
        bool stick_to_vehicles;
        bool stick_to_turrets;
        bool thrown_sideways;
        bool has_detonator;
        bool disable_firing;
        bool timed_detonation;
        bool rotate;
        bool hold_button_to_throw;
        bool freeze_movement_when_firing;
        bool thermal_scope;
        bool thermal_toggle;
        bool outline_enemies;
        bool alt_mode_same_weapon;
        bool turret_barrel_spin_enabled;
        bool missile_cone_sound_enabled;
        bool missile_cone_sound_pitchshift_enabled;
        bool missile_cone_sound_crossfade_enabled;
        bool offhand_hold_is_cancelable;
        bool do_not_allow_attachments_to_override_spread;
        bool use_fast_reload_anims;
        bool use_scope_drift;
        bool always_shatter_glass_on_impact;
        bool old_weapon;
        ScrString stow_tag;
        XModel* stow_offset_model;
    };

    enum class AttachmentType : std::int32_t {
        scope,
        under_barrel,
        other,
    };

    struct AttAmmoGeneral {
        PenetrateType penetrate_type;
        float penetrate_multiplier;
        ImpactType impact_type;
        WeapFireType fire_type;
        TracerDef* tracer_type;
        bool rifle_bullet;
        bool armor_piercing;
    };

    struct AttSight {
        bool aim_down_sight;
        bool ads_fire;
        bool rechamber_while_ads;
        bool no_ads_when_mag_empty;
        bool can_hold_breath;
        bool can_variable_zoom;
        bool hide_rail_with_this_scope;
        bool use_scope_drift;
        bool use_dual_fov;
    };

    struct AttReload {
        bool no_partial_reload;
        bool segmented_reload;
    };

    struct AttAddOns {
        bool motion_tracker;
        bool silenced;
        bool riot_shield;
    };

    struct AttGeneral {
        bool bolt_action;
        bool inherits_perks;
        bool reticle_spin45;
        float enemy_crosshair_range;
        Material* reticle_center;
        Material* reticle_side;
        std::int32_t reticle_center_size;
        std::int32_t reticle_side_size;
        float move_speed_scale;
        float ads_move_speed_scale;
    };

    struct AttAimAssist {
        float auto_aim_range;
        float aim_assist_range;
        float aim_assist_range_ads;
    };

    struct AttAmmunition {
        std::int32_t max_ammo;
        std::int32_t start_ammo;
        std::int32_t clip_size;
        std::int32_t shot_count;
        std::int32_t reload_ammo_add;
        std::int32_t reload_start_add;
    };

    struct AttDamage {
        std::int32_t damage;
        std::int32_t min_damage;
        std::int32_t melee_damage;
        float max_damage_range;
        float min_damage_range;
        std::int32_t player_damage;
        std::int32_t min_player_damage;
    };

    struct AttLocationDamage {
        float loc_none;
        float loc_helmet;
        float loc_head;
        float loc_neck;
        float loc_torso_upper;
        float loc_torso_lower;
        float loc_right_arm_upper;
        float loc_right_arm_lower;
        float loc_right_hand;
        float loc_left_arm_upper;
        float loc_left_arm_lower;
        float loc_left_hand;
        float loc_right_leg_upper;
        float loc_right_leg_lower;
        float loc_right_foot;
        float loc_left_leg_upper;
        float loc_left_leg_lower;
        float loc_left_foot;
        float loc_gun;
    };

    struct AttIdleSettings {
        float hip_idle_amount;
        float hip_idle_speed;
        float idle_crouch_factor;
        float idle_prone_factor;
        float ads_idle_lerp_start_time;
        float ads_idle_lerp_time;
    };

    struct AttADSSettings {
        float ads_spread;
        float ads_aim_pitch;
        float ads_trans_in_time;
        float ads_trans_out_time;
        std::int32_t ads_reload_trans_time;
        float ads_crosshair_in_frac;
        float ads_crosshair_out_frac;
        float ads_zoom_fov;
        float ads_zoom_in_frac;
        float ads_zoom_out_frac;
        float ads_fov_lerp_time;
        float ads_bob_factor;
        float ads_view_bob_mult;
        float ads_fire_rate_scale;
        float ads_damage_range_scale;
        float ads_fire_anim_frac;
    };

    struct AttScopeDriftSettings {
        float f_scope_drift_delay;
        float f_scope_drift_lerp_in_time;
        float f_scope_drift_steady_time;
        float f_scope_drift_lerp_out_time;
        float f_scope_drift_steady_factor;
        float f_scope_drift_unsteady_factor;
    };

    struct AttHipSpread {
        float hip_spread_stand_min;
        float hip_spread_ducked_min;
        float hip_spread_prone_min;
        float hip_spread_max;
        float hip_spread_ducked_max;
        float hip_spread_prone_max;
        float hip_spread_fire_add;
        float hip_spread_turn_add;
        float hip_spread_move_add;
        float hip_spread_decay_rate;
        float hip_spread_ducked_decay;
        float hip_spread_prone_decay;
    };

    struct AttGunKick {
        std::int32_t hip_gun_kick_reduced_kick_bullets;
        float hip_gun_kick_reduced_kick_percent;
        float hip_gun_kick_pitch_min;
        float hip_gun_kick_pitch_max;
        float hip_gun_kick_yaw_min;
        float hip_gun_kick_yaw_max;
        float hip_gun_kick_mag_min;
        float hip_gun_kick_accel;
        float hip_gun_kick_speed_max;
        float hip_gun_kick_speed_decay;
        float hip_gun_kick_static_decay;
        std::int32_t ads_gun_kick_reduced_kick_bullets;
        float ads_gun_kick_reduced_kick_percent;
        float ads_gun_kick_pitch_min;
        float ads_gun_kick_pitch_max;
        float ads_gun_kick_yaw_min;
        float ads_gun_kick_yaw_max;
        float ads_gun_kick_mag_min;
        float ads_gun_kick_accel;
        float ads_gun_kick_speed_max;
        float ads_gun_kick_speed_decay;
        float ads_gun_kick_static_decay;
    };

    struct AttViewKick {
        float hip_view_kick_pitch_min;
        float hip_view_kick_pitch_max;
        float hip_view_kick_yaw_min;
        float hip_view_kick_yaw_max;
        float hip_view_kick_mag_min;
        float hip_view_kick_center_speed;
        float ads_view_kick_pitch_min;
        float ads_view_kick_pitch_max;
        float ads_view_kick_yaw_min;
        float ads_view_kick_yaw_max;
        float ads_view_kick_mag_min;
        float ads_view_kick_center_speed;
    };

    struct AttADSOverlay {
        ADSOverlay overlay;
        bool hybrid_toggle;
        bool thermal_scope;
        bool thermal_toggle;
        bool outline_enemies;
    };

    struct AttUI {
        Material* dpad_icon;
        Material* ammo_counter_icon;
        WeaponIconRatioType dpad_icon_ratio;
        WeaponIconRatioType ammo_counter_icon_ratio;
        AmmoCounterClipType ammo_counter_clip;
    };

    struct AttRumbles {
        const char* fire_rumble;
        const char* melee_impact_rumble;
    };

    struct AttProjectile {
        std::int32_t explosion_radius;
        std::int32_t explosion_inner_damage;
        std::int32_t explosion_outer_damage;
        float damage_cone_angle;
        std::int32_t projectile_speed;
        std::int32_t projectile_speed_up;
        std::int32_t projectile_activate_dist;
        float projectile_lifetime;
        const char* projectile_name;
        XModel* projectile_model;
        WeapProjExplosion proj_explosion_type;
        FxEffectDef* proj_explosion_effect;
        bool proj_explosion_effect_force_normal_up;
        SndAliasList* proj_explosion_sound;
        FxEffectDef* proj_dud_effect;
        SndAliasList* proj_dud_sound;
        bool proj_impact_explode;
        float destabilization_rate_time;
        float destabilization_curvature_max;
        std::int32_t destabilize_distance;
        FxEffectDef* proj_trail_effect;
        std::int32_t proj_ignition_delay;
        FxEffectDef* proj_ignition_effect;
        SndAliasList* proj_ignition_sound;
    };

    struct WeaponAttachment {
        const char* name;
        const char* sz_display_name;
        AttachmentType type;
        WeapType weapon_type;
        WeapClass weap_class;
        [[=Extent{64uz}]] XModel** world_models;
        [[=Extent{64uz}]] XModel** view_models;
        [[=Extent{16uz}]] XModel** reticle_view_models;
        AttAmmoGeneral* ammo_general;
        AttSight* sight;
        AttReload* reload;
        AttAddOns* add_ons;
        AttGeneral* general;
        AttAimAssist* aim_assist;
        AttAmmunition* ammunition;
        AttDamage* damage;
        AttLocationDamage* location_damage;
        AttIdleSettings* idle_settings;
        AttADSSettings* ads_settings;
        AttADSSettings* ads_settings_main;
        AttScopeDriftSettings* scope_drift_settings;
        AttScopeDriftSettings* scope_drift_settings_main;
        AttHipSpread* hip_spread;
        AttGunKick* gun_kick;
        AttViewKick* view_kick;
        AttADSOverlay* ads_overlay;
        AttUI* ui;
        AttRumbles* rumbles;
        AttProjectile* projectile;
        float ammunition_scale;
        float damage_scale;
        float damage_scale_min;
        float state_timers_scale;
        float fire_timers_scale;
        float idle_settings_scale;
        float ads_settings_scale;
        float ads_settings_scale_main;
        float hip_spread_scale;
        float gun_kick_scale;
        float view_kick_scale;
        float view_center_scale;
        std::int32_t load_index;
        bool hide_iron_sights_with_this_attachment;
        bool share_ammo_with_alt;
    };

    struct AnimOverrideEntry {
        std::uint16_t attachment1;
        std::uint16_t attachment2;
        XAnimParts* override_anim;
        XAnimParts* altmode_anim;
        std::uint32_t anim_tree_type;
        std::int32_t anim_time;
        std::int32_t alt_time;
    };

    struct SoundOverrideEntry {
        std::uint16_t attachment1;
        std::uint16_t attachment2;
        SndAliasList* override_sound;
        SndAliasList* altmode_sound;
        std::uint32_t sound_type;
    };

    struct FXOverrideEntry {
        std::uint16_t attachment1;
        std::uint16_t attachment2;
        FxEffectDef* override_fx;
        FxEffectDef* altmode_fx;
        std::uint32_t fx_type;
    };

    struct ReloadStateTimerEntry {
        std::int32_t attachment;
        std::int32_t reload_add_time;
        std::int32_t reload_empty_add_time;
        std::int32_t reload_start_add_time;
    };

    struct NoteTrackToSoundEntry {
        std::int32_t attachment;
        ScrString* notetrack_sound_map_keys;
        ScrString* notetrack_sound_map_values;
    };

    enum class WeapAnimFiles : int {
        root = 0x0,
        idle = 0x1,
        empty_idle = 0x2,
        fire = 0x3,
        hold_fire = 0x4,
        lastshot = 0x5,
        rechamber = 0x6,
        grenade_prime = 0x7,
        grenade_prime_ready_to_throw = 0x8,
        melee_swipe = 0x9,
        melee_hit = 0xA,
        melee_fatal = 0xB,
        melee_miss = 0xC,
        melee_victim_crouching_hit = 0xD,
        melee_victim_crouching_fatal = 0xE,
        melee_victim_crouching_miss = 0xF,
        reload = 0x10,
        reload_empty = 0x11,
        reload_start = 0x12,
        reload_end = 0x13,
        fast_reload = 0x14,
        fast_reload_empty = 0x15,
        fast_reload_start = 0x16,
        fast_reload_end = 0x17,
        raise = 0x18,
        first_raise = 0x19,
        breach_raise = 0x1A,
        drop = 0x1B,
        alt_raise = 0x1C,
        alt_drop = 0x1D,
        alt_override = 0x1E,
        toggle_override = 0x1F,
        scope_toggle_on = 0x20,
        scope_toggle_off = 0x21,
        quick_raise = 0x22,
        quick_drop = 0x23,
        empty_raise = 0x24,
        empty_drop = 0x25,
        sprint_in = 0x26,
        sprint_in_cancel = 0x27,
        sprint_loop = 0x28,
        sprint_out = 0x29,
        stunned_start = 0x2A,
        stunned_loop = 0x2B,
        stunned_end = 0x2C,
        detonate = 0x2D,
        nightvision_wear = 0x2E,
        nightvision_remove = 0x2F,
        ads_fire = 0x30,
        ads_lastshot = 0x31,
        ads_rechamber = 0x32,
        blast_front = 0x33,
        blast_right = 0x34,
        blast_back = 0x35,
        blast_left = 0x36,
        slide_in = 0x37,
        slide_loop = 0x38,
        slide_out = 0x39,
        recoil_settle = 0x3A,
        swim_loop = 0x3B,
        mantle_up_64 = 0x3C,
        mantle_up_56 = 0x3D,
        mantle_up_48 = 0x3E,
        mantle_up_40 = 0x3F,
        mantle_up_32 = 0x40,
        mantle_up_24 = 0x41,
        mantle_up_16 = 0x42,
        mantle_over_64 = 0x43,
        mantle_over_56 = 0x44,
        mantle_over_48 = 0x45,
        mantle_over_40 = 0x46,
        mantle_over_32 = 0x47,
        mantle_over_24 = 0x48,
        mantle_over_16 = 0x49,
        reload_multiple_1 = 0x4A,
        reload_multiple_2 = 0x4B,
        reload_multiple_3 = 0x4C,
        reload_multiple_4 = 0x4D,
        reload_multiple_5 = 0x4E,
        reload_multiple_6 = 0x4F,
        reload_multiple_7 = 0x50,
        reload_multiple_8 = 0x51,
        reload_multiple_fast_1 = 0x52,
        reload_multiple_fast_2 = 0x53,
        reload_multiple_fast_3 = 0x54,
        reload_multiple_fast_4 = 0x55,
        reload_multiple_fast_5 = 0x56,
        reload_multiple_fast_6 = 0x57,
        reload_multiple_fast_7 = 0x58,
        reload_multiple_fast_8 = 0x59,
        ads_up = 0x5A,
        ads_down = 0x5B,
        recoil = 0x5C,
        weap_alt_anim_adjust = 0x5D,
        additive_ads_root = 0x5E,
        additive_ads_up = 0x5F,
        additive_drag_left_root = 0x60,
        additive_drag_left = 0x61,
        additive_drag_right_root = 0x62,
        additive_drag_right = 0x63,
        additive_drag_up_root = 0x64,
        additive_drag_up = 0x65,
        additive_drag_down_root = 0x66,
        additive_drag_down = 0x67,
        additive_swim_forward_root = 0x68,
        additive_swim_forward = 0x69,
        additive_swim_backward_root = 0x6A,
        additive_swim_backward = 0x6B,
        additive_jump_root = 0x6C,
        additive_jump = 0x6D,
        additive_jump_land_root = 0x6E,
        additive_jump_land = 0x6F,
        additive_walk_root = 0x70,
        additive_walk = 0x71,
        additive_crawl_in_root = 0x72,
        additive_crawl_in = 0x73,
        additive_crawl_loop_root = 0x74,
        additive_crawl_loop = 0x75,
        additive_crawl_loop_left_root = 0x76,
        additive_crawl_loop_left = 0x77,
        additive_crawl_loop_right_root = 0x78,
        additive_crawl_loop_right = 0x79,
        additive_prone_drop_root = 0x7A,
        additive_prone_drop = 0x7B,
    };

    struct WeaponCompleteDef {
        const char* name;
        WeaponDef* weap_def;
        const char* sz_display_name;
        ScrString* hide_tags;
        WeaponAttachment** scopes;
        WeaponAttachment** under_barrels;
        WeaponAttachment** others;
        XAnimParts** sz_x_anims;
        std::uint32_t num_anim_overrides;
        AnimOverrideEntry* anim_overrides;
        std::uint32_t num_sound_overrides;
        SoundOverrideEntry* sound_overrides;
        std::uint32_t num_fx_overrides;
        FXOverrideEntry* fx_overrides;
        std::uint32_t num_reload_state_timer_overrides;
        ReloadStateTimerEntry* reload_overrides;
        std::uint32_t num_notetrack_overrides;
        NoteTrackToSoundEntry* notetrack_overrides;
        float f_ads_zoom_fov;
        std::int32_t i_ads_trans_in_time;
        std::int32_t i_ads_trans_out_time;
        std::int32_t i_clip_size;
        ImpactType impact_type;
        std::int32_t i_fire_time;
        std::int32_t i_fire_time_akimbo;
        WeaponIconRatioType dpad_icon_ratio;
        float penetrate_multiplier;
        float f_ads_view_kick_center_speed;
        float f_hip_view_kick_center_speed;
        const char* sz_alt_weapon_name;
        std::int32_t alt_weapon;
        std::int32_t i_alt_raise_time;
        std::int32_t i_alt_raise_time_akimbo;
        Material* kill_icon;
        Material* dpad_icon;
        std::int32_t fire_anim_length;
        std::int32_t fire_anim_length_akimbo;
        std::int32_t i_first_raise_time;
        std::int32_t i_first_raise_time_akimbo;
        std::int32_t ammo_drop_stock_max;
        float ads_dof_start;
        float ads_dof_end;
        std::uint16_t accuracy_graph_knot_count[2];
        float (*accuracy_graph_knots[2])[2];
        bool motion_tracker;
        bool enhanced;
        bool dpad_icon_shows_ammo;
        const char* sz_adsr_base_setting;
    };

    struct RawFile {
        const char* name;
        std::int32_t compressed_len;
        std::int32_t len;
        const char* buffer;
    };

    struct LuaFile {
        const char* name;
        std::int32_t len;
        char stripping_type;
        const char* buffer;
    };

    struct ScriptFile {
        const char* name;
        std::int32_t compressed_len;
        std::int32_t len;
        std::int32_t bytecode_len;
        const char* buffer;
        std::uint8_t* bytecode;
    };

    struct StringTableCell {
        const char* string;
        std::int32_t hash;
    };

    struct StringTable {
        const char* name;
        std::int32_t column_count;
        std::int32_t row_count;
        StringTableCell* values;
    };

    struct StructuredDataEnumEntry {
        ScrString string;
        std::uint16_t index;
    };

    struct StructuredDataEnum {
        std::int32_t entry_count;
        std::int32_t reserved_entry_count;
        StructuredDataEnumEntry* entries;
    };

    enum class StructuredDataTypeCategory : std::int32_t {
        int_,
        byte,
        bool_,
        string,
        enum_,
        struct_,
        indexed_array,
        enum_array,
        float_,
        short_,
        count,
    };

    union StructuredDataTypeUnion {
        std::uint32_t string_data_length;
        std::int32_t enum_index;
        std::int32_t struct_index;
        std::int32_t indexed_array_index;
        std::int32_t enumed_array_index;
        std::int32_t index;
    };

    struct StructuredDataType {
        StructuredDataTypeCategory type;
        StructuredDataTypeUnion u;
    };

    enum class StructuredDataValidationType : std::int32_t {
        none,
        constant,
        increaseclamp,
        increasestrict,
        deltaclamp,
        deltastrict,
        xp,
        count,
    };

    struct StructuredDataStructProperty {
        ScrString name;
        StructuredDataType type;
        std::uint32_t offset;
        StructuredDataValidationType validation;
    };

    struct StructuredDataStruct {
        std::int32_t property_count;
        StructuredDataStructProperty* properties;
        std::int32_t size;
        std::uint32_t bit_offset;
    };

    struct StructuredDataIndexedArray {
        std::int32_t array_size;
        StructuredDataType element_type;
        std::uint32_t element_size;
    };

    struct StructuredDataEnumedArray {
        std::int32_t enum_index;
        StructuredDataType element_type;
        std::uint32_t element_size;
    };

    struct StructuredDataDef {
        std::int32_t version;
        std::uint32_t format_checksum;
        std::int32_t enum_count;
        StructuredDataEnum* enums;
        std::int32_t struct_count;
        StructuredDataStruct* structs;
        std::int32_t indexed_array_count;
        StructuredDataIndexedArray* indexed_arrays;
        std::int32_t enumed_array_count;
        StructuredDataEnumedArray* enumed_arrays;
        StructuredDataType root_type;
        std::uint32_t size;
    };

    struct StructuredDataDefSet {
        const char* name;
        std::uint32_t def_count;
        StructuredDataDef* defs;
    };

    enum class NetConstStringType : std::int32_t {
        xmodel = 0x0,
        material = 0x1,
        rumble = 0x2,
        vehicles = 0x3,
        fx = 0x4,
        locstring = 0x5,
        soundalias = 0x6,
        soundalias_looping = 0x7,
        shock = 0x8,
        scriptmenu = 0x9,
        client_tags = 0xA,
        headicon = 0xB,
        statusicon = 0xC,
        nameplate = 0xD,
        minimapicon = 0xE,
        locselmat = 0xF,
        weapon = 0x10,
        hintstring = 0x11,
        anim = 0x12,
        tags = 0x13,
        animclass = 0x14,
        lui = 0x15,
        asset_count = 0x16,
        codinfo_dvar = 0x16,
        network_dvar = 0x17,
        count = 0x18,
        none = 0x18,
    };

    enum class NetConstStringSource : std::int32_t {
        map = 0x0,
        pre_map = 0x1,
        common = 0x2,
        count = 0x3,
        none = 0x3,
    };

    struct NetConstStrings {
        const char* name;
        NetConstStringType string_type;
        NetConstStringSource source_type;
        std::uint32_t entry_count;
        const char** string_list;
    };

    enum class NodeType : std::int32_t {
        error = 0x0,
        pathnode = 0x1,
        cover_stand = 0x2,
        cover_crouch = 0x3,
        cover_crouch_window = 0x4,
        cover_prone = 0x5,
        cover_right = 0x6,
        cover_left = 0x7,
        cover_multi = 0x8,
        ambush = 0x9,
        exposed = 0xA,
        concealment_stand = 0xB,
        concealment_crouch = 0xC,
        concealment_prone = 0xD,
        door = 0xE,
        door_interior = 0xF,
        scripted = 0x10,
        negotiation_begin = 0x11,
        negotiation_end = 0x12,
        turret = 0x13,
        guard = 0x14,
        pathnode_3d = 0x15,
        cover_up_3d = 0x16,
        cover_right_3d = 0x17,
        cover_left_3d = 0x18,
        exposed_3d = 0x19,
        scripted_3d = 0x1A,
        negotiation_begin_3d = 0x1B,
        negotiation_end_3d = 0x1C,
        jump = 0x1D,
        jump_attack = 0x1E,
        numtypes = 0x1F,
        dontlink = 0x1F,
    };

    struct PathnodeYaworient {
        float f_local_angle;
        float local_forward[2];
    };

    union PathNodeOrientation {
        PathnodeYaworient yaw_orient;
        float angles[3];
    };

    enum class PathNodeErrorCode : std::int32_t {
        none,
        insolid,
        floating,
        nolink,
        duplicate,
        nostance,
        invaliddoor,
        noangles,
        badplacement,
        num_path_node_errors,
    };

    union PathNodeUseDistanceOrError {
        float min_use_dist_sq;
        PathNodeErrorCode error;
    };

    union PathNodeParentUnion {
        ScrString name;
        std::uint16_t index;
    };

    struct Pathlink {
        float f_dist;
        std::uint16_t node_num;
        std::uint8_t disconnect_count;
        std::uint8_t negotiation_link;
        std::uint8_t flags;
        std::uint8_t ub_bad_place_count[3];
    };

    struct PathnodeConstant {
        std::uint16_t type;
        std::uint32_t spawnflags;
        ScrString targetname;
        ScrString script_link_name;
        ScrString script_noteworthy;
        ScrString target;
        ScrString animscript;
        std::int32_t animscriptfunc;
        float v_local_origin[3];
        PathNodeOrientation orientation;
        PathNodeParentUnion parent;
        PathNodeUseDistanceOrError use_distance_or_error;
        std::int16_t w_overlap_node[2];
        std::uint16_t total_link_count;
        Pathlink* links;
    };

    struct SentientHandle {
        std::uint16_t number;
        std::uint16_t info_index;
    };

    struct PathnodeDynamic {
        SentientHandle p_owner;
        std::int32_t i_free_time;
        std::int32_t i_valid_time[3];
        std::int16_t w_link_count;
        std::int16_t w_overlap_count;
        std::int16_t turret_ent_number;
        std::uint8_t user_count;
        std::uint8_t has_bad_place_link;
        std::int32_t spread_used_time[2];
        std::int16_t flags;
        std::int16_t dangerous_count;
        std::int32_t recent_use_prox_time;
    };

    union PathNodeCostOrLink {
        float node_cost;
        std::int32_t link_index;
    };

    struct Pathnode;

    struct PathnodeTransient {
        std::int32_t i_search_frame;
        Pathnode* p_next_open;
        Pathnode* p_prev_open;
        Pathnode* p_parent;
        float f_cost;
        float f_heuristic;
        PathNodeCostOrLink cost_or_link;
    };

    struct Pathnode {
        PathnodeConstant constant;
        PathnodeDynamic dynamic;
        PathnodeTransient transient;
    };

    struct PathnodeTreeNodes {
        std::int32_t node_count;
        std::uint16_t* nodes;
    };

    struct PathnodeTree;

    union PathnodeTreeInfo {
        PathnodeTree* child[2];
        PathnodeTreeNodes s;
    };

    struct PathnodeTree {
        std::int32_t axis;
        float dist;
        PathnodeTreeInfo u;
    };

    struct PathDynamicNodeGroup {
        std::uint16_t parent_index;
        std::int32_t node_tree_count;
        PathnodeTree* node_tree;
    };

    struct PathData {
        const char* name;
        std::uint32_t node_count;
        Pathnode* nodes;
        bool parent_index_resolved;
        std::uint16_t version;
        std::int32_t vis_bytes;
        std::uint8_t* path_vis;
        std::int32_t node_tree_count;
        PathnodeTree* node_tree;
        std::int32_t dynamic_node_group_count;
        PathDynamicNodeGroup* dynamic_node_groups;
        std::int32_t exposure_bytes;
        std::uint8_t* path_exposure;
        std::int32_t no_peek_vis_bytes;
        std::uint8_t* path_no_peek_vis;
        std::int32_t zone_count;
        std::int32_t zones_bytes;
        std::uint8_t* path_zones;
        std::int32_t dyn_states_bytes;
        std::uint8_t* path_dyn_states;
    };

    enum class VehicleType : std::int32_t {
        wheels_4,
        tank,
        plane,
        boat,
        artillery,
        helicopter,
        snowmobile,
        submarine,
        ugv,
        type_count,
    };

    enum class VehicleAxleType : std::int32_t {
        front,
        rear,
        all,
        count,
    };

    struct VehiclePhysDef {
        std::int32_t physics_enabled;
        const char* phys_preset_name;
        PhysPreset* phys_preset;
        const char* accel_graph_name;
        VehicleAxleType steering_axle;
        VehicleAxleType power_axle;
        VehicleAxleType braking_axle;
        float top_speed;
        float reverse_speed;
        float max_velocity;
        float max_pitch;
        float max_roll;
        float suspension_travel_front;
        float suspension_travel_rear;
        float suspension_strength_front;
        float suspension_damping_front;
        float suspension_strength_rear;
        float suspension_damping_rear;
        float friction_braking;
        float friction_coasting;
        float friction_top_speed;
        float friction_side;
        float friction_side_rear;
        float velocity_dependent_slip;
        float roll_stability;
        float roll_resistance;
        float pitch_resistance;
        float yaw_resistance;
        float upright_strength_pitch;
        float upright_strength_roll;
        float target_air_pitch;
        float air_yaw_torque;
        float air_pitch_torque;
        float minimum_momentum_for_collision;
        float collision_launch_force_scale;
        float wrecked_mass_scale;
        float wrecked_body_friction;
        float minimum_jolt_for_notify;
        float slip_threshold_front;
        float slip_threshold_rear;
        float slip_fric_scale_front;
        float slip_fric_scale_rear;
        float slip_fric_rate_front;
        float slip_fric_rate_rear;
        float slip_yaw_torque;
    };

    enum class VehCamZOffsetMode : std::int32_t {
        world,
        vehicle,
        view,
        count,
    };

    enum class VehicleTurretFireType : std::int32_t {
        single_fire,
        dual_fire,
        alt_fire,
        fire_type_count,
    };

    struct VehicleDef {
        const char* name;
        VehicleType type;
        const char* use_hint_string;
        std::int32_t health;
        std::int32_t quad_barrel;
        std::int32_t hit_client_scriptables;
        float tex_scroll_scale;
        float top_speed;
        float accel;
        float rot_rate;
        float rot_accel;
        float max_body_pitch;
        float max_body_roll;
        float fake_body_accel_pitch;
        float fake_body_accel_roll;
        float fake_body_vel_pitch;
        float fake_body_vel_roll;
        float fake_body_side_vel_pitch;
        float fake_body_pitch_strength;
        float fake_body_roll_strength;
        float fake_body_pitch_dampening;
        float fake_body_roll_dampening;
        float fake_body_boat_rocking_amplitude;
        float fake_body_boat_rocking_period;
        float fake_body_boat_rocking_rotation_period;
        float fake_body_boat_rocking_fadeout_speed;
        float boat_bouncing_min_force;
        float boat_bouncing_max_force;
        float boat_bouncing_rate;
        float boat_bouncing_fadein_speed;
        float boat_bouncing_fadeout_steering_angle;
        float collision_damage;
        float collision_speed;
        float killcam_offset[3];
        std::int32_t player_protected;
        std::int32_t bullet_damage;
        std::int32_t armor_piercing_damage;
        std::int32_t grenade_damage;
        std::int32_t projectile_damage;
        std::int32_t projectile_splash_damage;
        std::int32_t heavy_explosive_damage;
        VehiclePhysDef veh_phys_def;
        float boost_duration;
        float boost_recharge_time;
        float boost_acceleration;
        float suspension_travel;
        float max_steering_angle;
        float steering_lerp;
        float min_steering_scale;
        float min_steering_speed;
        std::int32_t disable_wheels_turning;
        std::int32_t veh_helicopter_is_a_spline_plane;
        std::int32_t veh_helicopter_lock_altitude;
        std::int32_t veh_helicopter_offset_from_mesh;
        float veh_helicopter_altitude_offset;
        float veh_helicopter_pitch_offset;
        float veh_helicopter_bounds_radius;
        float veh_helicopter_max_speed;
        float veh_helicopter_max_speed_vertical;
        float veh_helicopter_max_accel;
        float veh_helicopter_max_accel_vertical;
        float veh_helicopter_deceleration_fwd;
        float veh_helicopter_deceleration_side;
        float veh_helicopter_deceleration_up;
        float veh_helicopter_max_yaw_rate;
        float veh_helicopter_max_yaw_accel;
        float veh_helicopter_tilt_from_velocity;
        float veh_helicopter_tilt_from_controller_axes;
        float veh_helicopter_tilt_from_acceleration;
        float veh_helicopter_tilt_from_deceleration;
        float veh_helicopter_tilt_from_fwd_and_yaw_vel_at_max_tilt;
        float veh_helicopter_tilt_from_fwd_and_yaw;
        float veh_helicopter_tilt_momentum;
        float veh_helicopter_tilt_speed;
        float veh_helicopter_max_pitch;
        float veh_helicopter_max_roll;
        float veh_helicopter_hover_speed_threshold;
        float veh_helicopter_jitter_jerkyness;
        float veh_helicopter_lookahead_time;
        std::int32_t veh_helicopter_soft_collisions;
        std::int32_t veh_helicopter_use_ground_fx;
        FxEffectDef* veh_helicopter_ground_fx;
        FxEffectDef* veh_helicopter_ground_water_fx;
        float veh_helicopter_ground_fx_default_repeat_rate;
        float veh_helicopter_ground_fx_slowest_repeat_rate;
        float veh_helicopter_ground_fx_fastest_repeat_rate;
        float veh_helicopter_ground_fx_min_ground_dist;
        float veh_helicopter_ground_fx_max_ground_dist;
        float veh_spline_plane_corridor_max_x_vel;
        float veh_spline_plane_corridor_max_z_vel;
        float veh_spline_plane_corridor_max_x_accel;
        float veh_spline_plane_corridor_max_z_accel;
        float veh_spline_plane_tangent_look_at_rate;
        float veh_spline_plane_max_pitch_speed;
        float veh_spline_plane_max_yaw_speed;
        float veh_spline_plane_max_roll_speed;
        float veh_spline_plane_pitch_speed_rate;
        float veh_spline_plane_yaw_speed_rate;
        float veh_spline_plane_roll_speed_rate_up;
        float veh_spline_plane_roll_speed_rate_down;
        float veh_spline_plane_max_pitch_accel;
        float veh_spline_plane_max_yaw_accel;
        float veh_spline_plane_max_roll_accel;
        float veh_spline_plane_yaw_to_roll_factor;
        float veh_spline_plane_roll_to_yaw_factor;
        float veh_spline_plane_roll_to_yaw_factor_blend;
        float veh_spline_plane_max_pitch;
        float veh_spline_plane_max_roll;
        float veh_spline_plane_max_pitch_from_roll;
        float veh_spline_plane_max_roll_yaw_offset;
        float veh_spline_plane_roll_yaw_offset_threshold;
        float veh_spline_plane_max_tilt_roll;
        float veh_spline_plane_max_tilt_pitch;
        float veh_spline_plane_tilt_roll_rate;
        float veh_spline_plane_tilt_pitch_rate;
        std::int32_t cam_look_enabled;
        std::int32_t cam_relative_control;
        std::int32_t cam_remote_drive;
        float cam_lerp;
        float cam_height;
        float cam_radius;
        float cam_pitch_influence;
        float cam_yaw_influence;
        float cam_roll_influence;
        float cam_fov_increase;
        float cam_fov_offset;
        float cam_fov_speed;
        float cam_return_speed;
        float cam_return_lerp;
        float cam_vehicle_angle_pitch_rate;
        float cam_vehicle_angle_yaw_rate;
        float cam_vehicle_angle_roll_rate;
        std::int32_t veh_cam_use_gdt;
        float veh_cam_angles_pitch;
        float veh_cam_angles_yaw;
        float veh_cam_angles_roll;
        float veh_cam_offset_x;
        float veh_cam_offset_y;
        float veh_cam_offset_z;
        float veh_cam_radius;
        float veh_cam_speed_influence;
        float veh_cam_pitch_turn_rate;
        float veh_cam_pitch_clamp;
        float veh_cam_yaw_turn_rate;
        float veh_cam_yaw_clamp;
        VehCamZOffsetMode veh_cam_z_offset_mode;
        float veh_cam_angles_pitch3_p;
        float veh_cam_angles_yaw3_p;
        float veh_cam_angles_roll3_p;
        float veh_cam_offset_x3_p;
        float veh_cam_offset_y3_p;
        float veh_cam_offset_z3_p;
        float veh_cam_radius3_p;
        float veh_cam_speed_influence3_p;
        float veh_cam_pitch_turn_rate3_p;
        float veh_cam_pitch_clamp3_p;
        float veh_cam_yaw_turn_rate3_p;
        float veh_cam_yaw_clamp3_p;
        VehCamZOffsetMode veh_cam_z_offset_mode3_p;
        const char* turret_weapon_name;
        WeaponCompleteDef* turret_weapon;
        float turret_horiz_span_left;
        float turret_horiz_span_right;
        float turret_vert_span_up;
        float turret_vert_span_down;
        float turret_horiz_resist_left;
        float turret_horiz_resist_right;
        float turret_vert_resist_up;
        float turret_vert_resist_down;
        float turret_rot_rate;
        VehicleTurretFireType turret_fire_type;
        SndAliasList* turret_spin_snd;
        SndAliasList* turret_stop_snd;
        std::int32_t trophy_enabled;
        float trophy_radius;
        float trophy_inactive_radius;
        std::int32_t trophy_ammo_count;
        float trophy_reload_time;
        ScrString trophy_tags[4];
        FxEffectDef* trophy_explode_fx;
        FxEffectDef* trophy_flash_fx;
        Material* compass_friendly_icon;
        Material* compass_enemy_icon;
        Material* compass_friendly_alt_icon;
        Material* compass_enemy_alt_icon;
        std::int32_t compass_icon_width;
        std::int32_t compass_icon_height;
        SndAliasList* idle_low_snd;
        SndAliasList* idle_high_snd;
        SndAliasList* engine_low_snd;
        SndAliasList* engine_high_snd;
        float engine_snd_speed;
        ScrString audio_origin_tag;
        SndAliasList* idle_low_snd_alt;
        SndAliasList* idle_high_snd_alt;
        SndAliasList* engine_low_snd_alt;
        SndAliasList* engine_high_snd_alt;
        float engine_snd_speed_alt;
        ScrString audio_origin_tag_alt;
        SndAliasList* turret_spin_snd_alt;
        SndAliasList* turret_stop_snd_alt;
        SndAliasList* engine_start_up_snd;
        std::int32_t engine_start_up_length;
        SndAliasList* engine_shutdown_snd;
        SndAliasList* engine_idle_snd;
        SndAliasList* engine_sustain_snd;
        SndAliasList* engine_ramp_up_snd;
        std::int32_t engine_ramp_up_length;
        SndAliasList* engine_ramp_down_snd;
        std::int32_t engine_ramp_down_length;
        SndAliasList* suspension_soft_snd;
        float suspension_soft_compression;
        SndAliasList* suspension_hard_snd;
        float suspension_hard_compression;
        SndAliasList* collision_snd;
        float collision_blend_speed;
        SndAliasList* speed_snd;
        float speed_snd_blend_speed;
        const char* surface_snd_prefix;
        SndAliasList* surface_snds[31];
        float surface_snd_blend_speed;
        float slide_volume;
        float slide_blend_speed;
        float in_air_pitch;
        const char* sound_trigger_override_zone;
        bool sound_trigger_override_reverb;
        bool sound_trigger_override_mix;
        bool sound_trigger_override_filter;
        bool sound_trigger_override_occlusion;
        bool sound_trigger_override_ambient;
        bool sound_trigger_override_ambient_events;
        bool sound_trigger_override_adsr;
    };

    struct ExtentBounds {
        float mins[3];
        float maxs[3];
    };

    enum class VectorFieldType : std::int32_t {
        type_none,
        type_force,
        type_velocity,
        num_types,
    };

    struct VectorField {
        const char* name;
        float (*linear_data)[4];
        ExtentBounds world_bounds;
        float ds[3];
        std::uint32_t num_entries[3];
        std::uint32_t flags;
        VectorFieldType type;
        std::uint32_t unknown_48[1];
    };

    struct GfxColorization {
        float power_and_desaturation[4];
        float scale[3];
        float bias[3];
    };

    struct Colorization {
        GfxColorization gfx_colorization;
        const char* name;
    };

    enum class ColorizationFlag : std::uint8_t {
        alternate_depth = 0x1,
        alternate_mask = 0x2,
        low_mid_high = 0x4,
    };

    struct ColorizationSet {
        const char* name;
        float low_and_high_end_points[4];
        float mid_end_points[4];
        float alternate_depth_scale_and_bias[2];
        Colorization* colorization;
        Colorization* colorization_alternate;
        Colorization* colorization_low;
        Colorization* colorization_mid;
        Colorization* colorization_high;
        Material* alternate_mask_material;
        std::uint8_t flags;
    };

    struct GfxToneMapping {
        float toe_strength[3];
        float toe_angle_numerator[3];
        float toe_angle_denominator[3];
        float linear_strength[3];
        float linear_angle[3];
        float shoulder_strength[3];
        float white_point[3];
        float exposure[3];
        float adaptation_rates[2];
    };

    struct ToneMapping {
        GfxToneMapping gfx_tone_mapping;
        const char* name;
    };

    struct AnimationAimSet {
        ScrString name;
        ScrString root_name;
        ScrString anim_name[8];
        std::uint64_t root_index;
        std::uint64_t anim_indices[8];
    };

    struct AnimationEntry {
        ScrString alias;
        ScrString anim_name;
    };

    struct AnimationState {
        ScrString name;
        ScrString notify;
        float blend_time;
        std::uint8_t flags;
        std::uint8_t entry_count;
        AnimationAimSet* aim_set;
        AnimationEntry* anim_entries;
        std::uint64_t* anim_indices;
    };

    struct AnimationStateMachine {
        ScrString name;
        std::uint16_t state_count;
        std::uint16_t aim_set_count;
        AnimationState* states;
        AnimationAimSet* aim_sets;
    };

    enum class AnimationController : std::int32_t {
        none,
        player,
        dog,
        num,
    };

    struct AnimationClass {
        const char* name;
        AnimationStateMachine* state_machine;
        AnimationController anim_ctrl;
        ScrString anim_tree;
        ScriptableDef* scriptable;
        std::uint16_t sound_count;
        std::uint16_t effect_count;
        ScrString* sound_notes;
        ScrString* sound_names;
        ScrString* sound_options;
        ScrString* effect_notes;
        FxEffectDef** effect_defs;
        ScrString* effect_tags;
    };

    struct Statement;
    struct MenuEventHandlerSet;
    struct MenuDef;

    enum class OperationEnum : std::int32_t {
        noop = 0x0,
        rightparen = 0x1,
        multiply = 0x2,
        divide = 0x3,
        modulus = 0x4,
        add = 0x5,
        subtract = 0x6,
        not_ = 0x7,
        lessthan = 0x8,
        lessthanequalto = 0x9,
        greaterthan = 0xA,
        greaterthanequalto = 0xB,
        equals = 0xC,
        notequal = 0xD,
        and_ = 0xE,
        or_ = 0xF,
        leftparen = 0x10,
        comma = 0x11,
        bitwiseand = 0x12,
        bitwiseor = 0x13,
        bitwisenot = 0x14,
        bitshiftleft = 0x15,
        bitshiftright = 0x16,
        staticdvarint = 0x17,
        firstfunctioncall = 0x17,
        staticdvarbool = 0x18,
        staticdvarfloat = 0x19,
        staticdvarstring = 0x1A,
        toint = 0x1B,
        tostring = 0x1C,
        tofloat = 0x1D,
        last_commonly_called_function = 0x1D,
        sin = 0x1E,
        cos = 0x1F,
        min_ = 0x20,
        max_ = 0x21,
        milliseconds = 0x22,
        localclientuimilliseconds = 0x23,
        dvarint = 0x24,
        dvarbool = 0x25,
        dvarfloat = 0x26,
        dvarstring = 0x27,
        uiactive = 0x28,
        flashbanged = 0x29,
        usingvehicle = 0x2A,
        missilecam = 0x2B,
        scoped = 0x2C,
        scopedthermal = 0x2D,
        scoreboardvisible = 0x2E,
        inkillcam = 0x2F,
        inkillcam_npc = 0x30,
        playerfield = 0x31,
        get_player_perk = 0x32,
        selectinglocation = 0x33,
        selectingdirection = 0x34,
        teamfield = 0x35,
        otherteamfield = 0x36,
        marinesfield = 0x37,
        opforfield = 0x38,
        menuisopen = 0x39,
        writingdata = 0x3A,
        inlobby = 0x3B,
        ingamelobby = 0x3C,
        inprivateparty = 0x3D,
        privatepartyhost = 0x3E,
        privatepartyhostinlobby = 0x3F,
        aloneinparty = 0x40,
        adsjavelin = 0x41,
        weaplockblink = 0x42,
        weapattacktop = 0x43,
        weapattackdirect = 0x44,
        weaplocking = 0x45,
        weaplocked = 0x46,
        weaplocktooclose = 0x47,
        weaplockscreenposx = 0x48,
        weaplockscreenposy = 0x49,
        secondsastime = 0x4A,
        tablelookup = 0x4B,
        tablelookupbyrow = 0x4C,
        tablegetrownum = 0x4D,
        localizestring = 0x4E,
        localvarint = 0x4F,
        localvarbool = 0x50,
        localvarfloat = 0x51,
        localvarstring = 0x52,
        timeleft = 0x53,
        secondsascountdown = 0x54,
        gamemsgwndactive = 0x55,
        gametypename = 0x56,
        gametype = 0x57,
        gametypedescription = 0x58,
        score = 0x59,
        following = 0x5A,
        spectatingfree = 0x5B,
        keybinding = 0x5C,
        actionslotusable = 0x5D,
        hudfade = 0x5E,
        maxplayers = 0x5F,
        acceptinginvite = 0x60,
        isintermission = 0x61,
        gamehost = 0x62,
        partyhasmissingmappack = 0x63,
        partymissingmappackerror = 0x64,
        anynewmappacks = 0x65,
        amiselected = 0x66,
        partystatusstring = 0x67,
        attached_controller_count = 0x68,
        is_split_screen_online_possible = 0x69,
        splitscreenplayercount = 0x6A,
        getplayerdata = 0x6B,
        getplayerdatasplitscreen = 0x6C,
        get_matchrules_data = 0x6D,
        get_saved_matchrules_metadata = 0x6E,
        level_for_experience_mp = 0x6F,
        level_for_experience_so = 0x70,
        is_item_unlocked = 0x71,
        is_item_unlockedsplitscreen = 0x72,
        is_cardicon_unlocked = 0x73,
        is_cardtitle_unlocked = 0x74,
        is_cardicon_new = 0x75,
        is_cardtitle_new = 0x76,
        is_cardicon_unlocked_splitscreen = 0x77,
        is_cardtitle_unlocked_splitscreen = 0x78,
        is_cardicon_new_splitscreen = 0x79,
        is_cardtitle_new_splitscreen = 0x7A,
        is_profileitem_unlocked = 0x7B,
        is_profileitem_unlocked_splitscreen = 0x7C,
        is_profileitem_new = 0x7D,
        is_profileitem_new_splitscreen = 0x7E,
        debug_print = 0x7F,
        getplayerdata_anybooltrue = 0x80,
        getprofile_anybooltrue = 0x81,
        weapon_class_new = 0x82,
        weaponname = 0x83,
        isreloading = 0x84,
        save_game_available = 0x85,
        unlocked_item_count = 0x86,
        unlocked_item_count_splitscreen = 0x87,
        unlocked_item = 0x88,
        unlocked_item_splitscreen = 0x89,
        radar_is_jammed = 0x8A,
        radar_jam_intensity = 0x8B,
        radar_is_enabled = 0x8C,
        emp_jammed = 0x8D,
        playerads = 0x8E,
        weapon_heat_active = 0x8F,
        weapon_heat_value = 0x90,
        weapon_heat_overheated = 0x91,
        splash_text = 0x92,
        splash_description = 0x93,
        splash_material = 0x94,
        splash_has_icon = 0x95,
        splash_rownum = 0x96,
        getfocused_name = 0x97,
        getfocused_x = 0x98,
        getfocused_y = 0x99,
        getfocused_w = 0x9A,
        getfocused_h = 0x9B,
        getitemdef_x = 0x9C,
        getitemdef_y = 0x9D,
        getitemdef_w = 0x9E,
        getitemdef_h = 0x9F,
        playlistfield = 0xA0,
        scoreboard_externalmute_notice = 0xA1,
        client_match_data = 0xA2,
        client_match_data_def = 0xA3,
        get_map_name = 0xA4,
        get_map_image = 0xA5,
        get_map_custom = 0xA6,
        get_migration_status = 0xA7,
        get_playercard_info = 0xA8,
        is_offline_profile_selected = 0xA9,
        coop_playerfield = 0xAA,
        is_coop = 0xAB,
        getpartystatus = 0xAC,
        getsearchparams = 0xAD,
        gettimeplayed = 0xAE,
        is_selected_player_friend = 0xAF,
        getcharbyindex = 0xB0,
        getplayerprofiledata = 0xB1,
        getplayerprofiledatasplitscreen = 0xB2,
        is_profile_signed_in = 0xB3,
        get_wait_popup_status = 0xB4,
        getnattype = 0xB5,
        getlocalizednattype = 0xB6,
        get_adjusted_safearea_horizontal = 0xB7,
        get_adjusted_safearea_vertical = 0xB8,
        connection_info = 0xB9,
        offline_profile_can_save = 0xBA,
        user_without_offline_profile = 0xBB,
        all_splitscreen_profiles_can_save = 0xBC,
        all_splitscreen_profiles_are_signed_in = 0xBD,
        do_we_have_map_pack = 0xBE,
        may_invite_player_to_party = 0xBF,
        getpatchnotes = 0xC0,
        getgameinfos = 0xC1,
        coop_ready = 0xC2,
        vote_cast = 0xC3,
        vote_passed = 0xC4,
        get_map_vote_map_image = 0xC5,
        get_map_vote_map_name = 0xC6,
        get_map_vote_game_type_name = 0xC7,
        is_friend_invitable = 0xC8,
        is_friend_joinable = 0xC9,
        get_sorted_challenge_index = 0xCA,
        get_sorted_challenge_name = 0xCB,
        get_sorted_challenge_count = 0xCC,
        get_filter_challenge_count = 0xCD,
        get_filter_challenge_locked_count = 0xCE,
        get_filter_challenge_complete_count = 0xCF,
        is_sorted_challenge_tiered = 0xD0,
        get_challenge_filter_cache_count = 0xD1,
        get_challenge_filter_cache_complete_count = 0xD2,
        is_coop_searching = 0xD3,
        is_coop_public = 0xD4,
        get_coop_displayable_group_num = 0xD5,
        coop_has_required_online_files = 0xD6,
        get_textwidth = 0xD7,
        get_textheight = 0xD8,
        developer = 0xD9,
        is_using_airburst_weapon = 0xDA,
        get_airburst_meters = 0xDB,
        get_crosshair_trace_meters = 0xDC,
        get_facebook_status_text = 0xDD,
        is_facebook_logged_in = 0xDE,
        is_facebook_checking = 0xDF,
        is_facebook_allowed = 0xE0,
        getprivatelobbystatus = 0xE1,
        includedinmaprotation = 0xE2,
        select = 0xE3,
        is_demo_playing = 0xE4,
        get_user_group_text = 0xE5,
        get_user_group_common_interest_total = 0xE6,
        is_demo_follow_camera = 0xE7,
        is_demo_free_camera = 0xE8,
        is_demo_capturing_screenshot = 0xE9,
        party_host_waiting_on_members = 0xEA,
        popup_party_member_away = 0xEB,
        selected_party_member_away = 0xEC,
        gametime = 0xED,
        gameendtime = 0xEE,
        has_focus = 0xEF,
        menu_has_focus = 0xF0,
        get_demo_segment_count = 0xF1,
        get_demo_segment_information = 0xF2,
        is_clip_modified = 0xF3,
        is_using_recipe = 0xF4,
        is_guest = 0xF5,
        get_facebook_help_text = 0xF6,
        is_elite_clan_allowed = 0xF7,
        is_entitlements_allowed = 0xF8,
        is_usergroups_allowed = 0xF9,
        is_waiting_for_online_services = 0xFA,
        get_textwidthmodcase = 0xFB,
        get_save_screen_title = 0xFC,
        get_save_screen_description = 0xFD,
        get_onlinevault_selecteditem_data = 0xFE,
        onlinevault_is_restricted = 0xFF,
        is_contentserver_task_in_progress = 0x100,
        is_contentserver_get_task_progress = 0x101,
        get_recentgames_selecteditem_data = 0x102,
        gametypename_abbreviated = 0x103,
        get_map_vote_game_type_name_abbreviated = 0x104,
        is_user_signed_in_to_live = 0x105,
        user_can_play_online = 0x106,
        get_feeder_data = 0x107,
        party_clients_up_to_date = 0x108,
        truncatetextwithellipsis = 0x109,
        ui_started = 0x10A,
        can_render_clip = 0x10B,
        get_preview_map_custom = 0x10C,
        get_dlc_maps_available_count = 0x10D,
        is_user_signed_in = 0x10E,
        usingintermissiontimer = 0x10F,
        isusingcustommaprotation = 0x110,
        menu_is_topmost = 0x111,
        facebook_is_platform_friend = 0x112,
        elite_clan_is_platform_friend = 0x113,
        elite_clan_is_me = 0x114,
        elite_clan_is_leader = 0x115,
        is_user_signed_in_for_vault = 0x116,
        get_using_matchrules_data = 0x117,
        can_user_access_onlinevault = 0x118,
        friend_get_gamertag = 0x119,
        recentplayer_get_gamertag = 0x11A,
        liveparty_get_gamertag = 0x11B,
        facebook_get_gamertag = 0x11C,
        eliteclan_get_gamertag = 0x11D,
        liveparty_is_me = 0x11E,
        liveparty_is_local = 0x11F,
        doubleclick_was_right_click = 0x120,
        is_demo_clip_recording = 0x121,
        get_index_from_string = 0x122,
        get_string_wihtout_index = 0x123,
        eliteclan_get_name = 0x124,
        eliteclan_get_help = 0x125,
        eliteclan_get_motd = 0x126,
        eliteclan_is_member = 0x127,
        eliteclan_is_emblem_ok = 0x128,
        facebookfriends_show_next = 0x129,
        facebookfriends_show_prev = 0x12A,
        get_onlinevault_friend_gamertag = 0x12B,
        get_objective_list_height = 0x12C,
        is_client_demo_enabled = 0x12D,
        is_user_signed_in_to_demonware = 0x12E,
        is_custom_class_restricted = 0x12F,
        is_weapon_restricted = 0x130,
        any_splitscreen_profiles_are_signed_in = 0x131,
        is_guest_splitscreen = 0x132,
        is_item_unlocked_by_client = 0x133,
        is_any_user_signed_in_to_live = 0x134,
        splitscreenactivegamepadcount = 0x135,
        show_friend_playercard = 0x136,
        get_friend_playercard_presence = 0x137,
        show_recent_players_group_icon = 0x138,
        get_wrapped_text_height = 0x139,
        can_save = 0x13A,
        get_game_invites_count = 0x13B,
        is_splitscreen_gamer_live_enabled = 0x13C,
        so_coop_show_common_group_icon = 0x13D,
        strip_colors_from_string = 0x13E,
        can_user_access_theatre = 0x13F,
        is_challenge_periodic = 0x140,
        get_challenge_data = 0x141,
        is_elite_app_present = 0x142,
        elite_clan_selected_is_me = 0x143,
        enough_storage_space_for_client_demo = 0x144,
        is_user_signed_in_for_commerce = 0x145,
        get_facebook_menu_text = 0x146,
        get_facebook_is_posting = 0x147,
        meet_player_is_platform_friend = 0x148,
        is_selected_player_guest = 0x149,
        get_splitscreen_controller_client_num = 0x14A,
        is_client_demo_enabled_splitscreen = 0x14B,
        item_can_take_focus = 0x14C,
        get_time_since_last_doubleclick = 0x14D,
        is_server_list_refreshing = 0x14E,
        is_recipe_name_valid = 0x14F,
        recipe_exists = 0x150,
        get_facebook_options_help_text = 0x151,
        do_we_have_all_map_packs = 0x152,
        is_there_new_elite_items = 0x153,
        is_paying_subscriber = 0x154,
        localuser_hasmissingmappack = 0x155,
        localuser_missingmappackerror = 0x156,
        get_first_specops_dlc_map = 0x157,
        localuser_missingmapname = 0x158,
        show_store_new = 0x159,
        usingbots = 0x15A,
        botsallowed = 0x15B,
        iscolorblind = 0x15C,
        botsconnecttype = 0x15D,
        botsdifficulty = 0x15E,
        spectatingthird = 0x15F,
        getplayername = 0x160,
        squad_show_report = 0x161,
        getrankedplayerdata = 0x162,
        getprivateplayerdata = 0x163,
        getcoopplayerdata = 0x164,
        getcommonplayerdata = 0x165,
        getrankedplayerdatasplitscreen = 0x166,
        getprivateplayerdatasplitscreen = 0x167,
        getcoopplayerdatasplitscreen = 0x168,
        getcommonplayerdatasplitscreen = 0x169,
        num_operators = 0x16A,
    };

    struct ExpressionString {
        const char* string;
    };

    union OperandInternalDataUnion {
        std::int32_t int_val;
        float float_val;
        ExpressionString string_val;
        Statement* function;
    };

    enum class ExpDataType : std::int32_t {
        int_ = 0x0,
        float_ = 0x1,
        string = 0x2,
        num_internal_datatypes = 0x3,
        function = 0x3,
        num_datatypes = 0x4,
    };

    struct [[gnu::packed]] Operand {
        OperandInternalDataUnion internals;
        ExpDataType data_type;
    };

    union EntryInternalData {
        OperationEnum op;
        Operand operand;
    };

    struct ExpressionEntry {
        EntryInternalData data;
        std::int32_t type;
    };

    struct UIFunctionList {
        std::int32_t total_functions;
        Statement** functions;
    };

    struct StaticDvar {
        void* dvar;
        char* dvar_name;
    };

    struct StaticDvarList {
        std::int32_t num_static_dvars;
        StaticDvar** static_dvars;
    };

    struct StringList {
        std::int32_t total_strings;
        const char** strings;
    };

    struct ExpressionSupportingData {
        UIFunctionList uifunctions;
        StaticDvarList static_dvar_list;
        StringList ui_strings;
    };

    struct ExpressionPersistentState {
        std::int32_t flags;
        std::int32_t player_data_key[4];
        std::int32_t last_execute_time[4];
        Operand last_result[4];
    };

    struct Statement {
        std::int32_t num_entries;
        ExpressionEntry* entries;
        ExpressionSupportingData* supporting_data;
        ExpressionPersistentState persistent_state;
    };

    struct ConditionalScript {
        MenuEventHandlerSet* event_handler_set;
        Statement* event_expression;
    };

    struct SetLocalVarData {
        const char* local_var_name;
        Statement* expression;
    };

    union EventData {
        const char* unconditional_script;
        ConditionalScript* conditional_script;
        MenuEventHandlerSet* else_script;
        SetLocalVarData* set_local_var_data;
    };

    enum class EventType : std::uint8_t {
        unconditional,
        if_,
        else_,
        set_local_var_bool,
        set_local_var_int,
        set_local_var_float,
        set_local_var_string,
        count,
    };

    struct MenuEventHandler {
        EventData event_data;
        EventType event_type;
    };

    struct MenuEventHandlerSet {
        std::int32_t event_handler_count;
        MenuEventHandler** event_handlers;
    };

    struct ItemKeyHandler {
        std::int32_t key;
        MenuEventHandlerSet* action;
        ItemKeyHandler* next;
    };

    struct MenuTransition {
        std::int32_t transition_type;
        std::int32_t start_time;
        float start_val;
        float end_val;
        float time;
        std::int32_t end_trigger_type;
    };

    struct MenuData {
        std::int32_t full_screen;
        std::int32_t fade_cycle;
        float fade_clamp;
        float fade_amount;
        float fade_in_amount;
        float blur_radius;
        MenuEventHandlerSet* on_open;
        MenuEventHandlerSet* on_close_request;
        MenuEventHandlerSet* on_close;
        MenuEventHandlerSet* on_esc;
        MenuEventHandlerSet* on_focus_due_to_close;
        ItemKeyHandler* on_key;
        Statement* visible_exp;
        const char* allowed_binding;
        const char* sound_name;
        float focus_color[4];
        Statement* rect_x_exp;
        Statement* rect_y_exp;
        Statement* rect_w_exp;
        Statement* rect_h_exp;
        Statement* open_sound_exp;
        Statement* close_sound_exp;
        Statement* sound_loop_exp;
        std::int32_t cursor_item[1];
        MenuTransition scale_transition[1];
        MenuTransition alpha_transition[1];
        MenuTransition x_transition[1];
        MenuTransition y_transition[1];
        ExpressionSupportingData* expression_data;
        std::uint8_t priority;
    };

    struct RectDef {
        float x;
        float y;
        float w;
        float h;
        std::uint8_t horz_align;
        std::uint8_t vert_align;
    };

    struct WindowDef {
        const char* name;
        RectDef rect;
        RectDef rect_client;
        const char* group;
        std::int32_t style;
        std::int32_t border;
        std::int32_t owner_draw;
        std::int32_t owner_draw_flags;
        float border_size;
        std::int32_t static_flags;
        std::int32_t dynamic_flags[1];
        std::int32_t next_time;
        float fore_color[4];
        float back_color[4];
        float border_color[4];
        float outline_color[4];
        float disable_color[4];
        Material* background;
    };

    struct ColumnInfo {
        std::int32_t xpos;
        std::int32_t ypos;
        std::int32_t width;
        std::int32_t height;
        std::int32_t max_chars;
        std::int32_t alignment;
    };

    struct ListBoxDef {
        std::int32_t start_pos[1];
        std::int32_t end_pos[1];
        std::int32_t draw_padding;
        float element_width;
        float element_height;
        std::int32_t element_style;
        std::int32_t num_columns;
        ColumnInfo column_info[16];
        MenuEventHandlerSet* on_double_click;
        std::int32_t notselectable;
        std::int32_t no_scroll_bars;
        std::int32_t use_paging;
        float select_border[4];
        Material* select_icon;
        Statement* element_height_exp;
    };

    struct EditFieldDef {
        float min_val;
        float max_val;
        float step_val;
        float range;
        std::int32_t max_chars;
        std::int32_t max_chars_goto_next;
        std::int32_t max_paint_chars;
        std::int32_t paint_offset;
    };

    struct MultiDef {
        const char* dvar_list[32];
        const char* dvar_str[32];
        float dvar_value[32];
        std::int32_t count;
        std::int32_t str_def;
    };

    struct NewsTickerDef {
        std::int32_t feed_id;
        std::int32_t speed;
        std::int32_t spacing;
    };

    struct TextScrollDef {
        std::int32_t start_time;
    };

    union ItemDefData {
        ListBoxDef* list_box;
        EditFieldDef* edit_field;
        MultiDef* multi;
        const char* enum_dvar_name;
        NewsTickerDef* ticker;
        TextScrollDef* scroll;
        void* data;
    };

    enum class ItemFloatExpressionTarget : std::int32_t {
        rect_x,
        rect_y,
        rect_w,
        rect_h,
        forecolor_r,
        forecolor_g,
        forecolor_b,
        forecolor_rgb,
        forecolor_a,
        glowcolor_r,
        glowcolor_g,
        glowcolor_b,
        glowcolor_rgb,
        glowcolor_a,
        backcolor_r,
        backcolor_g,
        backcolor_b,
        backcolor_rgb,
        backcolor_a,
        count,
    };

    struct ItemFloatExpression {
        ItemFloatExpressionTarget target;
        Statement* expression;
    };

    struct ItemDef {
        WindowDef window;
        RectDef text_rect[1];
        std::int32_t type;
        std::int32_t data_type;
        std::int32_t alignment;
        std::int32_t font_enum;
        std::int32_t text_align_mode;
        float textalignx;
        float textaligny;
        float textscale;
        std::int32_t text_style;
        std::int32_t game_msg_window_index;
        std::int32_t game_msg_window_mode;
        const char* text;
        std::int32_t item_flags;
        MenuDef* parent;
        MenuEventHandlerSet* mouse_enter_text;
        MenuEventHandlerSet* mouse_exit_text;
        MenuEventHandlerSet* mouse_enter;
        MenuEventHandlerSet* mouse_exit;
        MenuEventHandlerSet* action;
        MenuEventHandlerSet* accept;
        MenuEventHandlerSet* on_focus;
        MenuEventHandlerSet* has_focus;
        MenuEventHandlerSet* leave_focus;
        const char* dvar;
        const char* dvar_test;
        ItemKeyHandler* on_key;
        const char* enable_dvar;
        const char* local_var;
        std::int32_t dvar_flags;
        SndAliasList* focus_sound;
        float special;
        std::int32_t cursor_pos[1];
        ItemDefData type_data;
        std::int32_t float_expression_count;
        ItemFloatExpression* float_expressions;
        Statement* visible_exp;
        Statement* disabled_exp;
        Statement* text_exp;
        Statement* material_exp;
        float glow_color[4];
        bool decay_active;
        std::int32_t fx_birth_time;
        std::int32_t fx_letter_time;
        std::int32_t fx_decay_start_time;
        std::int32_t fx_decay_duration;
        std::int32_t last_sound_played_time;
        Statement* text_align_y_exp;
    };

    struct MenuDef {
        MenuData* data;
        WindowDef window;
        std::int32_t item_count;
        ItemDef** items;
    };

    struct MenuList {
        const char* name;
        std::int32_t menu_count;
        MenuDef** menus;
    };

    struct VehicleTrackObstacle {
        float origin[2];
        float radius;
    };

    struct VehicleTrackSector {
        float start_edge_dir[2];
        float start_edge_dist;
        float left_edge_dir[2];
        float left_edge_dist;
        float right_edge_dir[2];
        float right_edge_dist;
        float sector_length;
        float sector_width;
        float total_prior_length;
        float total_following_length;
        VehicleTrackObstacle* obstacles;
        std::uint32_t obstacle_count;
    };

    struct VehicleTrackSegment {
        const char* target_name;
        VehicleTrackSector* sectors;
        std::uint32_t sector_count;
        VehicleTrackSegment** next_branches;
        std::uint32_t next_branches_count;
        VehicleTrackSegment** prev_branches;
        std::uint32_t prev_branches_count;
        float end_edge_dir[2];
        float end_edge_dist;
        float total_length;
    };

    struct VehicleTrack {
        const char* name;
        VehicleTrackSegment* segments;
        std::uint32_t segment_count;
    };

    struct FxImpactEntry {
        FxEffectDef* nonflesh[31];
        FxEffectDef* flesh[7];
    };

    struct FxImpactTable {
        const char* name;
        FxImpactEntry* table;
    };

    struct SurfaceFxEntry {
        FxEffectDef* surface_effect[31];
    };

    struct SurfaceFxTable {
        const char* name;
        SurfaceFxEntry* table;
    };

    enum class StatsGroup : std::int32_t {
        ranked,
        private_,
        coop,
        common,
        horde,
        sp,
        count,
        ignore,
    };

    enum class LbColType : std::int32_t {};
    enum class LbAggType : std::int32_t {};

    struct LbColumnDef {
        const char* name;
        std::int32_t id;
        std::int32_t property_id;
        bool hidden;
        StatsGroup stats_group;
        const char* stat_name;
        LbColType type;
        std::int32_t precision;
        LbAggType agg;
        std::int32_t ui_cal_col_x;
        std::int32_t ui_cal_col_y;
    };

    enum class LbUpdateType : std::int32_t {};
    enum class LbTrackTypes : std::int32_t {};

    struct LeaderboardDef {
        const char* name;
        std::int32_t id;
        std::int32_t column_count;
        void* unknown_10;
        LbColumnDef* columns;
        LbUpdateType update_type;
        LbTrackTypes track_types;
    };

    struct ReverbPreset {
        const char* name;
        float early_time;
        float late_time;
        float early_gain;
        float late_gain;
        float late_gain_prox;
        float return_gain;
        float early_lpf;
        float late_lpf;
        float input_lpf;
        float damp_lpf;
        float wall_reflect;
        float dry_gain;
        float early_size;
        float late_size;
        float diffusion;
        float rear_level;
    };

    struct EquipmentClothData {
        char* sz_name;
    };

    struct EquipmentWeaponRattleData {
        char* sz_name;
        float priority;
    };

    struct EquipmentSndChance {
        float rattle_chance;
        float accent_chance;
        float silent_chance;
    };

    struct EquipmentChanceMoveTypes {
        EquipmentSndChance* chances;
    };

    struct EquipmentChanceRattleTypes {
        EquipmentChanceMoveTypes* chances;
    };

    struct EquipmentSoundSet {
        SndAliasList* sound_plr;
        SndAliasList* sound_npc;
    };

    struct EquipSoundSetMoveTypes {
        EquipmentSoundSet* sound_sets;
    };

    struct EquipSoundSetMantleTypes {
        EquipmentSoundSet sound_sets[14];
    };

    struct EquipmentSoundTable {
        const char* name;
        std::uint32_t num_cloth_types;
        std::uint32_t num_weapon_rattle_types;
        std::uint32_t num_move_types;
        EquipmentClothData* cloth_types;
        EquipmentWeaponRattleData* weapon_rattle_types;
        EquipmentChanceRattleTypes* chances_plr;
        EquipmentChanceRattleTypes* chances_npc;
        EquipSoundSetMoveTypes* mvmt_cloth_sound_sets;
        EquipSoundSetMoveTypes* mvmt_rattle_sound_sets;
        EquipSoundSetMoveTypes mvmt_accent_sound_sets;
        EquipSoundSetMantleTypes* mvmt_mantle_sound_sets;
    };

    struct XAudio2FxReverbI3DL2Parameters {
        float wet_dry_mix;
        std::int32_t room;
        std::int32_t room_hf;
        float room_rolloff_factor;
        float decay_time;
        float decay_hf_ratio;
        std::int32_t reflections;
        float reflections_delay;
        std::int32_t reverb;
        float reverb_delay;
        float diffusion;
        float density;
        float hf_reference;
    };

    struct XaReverbSettings {
        std::int32_t preset_overridden;
        XAudio2FxReverbI3DL2Parameters reverb_settings;
    };

    struct SndDriverGlobals {
        const char* name;
        char unknown_8[8];
        XaReverbSettings* reverb_settings;
    };

    union XAssetHeader {
        void* data;
        PhysPreset* phys_preset;
        PhysCollmap* phys_collmap;
        XAnimParts* parts;
        XModelSurfs* model_surfs;
        XModel* model;
        Material* material;
        ComputeShader* compute_shader;
        MaterialVertexShader* vertex_shader;
        MaterialHullShader* hull_shader;
        MaterialDomainShader* domain_shader;
        MaterialPixelShader* pixel_shader;
        MaterialVertexDeclaration* vertex_decl;
        MaterialTechniqueSet* technique_set;
        GfxImage* image;
        SndAliasList* sound;
        SndCurve* snd_curve;
        SndCurve* lpf_curve;
        SndCurve* reverb_curve;
        LoadedSound* load_snd;
        ClipMap* clip_map;
        ComWorld* com_world;
        GlassWorld* glass_world;
        PathData* path_data;
        VehicleTrack* vehicle_track;
        MapEnts* map_ents;
        FxWorld* fx_world;
        GfxWorld* gfx_world;
        GfxLightDef* light_def;
        Font* font;
        MenuList* menu_list;
        MenuDef* menu;
        AnimationClass* anim_class;
        LocalizeEntry* localize;
        WeaponAttachment* attachment;
        WeaponCompleteDef* weapon;
        SndDriverGlobals* snd_driver_globals;
        FxEffectDef* fx;
        FxImpactTable* impact_fx;
        SurfaceFxTable* surface_fx;
        RawFile* rawfile;
        ScriptFile* scriptfile;
        StringTable* string_table;
        LeaderboardDef* leaderboard_def;
        StructuredDataDefSet* structured_data_def_set;
        TracerDef* tracer_def;
        VehicleDef* veh_def;
        AddonMapEnts* addon_map_ents;
        NetConstStrings* net_const_strings;
        ReverbPreset* reverb_preset;
        LuaFile* lua_file;
        ScriptableDef* scriptable;
        Colorization* colorization;
        ColorizationSet* colorization_set;
        ToneMapping* tone_mapping;
        EquipmentSoundTable* equip_snd_table;
        VectorField* vector_field;
        DopplerPreset* doppler_preset;
        FxParticleSimAnimation* particle_sim_animation;
    };

    struct XAsset {
        XAssetType type;
        XAssetHeader header;
    };

    struct XAssetEntry {
        XAsset asset;
        std::uint8_t zone_index;
        volatile char inuse_mask;
        std::uint32_t next_hash;
        std::uint32_t next_override;
        std::uint32_t next_pool_entry;
    };

    struct ScriptStringList {
        std::int32_t count;
        const char** strings;
    };

    union GfxZoneTableEntry {
        char* data_ptr;
        void* void_ptr;
        ID3D11Buffer* buffer;
        ID3D11DepthStencilState* depth_stencil_state;
        ID3D11BlendState* blend_state;
    };

    using GfxBlendStateBits = std::uint32_t[1];

    struct XGfxGlobals {
        std::uint32_t depth_stencil_state_count;
        std::uint32_t blend_state_count;
        std::uint64_t* depth_stencil_state_bits;
        GfxBlendStateBits* blend_state_bits;
        GfxZoneTableEntry* depth_stencil_states;
        GfxZoneTableEntry* blend_states;
        std::uint32_t per_prim_constant_buffer_count;
        std::uint32_t per_obj_constant_buffer_count;
        std::uint32_t stable_constant_buffer_count;
        std::uint32_t* per_prim_constant_buffer_sizes;
        std::uint32_t* per_obj_constant_buffer_sizes;
        std::uint32_t* stable_constant_buffer_sizes;
        GfxZoneTableEntry* per_prim_constant_buffers;
        GfxZoneTableEntry* per_obj_constant_buffers;
        GfxZoneTableEntry* stable_constant_buffers;
    };

    struct XGlobals {
        XGfxGlobals* gfx_globals;
    };

    struct XAssetList {
        ScriptStringList string_list;
        std::int32_t asset_count;
        XAsset* assets;
        XGlobals* globals;
    };

    struct XFile {
        std::uint64_t size;
        std::uint64_t external_size;
        std::uint64_t block_size[7];
    };

    struct XBlock {
        std::uint8_t* data;
        std::uint64_t size;
    };

    struct XZoneMemory {
        XBlock blocks[7];
    };

    enum class DBAllocFlags : std::int32_t {
        none = 0x0,
        common = 0x1,
        ui = 0x2,
        game = 0x4,
        load = 0x8,
        dev = 0x10,
        basemap = 0x20,
        transient_pool = 0x40,
        transient_mask = 0x40,
    };

    struct XZoneInfo {
        const char* name;
        std::int32_t alloc_flags;
        std::int32_t free_flags;
    };

    struct XZoneInfoInternal {
        char name[64];
        std::int32_t flags;
        std::int32_t is_base_map;
    };

    struct DBFile {
        void* handle;
        std::uint64_t memory_buffer_size;
        char* memory_buffer;
        char name[64];
    };

    enum class DBSyncMode : std::int32_t {
        async,
        sync,
        async_wait_alloc,
        async_force_free,
        async_no_sync_threads,
        sync_skip_always_loaded,
    };

    enum class DBCompressorType : std::int32_t {
        invalid = 0xFFFF,
        zlib = 0x0,
        lzx = 0x1,
        passthrough = 0x2,
    };

    static_assert(sizeof(PhysPreset) == 88 and offsetof(PhysPreset, per_surface_snd_alias) == 81);
    static_assert(sizeof(Bounds) == 24 and offsetof(Bounds, half_size) == 12);
    static_assert(sizeof(GfxDrawSurfFields) == 16);
    static_assert(sizeof(Packed128) == 16 and offsetof(Packed128, p1) == 8);
    static_assert(sizeof(GfxDrawSurf) == 16);
    static_assert(sizeof(MaterialInfo) == 40 and offsetof(MaterialInfo, hash_index) == 36);
    static_assert(sizeof(GfxComputeShaderLoadDef) == 16 and offsetof(GfxComputeShaderLoadDef, program_size) == 8);
    static_assert(sizeof(ComputeShaderProgram) == 24 and offsetof(ComputeShaderProgram, load_def) == 8);
    static_assert(sizeof(ComputeShader) == 32 and offsetof(ComputeShader, prog) == 8);
    static_assert(sizeof(GfxVertexShaderLoadDef) == 24 and offsetof(GfxVertexShaderLoadDef, micro_code_crc) == 16);
    static_assert(sizeof(MaterialVertexShaderProgram) == 32 and offsetof(MaterialVertexShaderProgram, load_def) == 8);
    static_assert(sizeof(MaterialVertexShader) == 40 and offsetof(MaterialVertexShader, prog) == 8);
    static_assert(sizeof(MaterialStreamRouting) == 3 and offsetof(MaterialStreamRouting, mask) == 2);
    static_assert(sizeof(MaterialVertexStreamRouting) == 2088 and offsetof(MaterialVertexStreamRouting, decl) == 96);
    static_assert(sizeof(MaterialVertexDeclaration) == 2104 and offsetof(MaterialVertexDeclaration, routing) == 16);
    static_assert(sizeof(GfxHullShaderLoadDef) == 16 and offsetof(GfxHullShaderLoadDef, load_for_renderer) == 12);
    static_assert(sizeof(MaterialHullShaderProgram) == 24 and offsetof(MaterialHullShaderProgram, load_def) == 8);
    static_assert(sizeof(MaterialHullShader) == 32 and offsetof(MaterialHullShader, prog) == 8);
    static_assert(sizeof(GfxDomainShaderLoadDef) == 16 and offsetof(GfxDomainShaderLoadDef, load_for_renderer) == 12);
    static_assert(sizeof(MaterialDomainShaderProgram) == 24 and offsetof(MaterialDomainShaderProgram, load_def) == 8);
    static_assert(sizeof(MaterialDomainShader) == 32 and offsetof(MaterialDomainShader, prog) == 8);
    static_assert(sizeof(GfxPixelShaderLoadDef) == 24 and offsetof(GfxPixelShaderLoadDef, micro_code_crc) == 16);
    static_assert(sizeof(MaterialPixelShaderProgram) == 32 and offsetof(MaterialPixelShaderProgram, load_def) == 8);
    static_assert(sizeof(MaterialPixelShader) == 40 and offsetof(MaterialPixelShader, prog) == 8);
    static_assert(sizeof(MaterialArgumentCodeConst) == 4 and offsetof(MaterialArgumentCodeConst, row_count) == 3);
    static_assert(sizeof(MaterialArgumentDef) == 8);
    static_assert(sizeof(MaterialShaderArgument) == 16 and offsetof(MaterialShaderArgument, u) == 8);
    static_assert(sizeof(MaterialPass) == 72 and offsetof(MaterialPass, args) == 64);
    static_assert(sizeof(MaterialTechniqueHeader) == 16 and offsetof(MaterialTechniqueHeader, pass_count) == 10);
    static_assert(sizeof(MaterialTechnique) == 88 and offsetof(MaterialTechnique, pass_array) == 16);
    static_assert(sizeof(MaterialTechniqueSet) == 3312 and offsetof(MaterialTechniqueSet, techniques) == 16);
    static_assert(sizeof(GfxImageLoadDef) == 20 and offsetof(GfxImageLoadDef, data) == 16);
    static_assert(sizeof(GfxTexture) == 24 and offsetof(GfxTexture, shader_view_alternate) == 16);
    static_assert(sizeof(Picmip) == 2);
    static_assert(sizeof(GfxImageStreamLevelCountAndSize) == 4);
    static_assert(sizeof(GfxImageStreamData) == 8 and offsetof(GfxImageStreamData, level_count_and_size) == 4);
    static_assert(sizeof(GfxImage) == 104 and offsetof(GfxImage, name) == 96);
    static_assert(sizeof(GfxColorFloat) == 16);
    static_assert(sizeof(GfxLightImage) == 16 and offsetof(GfxLightImage, sampler_state) == 8);
    static_assert(sizeof(GfxLightDef) == 48 and offsetof(GfxLightDef, lmap_lookup_start) == 40);
    static_assert(sizeof(WaterWritable) == 4);
    static_assert(sizeof(Water) == 88 and offsetof(Water, staging_image) == 80);
    static_assert(sizeof(MaterialTextureDefInfo) == 8);
    static_assert(sizeof(MaterialTextureDef) == 16 and offsetof(MaterialTextureDef, u) == 8);
    static_assert(sizeof(MaterialConstantDef) == 32 and offsetof(MaterialConstantDef, literal) == 16);
    static_assert(sizeof(GfxStatebitsFlags) == 12 and offsetof(GfxStatebitsFlags, loadbit2) == 8);
    static_assert(sizeof(GfxStateBitsRaw) == 12);
    static_assert(sizeof(GfxStateBits) == 28 and offsetof(GfxStateBits, rasterizer_state) == 25);
    static_assert(
        sizeof(MaterialConstantBufferDef) == 128 and offsetof(MaterialConstantBufferDef, ps_constant_buffer) == 120
    );
    static_assert(sizeof(Material) == 936 and offsetof(Material, sub_materials) == 928);
    static_assert(sizeof(XAnimDynamicFrames) == 8);
    static_assert(sizeof(XAnimDynamicIndices) == 2);
    static_assert(sizeof(XAnimPartTransFrames) == 40 and offsetof(XAnimPartTransFrames, indices) == 32);
    static_assert(sizeof(XAnimPartTransData) == 40);
    static_assert(sizeof(XAnimPartTrans) == 48 and offsetof(XAnimPartTrans, u) == 8);
    static_assert(
        sizeof(XAnimDeltaPartQuatDataFrames2) == 16 and offsetof(XAnimDeltaPartQuatDataFrames2, indices) == 8
    );
    static_assert(sizeof(XAnimDeltaPartQuatData2) == 16);
    static_assert(sizeof(XAnimDeltaPartQuat2) == 24 and offsetof(XAnimDeltaPartQuat2, u) == 8);
    static_assert(sizeof(XAnimDeltaPartQuatDataFrames) == 16 and offsetof(XAnimDeltaPartQuatDataFrames, indices) == 8);
    static_assert(sizeof(XAnimDeltaPartQuatData) == 16);
    static_assert(sizeof(XAnimDeltaPartQuat) == 24 and offsetof(XAnimDeltaPartQuat, u) == 8);
    static_assert(sizeof(XAnimDeltaPart) == 24 and offsetof(XAnimDeltaPart, quat) == 16);
    static_assert(sizeof(XAnimIndices) == 8);
    static_assert(sizeof(XAnimNotifyInfo) == 8 and offsetof(XAnimNotifyInfo, time) == 4);
    static_assert(sizeof(XAnimParts) == 136 and offsetof(XAnimParts, delta_part) == 128);
    static_assert(sizeof(DObjAnimMat) == 32 and offsetof(DObjAnimMat, trans_weight) == 28);
    static_assert(sizeof(ReactiveMotionModelPart) == 16 and offsetof(ReactiveMotionModelPart, stiffness) == 12);
    static_assert(sizeof(XSurfaceCollisionAabb) == 12 and offsetof(XSurfaceCollisionAabb, maxs) == 6);
    static_assert(sizeof(XSurfaceCollisionNode) == 16 and offsetof(XSurfaceCollisionNode, child_count) == 14);
    static_assert(sizeof(XSurfaceCollisionLeaf) == 2);
    static_assert(sizeof(XSurfaceCollisionTree) == 56 and offsetof(XSurfaceCollisionTree, leafs) == 48);
    static_assert(sizeof(XRigidVertList) == 16 and offsetof(XRigidVertList, collision_tree) == 8);
    static_assert(sizeof(PackedUnitVec) == 4);
    static_assert(sizeof(PackedTexCoords) == 4);
    static_assert(sizeof(GfxColor) == 4);
    static_assert(
        sizeof(GfxQuantizedNoColorMotionVertex) == 24 and offsetof(GfxQuantizedNoColorMotionVertex, piece_index) == 20
    );
    static_assert(sizeof(GfxQuantizedNoColorVertex) == 20 and offsetof(GfxQuantizedNoColorVertex, tex_coord) == 16);
    static_assert(sizeof(GfxQuantizedVertex) == 24 and offsetof(GfxQuantizedVertex, color) == 20);
    static_assert(sizeof(GfxQuantizedMotionVertex) == 24 and offsetof(GfxQuantizedMotionVertex, piece_index) == 20);
    static_assert(sizeof(GfxPackedVertex) == 32 and offsetof(GfxPackedVertex, tangent) == 28);
    static_assert(sizeof(GfxPackedMotionVertex) == 32 and offsetof(GfxPackedMotionVertex, tangent) == 28);
    static_assert(sizeof(GfxVertexUnion0) == 8);
    static_assert(sizeof(Face) == 6 and offsetof(Face, v3) == 4);
    static_assert(sizeof(XSubdivRigidVertList) == 16 and offsetof(XSubdivRigidVertList, regular_patch_count) == 12);
    static_assert(
        sizeof(XSurfaceSubdivLevel) == 232 and offsetof(XSurfaceSubdivLevel, regular_patch_cones_view) == 224
    );
    static_assert(sizeof(GfxSubdivCache) == 24 and offsetof(GfxSubdivCache, subdiv_cache_view) == 16);
    static_assert(sizeof(XSurfaceSubdivInfo) == 56 and offsetof(XSurfaceSubdivInfo, cache) == 32);
    static_assert(sizeof(BlendVertsUnknown) == 32 and offsetof(BlendVertsUnknown, blend_vert_count_index) == 30);
    static_assert(sizeof(XSurface) == 232 and offsetof(XSurface, part_bits) == 196);
    static_assert(sizeof(XModelSurfs) == 56 and offsetof(XModelSurfs, part_bits) == 20);
    static_assert(sizeof(XModelLodInfo) == 64 and offsetof(XModelLodInfo, unknown_3d) == 61);
    static_assert(sizeof(XModelCollSurf) == 36 and offsetof(XModelCollSurf, surf_flags) == 32);
    static_assert(sizeof(XBoneInfo) == 28 and offsetof(XBoneInfo, radius_squared_as_int) == 24);
    static_assert(sizeof(Cplane) == 20 and offsetof(Cplane, type) == 16);
    static_assert(sizeof(Cbrushside) == 16 and offsetof(Cbrushside, edge_count) == 11);
    static_assert(sizeof(Cbrush) == 48 and offsetof(Cbrush, edge_count) == 42);
    static_assert(sizeof(BrushWrapper) == 88 and offsetof(BrushWrapper, planes) == 80);
    static_assert(sizeof(PhysGeomInfo) == 72 and offsetof(PhysGeomInfo, bounds) == 48);
    static_assert(sizeof(PhysMass) == 36 and offsetof(PhysMass, products_of_inertia) == 24);
    static_assert(sizeof(PhysCollmap) == 88 and offsetof(PhysCollmap, bounds) == 60);
    static_assert(sizeof(XModelAngle) == 8 and offsetof(XModelAngle, base) == 6);
    static_assert(sizeof(XModelTagPos) == 12 and offsetof(XModelTagPos, z) == 8);
    static_assert(sizeof(XModel) == 600 and offsetof(XModel, subdiv_radius) == 596);
    static_assert(sizeof(SoundAliasFlagsPacked) == 4);
    static_assert(sizeof(SoundAliasFlags) == 4);
    static_assert(sizeof(RiffAudioInfo) == 24 and offsetof(RiffAudioInfo, format) == 22);
    static_assert(sizeof(XA2Sound) == 48 and offsetof(XA2Sound, seek_table_size) == 44);
    static_assert(sizeof(LoadedSound) == 56 and offsetof(LoadedSound, sound) == 8);
    static_assert(sizeof(StreamFileNameRaw) == 16 and offsetof(StreamFileNameRaw, name) == 8);
    static_assert(sizeof(StreamFileNamePacked) == 16 and offsetof(StreamFileNamePacked, length) == 8);
    static_assert(sizeof(StreamFileInfo) == 16);
    static_assert(sizeof(StreamFileName) == 24 and offsetof(StreamFileName, info) == 8);
    static_assert(sizeof(StreamedSound) == 32 and offsetof(StreamedSound, total_msec) == 24);
    static_assert(sizeof(PrimedSound) == 48 and offsetof(PrimedSound, primed_crc) == 40);
    static_assert(sizeof(SoundFileRef) == 48);
    static_assert(sizeof(SoundFile) == 56 and offsetof(SoundFile, u) == 8);
    static_assert(sizeof(SndCurve) == 152 and offsetof(SndCurve, knots) == 20);
    static_assert(sizeof(SpeakerLevels) == 16 and offsetof(SpeakerLevels, levels) == 8);
    static_assert(sizeof(ChannelMap) == 100 and offsetof(ChannelMap, speakers) == 4);
    static_assert(sizeof(SpeakerMap) == 416 and offsetof(SpeakerMap, channel_maps) == 16);
    static_assert(sizeof(OcclusionShape) == 32 and offsetof(OcclusionShape, occluded_volume) == 28);
    static_assert(sizeof(DopplerPreset) == 32 and offsetof(DopplerPreset, smoothing) == 24);
    static_assert(sizeof(SndAlias) == 200 and offsetof(SndAlias, doppler_preset) == 192);
    static_assert(sizeof(SndAliasList) == 24 and offsetof(SndAliasList, count) == 16);
    static_assert(sizeof(ComPrimaryLight) == 120 and offsetof(ComPrimaryLight, def_name) == 112);
    static_assert(sizeof(ComPrimaryLightEnv) == 10 and offsetof(ComPrimaryLightEnv, num_indices) == 8);
    static_assert(sizeof(ComWorld) == 40 and offsetof(ComWorld, primary_light_envs) == 32);
    static_assert(sizeof(GGlassPiece) == 12 and offsetof(GGlassPiece, impact_pos) == 9);
    static_assert(sizeof(GGlassName) == 24 and offsetof(GGlassName, piece_indices) == 16);
    static_assert(sizeof(GGlassData) == 144 and offsetof(GGlassData, unknown_20) == 32);
    static_assert(sizeof(GlassWorld) == 16 and offsetof(GlassWorld, g_glass_data) == 8);
    static_assert(sizeof(TriggerModel) == 8 and offsetof(TriggerModel, first_hull) == 6);
    static_assert(sizeof(TriggerHull) == 32 and offsetof(TriggerHull, first_slab) == 30);
    static_assert(sizeof(TriggerSlab) == 20 and offsetof(TriggerSlab, half_size) == 16);
    static_assert(sizeof(MapTriggers) == 48 and offsetof(MapTriggers, slabs) == 40);
    static_assert(sizeof(ClientTriggerAabbNode) == 28 and offsetof(ClientTriggerAabbNode, child_count) == 26);
    static_assert(sizeof(ClientTriggers) == 136 and offsetof(ClientTriggers, npc_triggers) == 128);
    static_assert(sizeof(ClientTriggerBlendNode) == 28 and offsetof(ClientTriggerBlendNode, trigger_b) == 26);
    static_assert(sizeof(ClientTriggerBlend) == 16 and offsetof(ClientTriggerBlend, blend_nodes) == 8);
    static_assert(sizeof(SpawnPointEntityRecord) == 40 and offsetof(SpawnPointEntityRecord, angles) == 28);
    static_assert(sizeof(SpawnPointRecordList) == 16 and offsetof(SpawnPointRecordList, spawns) == 8);
    static_assert(sizeof(SplinePointEntityRecord) == 72 and offsetof(SplinePointEntityRecord, tangent_quadratic) == 64);
    static_assert(sizeof(SplinePointRecordList) == 16 and offsetof(SplinePointRecordList, spline_points) == 8);
    static_assert(sizeof(SplineRecordList) == 16 and offsetof(SplineRecordList, splines) == 8);
    static_assert(sizeof(MapEnts) == 256 and offsetof(MapEnts, spline_list) == 240);
    static_assert(sizeof(FxGlassDef) == 120 and offsetof(FxGlassDef, is_opaque) == 116);
    static_assert(sizeof(FxSpatialFrame) == 28 and offsetof(FxSpatialFrame, origin) == 16);
    static_assert(sizeof(FxGlassPiecePlacement) == 32 and offsetof(FxGlassPiecePlacement, radius) == 28);
    static_assert(sizeof(FxGlassPiecePlace) == 32);
    static_assert(sizeof(FxGlassPieceState) == 32 and offsetof(FxGlassPieceState, area_x2) == 28);
    static_assert(sizeof(FxGlassPieceDynamics) == 48 and offsetof(FxGlassPieceDynamics, avel) == 36);
    static_assert(sizeof(FxGlassVertex) == 4 and offsetof(FxGlassVertex, y) == 2);
    static_assert(sizeof(FxGlassHoleHeader) == 4 and offsetof(FxGlassHoleHeader, unknown_3) == 3);
    static_assert(sizeof(FxGlassCrackHeader) == 4 and offsetof(FxGlassCrackHeader, end_vert_index) == 3);
    static_assert(sizeof(FxGlassGeometryData) == 4);
    static_assert(sizeof(FxGlassInitPieceState) == 56 and offsetof(FxGlassInitPieceState, unknown_35) == 53);
    static_assert(sizeof(FxGlassSystem) == 168 and offsetof(FxGlassSystem, last_piece_deletion_time) == 160);
    static_assert(sizeof(FxWorld) == 176 and offsetof(FxWorld, glass_sys) == 8);
    static_assert(sizeof(GfxSky) == 32 and offsetof(GfxSky, sky_sampler_state) == 24);
    static_assert(sizeof(GfxWorldDpvsPlanes) == 32 and offsetof(GfxWorldDpvsPlanes, scene_ent_cell_bits) == 24);
    static_assert(sizeof(GfxCellTreeCount) == 4);
    static_assert(sizeof(GfxAabbTree) == 56 and offsetof(GfxAabbTree, children_offset) == 48);
    static_assert(sizeof(GfxCellTree) == 8);
    static_assert(sizeof(GfxPortalWritable) == 24 and offsetof(GfxPortalWritable, queued_parent) == 16);
    static_assert(sizeof(DpvsPlane) == 16);
    static_assert(sizeof(GfxPortal) == 80 and offsetof(GfxPortal, hull_axis) == 56);
    static_assert(sizeof(GfxCell) == 72 and offsetof(GfxCell, reflection_probe_references) == 64);
    static_assert(sizeof(GfxReflectionProbeVolumeData) == 96);
    static_assert(sizeof(GfxReflectionProbe) == 32 and offsetof(GfxReflectionProbe, probe_volume_count) == 24);
    static_assert(sizeof(GfxReflectionProbeReferenceOrigin) == 12);
    static_assert(sizeof(GfxReflectionProbeReference) == 1);
    static_assert(sizeof(GfxLightmapArray) == 16 and offsetof(GfxLightmapArray, secondary) == 8);
    static_assert(sizeof(GfxWorldVertex) == 44 and offsetof(GfxWorldVertex, tangent) == 40);
    static_assert(sizeof(GfxWorldVertexData) == 16 and offsetof(GfxWorldVertexData, world_vb) == 8);
    static_assert(sizeof(GfxWorldVertexLayerData) == 16 and offsetof(GfxWorldVertexLayerData, layer_vb) == 8);
    static_assert(sizeof(GfxWorldDraw) == 176 and offsetof(GfxWorldDraw, index_buffer) == 168);
    static_assert(sizeof(GfxLightGridEntry) == 8 and offsetof(GfxLightGridEntry, needs_trace) == 7);
    static_assert(sizeof(GfxLightGridColors) == 168);
    static_assert(sizeof(GfxLightGridColorsHDR) == 672);
    static_assert(sizeof(GfxLightGridTree) == 80 and offsetof(GfxLightGridTree, p_leaf_table) == 72);
    static_assert(sizeof(GfxLightGrid) == 1568 and offsetof(GfxLightGrid, tree) == 1488);
    static_assert(sizeof(GfxBrushModelWritable) == 24);
    static_assert(sizeof(GfxBrushModel) == 60 and offsetof(GfxBrushModel, surface_count) == 56);
    static_assert(sizeof(MaterialMemory) == 16 and offsetof(MaterialMemory, memory) == 8);
    static_assert(sizeof(Sunflare) == 112 and offsetof(Sunflare, sun_fx_position) == 96);
    static_assert(sizeof(XModelDrawInfo) == 4 and offsetof(XModelDrawInfo, surf_id) == 2);
    static_assert(sizeof(GfxSceneDynModel) == 6 and offsetof(GfxSceneDynModel, dyn_ent_id) == 4);
    static_assert(sizeof(BModelDrawInfo) == 2);
    static_assert(sizeof(GfxSceneDynBrush) == 4 and offsetof(GfxSceneDynBrush, dyn_ent_id) == 2);
    static_assert(sizeof(GfxShadowGeometry) == 24 and offsetof(GfxShadowGeometry, smodel_index) == 16);
    static_assert(sizeof(GfxLightRegionAxis) == 20 and offsetof(GfxLightRegionAxis, half_size) == 16);
    static_assert(sizeof(GfxLightRegionHull) == 88 and offsetof(GfxLightRegionHull, axis) == 80);
    static_assert(sizeof(GfxLightRegion) == 16 and offsetof(GfxLightRegion, hulls) == 8);
    static_assert(sizeof(GfxStaticModelInst) == 36 and offsetof(GfxStaticModelInst, lighting_origin) == 24);
    static_assert(sizeof(SrfTriangles) == 20 and offsetof(SrfTriangles, base_index) == 16);
    static_assert(
        sizeof(GfxSurfaceLightingAndFlagsFields) == 8 and offsetof(GfxSurfaceLightingAndFlagsFields, unused) == 5
    );
    static_assert(sizeof(GfxSurfaceLightingAndFlags) == 8);
    static_assert(sizeof(GfxSurface) == 40 and offsetof(GfxSurface, laf) == 32);
    static_assert(sizeof(GfxSurfaceBounds) == 36 and offsetof(GfxSurfaceBounds, flags) == 35);
    static_assert(sizeof(GfxPackedPlacement) == 52 and offsetof(GfxPackedPlacement, scale) == 48);
    static_assert(
        sizeof(GfxStaticModelVertexLighting) == 20
        and offsetof(GfxStaticModelVertexLighting, highlight_color_float16) == 12
    );
    static_assert(
        sizeof(GfxStaticModelVertexLightingInfo) == 56
        and offsetof(GfxStaticModelVertexLightingInfo, num_lighting_values) == 52
    );
    static_assert(
        sizeof(GfxStaticModelLightmapInfo) == 20 and offsetof(GfxStaticModelLightmapInfo, lightmap_index) == 16
    );
    static_assert(sizeof(GfxStaticModelDrawInst) == 176 and offsetof(GfxStaticModelDrawInst, sun_shadow_flags) == 168);
    static_assert(sizeof(GfxWorldDpvsStatic) == 280 and offsetof(GfxWorldDpvsStatic, usage_count) == 272);
    static_assert(sizeof(GfxWorldDpvsDynamic) == 80 and offsetof(GfxWorldDpvsDynamic, dyn_ent_vis_data) == 32);
    static_assert(sizeof(GfxHeroOnlyLight) == 68 and offsetof(GfxHeroOnlyLight, exponent) == 64);
    static_assert(sizeof(GfxWorld) == 2608 and offsetof(GfxWorld, umbra_tome_ptr) == 2600);
    static_assert(sizeof(ClipMaterial) == 16 and offsetof(ClipMaterial, contents) == 12);
    static_assert(sizeof(CLeafBrushNodeLeaf) == 8);
    static_assert(sizeof(CLeafBrushNodeChildren) == 12 and offsetof(CLeafBrushNodeChildren, child_offset) == 8);
    static_assert(sizeof(CLeafBrushNodeData) == 16);
    static_assert(sizeof(CLeafBrushNode) == 24 and offsetof(CLeafBrushNode, data) == 8);
    static_assert(sizeof(ClipInfo) == 128 and offsetof(ClipInfo, brush_contents) == 120);
    static_assert(sizeof(CStaticModel) == 80 and offsetof(CStaticModel, abs_bounds) == 56);
    static_assert(sizeof(CNode) == 16 and offsetof(CNode, children) == 8);
    static_assert(sizeof(CLeaf) == 40 and offsetof(CLeaf, leaf_brush_node) == 36);
    static_assert(sizeof(CollisionBorder) == 28 and offsetof(CollisionBorder, length) == 24);
    static_assert(sizeof(CollisionPartition) == 16 and offsetof(CollisionPartition, borders) == 8);
    static_assert(sizeof(CollisionAabbTreeIndex) == 4);
    static_assert(sizeof(CollisionAabbTree) == 32 and offsetof(CollisionAabbTree, u) == 28);
    static_assert(sizeof(Cmodel) == 80 and offsetof(Cmodel, leaf) == 40);
    static_assert(sizeof(Stage) == 24 and offsetof(Stage, sun_primary_light_index) == 22);
    static_assert(sizeof(SModelAabbNode) == 28 and offsetof(SModelAabbNode, child_count) == 26);
    static_assert(sizeof(GfxPlacement) == 28 and offsetof(GfxPlacement, origin) == 16);
    static_assert(sizeof(DynEntityHingeDef) == 44 and offsetof(DynEntityHingeDef, friction) == 40);
    static_assert(sizeof(DynEntityLinkToDef) == 28 and offsetof(DynEntityLinkToDef, angle_offset) == 16);
    static_assert(sizeof(DynEntityDef) == 120 and offsetof(DynEntityDef, contents) == 116);
    static_assert(sizeof(DynEntityPose) == 32 and offsetof(DynEntityPose, radius) == 28);
    static_assert(sizeof(Hinge) == 72 and offsetof(Hinge, center_of_mass_rel_to_axis_origin_at_angle_zero) == 56);
    static_assert(sizeof(DynEntityClient) == 40 and offsetof(DynEntityClient, contents) == 32);
    static_assert(sizeof(DynEntityColl) == 20 and offsetof(DynEntityColl, link_maxs) == 12);
    static_assert(
        sizeof(ScriptableEventStateChangeDef) == 6 and offsetof(ScriptableEventStateChangeDef, delay_max) == 4
    );
    static_assert(sizeof(ScriptableEventModelDef) == 8);
    static_assert(sizeof(ScriptableEventFxDef) == 16 and offsetof(ScriptableEventFxDef, tag_use_angles) == 15);
    static_assert(sizeof(ScriptableEventSoundDef) == 16 and offsetof(ScriptableEventSoundDef, looping) == 8);
    static_assert(
        sizeof(ScriptableEventAnimationDef) == 24 and offsetof(ScriptableEventAnimationDef, blend_time) == 20
    );
    static_assert(sizeof(ScriptableEventExplodeDef) == 12 and offsetof(ScriptableEventExplodeDef, ai_avoid) == 10);
    static_assert(sizeof(ScriptableEventHealthDef) == 8 and offsetof(ScriptableEventHealthDef, stream_index) == 6);
    static_assert(
        sizeof(ScriptableEventPhysicsDef) == 16 and offsetof(ScriptableEventPhysicsDef, bullet_force_scale) == 14
    );
    static_assert(
        sizeof(ScriptableEventLightSettingsDef) == 32
        and offsetof(ScriptableEventLightSettingsDef, transition_time_max) == 26
    );
    static_assert(
        sizeof(ScriptableEventSunlightSettingsDef) == 22
        and offsetof(ScriptableEventSunlightSettingsDef, transition_time_max) == 20
    );
    static_assert(sizeof(ScriptableEventShakeDef) == 32 and offsetof(ScriptableEventShakeDef, flags) == 26);
    static_assert(sizeof(ScriptableEventDataUnion) == 32);
    static_assert(sizeof(ScriptableEventDef) == 40 and offsetof(ScriptableEventDef, data) == 8);
    static_assert(sizeof(ScriptableStateDef) == 24 and offsetof(ScriptableStateDef, max_health) == 20);
    static_assert(
        sizeof(ScriptablePartDef) == 16 and offsetof(ScriptablePartDef, event_stream_next_change_time_index) == 15
    );
    static_assert(sizeof(ScriptableNotetrackFxDef) == 16 and offsetof(ScriptableNotetrackFxDef, use_angles) == 12);
    static_assert(sizeof(ScriptableNotetrackSoundDef) == 8);
    static_assert(sizeof(ScriptableNotetrackDataUnion) == 16);
    static_assert(sizeof(ScriptableNotetrackDef) == 24 and offsetof(ScriptableNotetrackDef, data) == 8);
    static_assert(sizeof(ScriptableDef) == 64 and offsetof(ScriptableDef, event_constants_size) == 58);
    static_assert(sizeof(ScriptableInstancePartState) == 4 and offsetof(ScriptableInstancePartState, state_index) == 3);
    static_assert(sizeof(ScriptableInstance) == 120 and offsetof(ScriptableInstance, linked_object) == 118);
    static_assert(sizeof(ScriptableAnimationEntry) == 16 and offsetof(ScriptableAnimationEntry, runtime_buf) == 8);
    static_assert(sizeof(ScriptableMapEnts) == 48 and offsetof(ScriptableMapEnts, replicated_instance_count) == 40);
    static_assert(sizeof(ClipMap) == 640 and offsetof(ClipMap, unknown_214) == 532);
    static_assert(sizeof(Glyph) == 24 and offsetof(Glyph, t1) == 20);
    static_assert(sizeof(Font) == 40 and offsetof(Font, glyphs) == 32);
    static_assert(sizeof(LocalizeEntry) == 16 and offsetof(LocalizeEntry, name) == 8);
    static_assert(sizeof(FxFloatRange) == 8 and offsetof(FxFloatRange, amplitude) == 4);
    static_assert(sizeof(FxSpawnDefLooping) == 8 and offsetof(FxSpawnDefLooping, count) == 4);
    static_assert(sizeof(FxIntRange) == 8 and offsetof(FxIntRange, amplitude) == 4);
    static_assert(sizeof(FxSpawnDefOneShot) == 8);
    static_assert(sizeof(FxSpawnDef) == 8);
    static_assert(sizeof(FxElemAtlas) == 8 and offsetof(FxElemAtlas, entry_count) == 6);
    static_assert(sizeof(FxEffectDefRef) == 8);
    static_assert(sizeof(FxElemVec3Range) == 24 and offsetof(FxElemVec3Range, amplitude) == 12);
    static_assert(sizeof(FxElemVelStateInFrame) == 48 and offsetof(FxElemVelStateInFrame, total_delta) == 24);
    static_assert(sizeof(FxElemVelStateSample) == 96 and offsetof(FxElemVelStateSample, world) == 48);
    static_assert(sizeof(FxElemVisualState) == 40 and offsetof(FxElemVisualState, scale) == 36);
    static_assert(sizeof(FxElemVisStateSample) == 80 and offsetof(FxElemVisStateSample, amplitude) == 40);
    static_assert(
        sizeof(FxParticleSimAnimationHeader) == 56
        and offsetof(FxParticleSimAnimationHeader, sort_particles_at_runtime) == 53
    );
    static_assert(
        sizeof(FxParticleSimAnimationParticleData) == 32
        and offsetof(FxParticleSimAnimationParticleData, next_color_table_index) == 30
    );
    static_assert(
        sizeof(FxParticleSimAnimationFrame) == 8 and offsetof(FxParticleSimAnimationFrame, num_active_particles) == 4
    );
    static_assert(sizeof(FxParticleSimAnimation) == 96 and offsetof(FxParticleSimAnimation, color_table) == 88);
    static_assert(sizeof(FxElemVisuals) == 8);
    static_assert(sizeof(FxElemMarkVisuals) == 24);
    static_assert(sizeof(FxElemDefVisuals) == 8);
    static_assert(sizeof(FxTrailVertex) == 24 and offsetof(FxTrailVertex, tex_coord) == 16);
    static_assert(sizeof(FxTrailDef) == 48 and offsetof(FxTrailDef, inds) == 40);
    static_assert(sizeof(FxSparkFountainDef) == 52 and offsetof(FxSparkFountainDef, boost_factor) == 48);
    static_assert(sizeof(FxSpotLightDef) == 24 and offsetof(FxSpotLightDef, exponent) == 20);
    static_assert(sizeof(FxFlareDef) == 112 and offsetof(FxFlareDef, src_cos_scale) == 104);
    static_assert(sizeof(FxElemExtendedDefPtr) == 8);
    static_assert(sizeof(FxElemDef) == 312 and offsetof(FxElemDef, lit_unlit_blend_factor) == 308);
    static_assert(sizeof(FxEffectDef) == 64 and offsetof(FxEffectDef, elem_defs) == 56);
    static_assert(sizeof(StateTimers) == 204 and offsetof(StateTimers, slide_out_time) == 200);
    static_assert(sizeof(ADSOverlay) == 56 and offsetof(ADSOverlay, height_splitscreen) == 48);
    static_assert(sizeof(TracerDef) == 120 and offsetof(TracerDef, colors) == 40);
    static_assert(sizeof(AddonMapEnts) == 104 and offsetof(AddonMapEnts, models) == 96);
    static_assert(sizeof(WeaponDef) == 2712 and offsetof(WeaponDef, stow_offset_model) == 2704);
    static_assert(sizeof(AttAmmoGeneral) == 32 and offsetof(AttAmmoGeneral, armor_piercing) == 25);
    static_assert(sizeof(AttSight) == 9 and offsetof(AttSight, use_dual_fov) == 8);
    static_assert(sizeof(AttReload) == 2 and offsetof(AttReload, segmented_reload) == 1);
    static_assert(sizeof(AttAddOns) == 3 and offsetof(AttAddOns, riot_shield) == 2);
    static_assert(sizeof(AttGeneral) == 40 and offsetof(AttGeneral, ads_move_speed_scale) == 36);
    static_assert(sizeof(AttAimAssist) == 12 and offsetof(AttAimAssist, aim_assist_range_ads) == 8);
    static_assert(sizeof(AttAmmunition) == 24 and offsetof(AttAmmunition, reload_start_add) == 20);
    static_assert(sizeof(AttDamage) == 28 and offsetof(AttDamage, min_player_damage) == 24);
    static_assert(sizeof(AttLocationDamage) == 76 and offsetof(AttLocationDamage, loc_gun) == 72);
    static_assert(sizeof(AttIdleSettings) == 24 and offsetof(AttIdleSettings, ads_idle_lerp_time) == 20);
    static_assert(sizeof(AttADSSettings) == 64 and offsetof(AttADSSettings, ads_fire_anim_frac) == 60);
    static_assert(
        sizeof(AttScopeDriftSettings) == 24 and offsetof(AttScopeDriftSettings, f_scope_drift_unsteady_factor) == 20
    );
    static_assert(sizeof(AttHipSpread) == 48 and offsetof(AttHipSpread, hip_spread_prone_decay) == 44);
    static_assert(sizeof(AttGunKick) == 88 and offsetof(AttGunKick, ads_gun_kick_static_decay) == 84);
    static_assert(sizeof(AttViewKick) == 48 and offsetof(AttViewKick, ads_view_kick_center_speed) == 44);
    static_assert(sizeof(AttADSOverlay) == 64 and offsetof(AttADSOverlay, outline_enemies) == 59);
    static_assert(sizeof(AttUI) == 32 and offsetof(AttUI, ammo_counter_clip) == 24);
    static_assert(sizeof(AttRumbles) == 16 and offsetof(AttRumbles, melee_impact_rumble) == 8);
    static_assert(sizeof(AttProjectile) == 144 and offsetof(AttProjectile, proj_ignition_sound) == 136);
    static_assert(sizeof(WeaponAttachment) == 280 and offsetof(WeaponAttachment, share_ammo_with_alt) == 277);
    static_assert(sizeof(AnimOverrideEntry) == 40 and offsetof(AnimOverrideEntry, alt_time) == 32);
    static_assert(sizeof(SoundOverrideEntry) == 32 and offsetof(SoundOverrideEntry, sound_type) == 24);
    static_assert(sizeof(FXOverrideEntry) == 32 and offsetof(FXOverrideEntry, fx_type) == 24);
    static_assert(sizeof(ReloadStateTimerEntry) == 16 and offsetof(ReloadStateTimerEntry, reload_start_add_time) == 12);
    static_assert(
        sizeof(NoteTrackToSoundEntry) == 24 and offsetof(NoteTrackToSoundEntry, notetrack_sound_map_values) == 16
    );
    static_assert(sizeof(WeaponCompleteDef) == 296 and offsetof(WeaponCompleteDef, sz_adsr_base_setting) == 288);
    static_assert(sizeof(RawFile) == 24 and offsetof(RawFile, buffer) == 16);
    static_assert(sizeof(LuaFile) == 24 and offsetof(LuaFile, buffer) == 16);
    static_assert(sizeof(ScriptFile) == 40 and offsetof(ScriptFile, bytecode) == 32);
    static_assert(sizeof(StringTableCell) == 16 and offsetof(StringTableCell, hash) == 8);
    static_assert(sizeof(StringTable) == 24 and offsetof(StringTable, values) == 16);
    static_assert(sizeof(StructuredDataEnumEntry) == 8 and offsetof(StructuredDataEnumEntry, index) == 4);
    static_assert(sizeof(StructuredDataEnum) == 16 and offsetof(StructuredDataEnum, entries) == 8);
    static_assert(sizeof(StructuredDataTypeUnion) == 4);
    static_assert(sizeof(StructuredDataType) == 8 and offsetof(StructuredDataType, u) == 4);
    static_assert(
        sizeof(StructuredDataStructProperty) == 20 and offsetof(StructuredDataStructProperty, validation) == 16
    );
    static_assert(sizeof(StructuredDataStruct) == 24 and offsetof(StructuredDataStruct, bit_offset) == 20);
    static_assert(
        sizeof(StructuredDataIndexedArray) == 16 and offsetof(StructuredDataIndexedArray, element_size) == 12
    );
    static_assert(sizeof(StructuredDataEnumedArray) == 16 and offsetof(StructuredDataEnumedArray, element_size) == 12);
    static_assert(sizeof(StructuredDataDef) == 88 and offsetof(StructuredDataDef, size) == 80);
    static_assert(sizeof(StructuredDataDefSet) == 24 and offsetof(StructuredDataDefSet, defs) == 16);
    static_assert(sizeof(NetConstStrings) == 32 and offsetof(NetConstStrings, string_list) == 24);
    static_assert(sizeof(PathnodeYaworient) == 12 and offsetof(PathnodeYaworient, local_forward) == 4);
    static_assert(sizeof(PathNodeOrientation) == 12);
    static_assert(sizeof(PathNodeUseDistanceOrError) == 4);
    static_assert(sizeof(PathNodeParentUnion) == 4);
    static_assert(sizeof(Pathlink) == 12 and offsetof(Pathlink, ub_bad_place_count) == 9);
    static_assert(sizeof(PathnodeConstant) == 80 and offsetof(PathnodeConstant, links) == 72);
    static_assert(sizeof(SentientHandle) == 4 and offsetof(SentientHandle, info_index) == 2);
    static_assert(sizeof(PathnodeDynamic) == 44 and offsetof(PathnodeDynamic, recent_use_prox_time) == 40);
    static_assert(sizeof(PathNodeCostOrLink) == 4);
    static_assert(sizeof(PathnodeTransient) == 48 and offsetof(PathnodeTransient, cost_or_link) == 40);
    static_assert(sizeof(Pathnode) == 176 and offsetof(Pathnode, transient) == 128);
    static_assert(sizeof(PathnodeTreeNodes) == 16 and offsetof(PathnodeTreeNodes, nodes) == 8);
    static_assert(sizeof(PathnodeTreeInfo) == 16);
    static_assert(sizeof(PathnodeTree) == 24 and offsetof(PathnodeTree, u) == 8);
    static_assert(sizeof(PathDynamicNodeGroup) == 16 and offsetof(PathDynamicNodeGroup, node_tree) == 8);
    static_assert(sizeof(PathData) == 136 and offsetof(PathData, path_dyn_states) == 128);
    static_assert(sizeof(VehiclePhysDef) == 200 and offsetof(VehiclePhysDef, slip_yaw_torque) == 192);
    static_assert(sizeof(VehicleDef) == 1552 and offsetof(VehicleDef, sound_trigger_override_adsr) == 1550);
    static_assert(sizeof(ExtentBounds) == 24 and offsetof(ExtentBounds, maxs) == 12);
    static_assert(sizeof(VectorField) == 80 and offsetof(VectorField, unknown_48) == 72);
    static_assert(sizeof(GfxColorization) == 40 and offsetof(GfxColorization, bias) == 28);
    static_assert(sizeof(Colorization) == 48 and offsetof(Colorization, name) == 40);
    static_assert(sizeof(ColorizationSet) == 104 and offsetof(ColorizationSet, flags) == 96);
    static_assert(sizeof(GfxToneMapping) == 104 and offsetof(GfxToneMapping, adaptation_rates) == 96);
    static_assert(sizeof(ToneMapping) == 112 and offsetof(ToneMapping, name) == 104);
    static_assert(sizeof(AnimationAimSet) == 112 and offsetof(AnimationAimSet, anim_indices) == 48);
    static_assert(sizeof(AnimationEntry) == 8 and offsetof(AnimationEntry, anim_name) == 4);
    static_assert(sizeof(AnimationState) == 40 and offsetof(AnimationState, anim_indices) == 32);
    static_assert(sizeof(AnimationStateMachine) == 24 and offsetof(AnimationStateMachine, aim_sets) == 16);
    static_assert(sizeof(AnimationClass) == 88 and offsetof(AnimationClass, effect_tags) == 80);
    static_assert(sizeof(ExpressionString) == 8);
    static_assert(sizeof(OperandInternalDataUnion) == 8);
    static_assert(sizeof(Operand) == 12 and offsetof(Operand, data_type) == 8);
    static_assert(sizeof(EntryInternalData) == 12);
    static_assert(sizeof(ExpressionEntry) == 16 and offsetof(ExpressionEntry, type) == 12);
    static_assert(sizeof(UIFunctionList) == 16 and offsetof(UIFunctionList, functions) == 8);
    static_assert(sizeof(StaticDvar) == 16 and offsetof(StaticDvar, dvar_name) == 8);
    static_assert(sizeof(StaticDvarList) == 16 and offsetof(StaticDvarList, static_dvars) == 8);
    static_assert(sizeof(StringList) == 16 and offsetof(StringList, strings) == 8);
    static_assert(sizeof(ExpressionSupportingData) == 48 and offsetof(ExpressionSupportingData, ui_strings) == 32);
    static_assert(sizeof(ExpressionPersistentState) == 84 and offsetof(ExpressionPersistentState, last_result) == 36);
    static_assert(sizeof(Statement) == 112 and offsetof(Statement, persistent_state) == 24);
    static_assert(sizeof(ConditionalScript) == 16 and offsetof(ConditionalScript, event_expression) == 8);
    static_assert(sizeof(SetLocalVarData) == 16 and offsetof(SetLocalVarData, expression) == 8);
    static_assert(sizeof(EventData) == 8);
    static_assert(sizeof(MenuEventHandler) == 16 and offsetof(MenuEventHandler, event_type) == 8);
    static_assert(sizeof(MenuEventHandlerSet) == 16 and offsetof(MenuEventHandlerSet, event_handlers) == 8);
    static_assert(sizeof(ItemKeyHandler) == 24 and offsetof(ItemKeyHandler, next) == 16);
    static_assert(sizeof(MenuTransition) == 24 and offsetof(MenuTransition, end_trigger_type) == 20);
    static_assert(sizeof(MenuData) == 288 and offsetof(MenuData, priority) == 280);
    static_assert(sizeof(RectDef) == 20 and offsetof(RectDef, vert_align) == 17);
    static_assert(sizeof(WindowDef) == 176 and offsetof(WindowDef, background) == 168);
    static_assert(sizeof(ColumnInfo) == 24 and offsetof(ColumnInfo, alignment) == 20);
    static_assert(sizeof(ListBoxDef) == 472 and offsetof(ListBoxDef, element_height_exp) == 464);
    static_assert(sizeof(EditFieldDef) == 32 and offsetof(EditFieldDef, paint_offset) == 28);
    static_assert(sizeof(MultiDef) == 648 and offsetof(MultiDef, str_def) == 644);
    static_assert(sizeof(NewsTickerDef) == 12 and offsetof(NewsTickerDef, spacing) == 8);
    static_assert(sizeof(TextScrollDef) == 4);
    static_assert(sizeof(ItemDefData) == 8);
    static_assert(sizeof(ItemFloatExpression) == 16 and offsetof(ItemFloatExpression, expression) == 8);
    static_assert(sizeof(ItemDef) == 504 and offsetof(ItemDef, text_align_y_exp) == 496);
    static_assert(sizeof(MenuDef) == 200 and offsetof(MenuDef, items) == 192);
    static_assert(sizeof(MenuList) == 24 and offsetof(MenuList, menus) == 16);
    static_assert(sizeof(VehicleTrackObstacle) == 12 and offsetof(VehicleTrackObstacle, radius) == 8);
    static_assert(sizeof(VehicleTrackSector) == 72 and offsetof(VehicleTrackSector, obstacle_count) == 64);
    static_assert(sizeof(VehicleTrackSegment) == 72 and offsetof(VehicleTrackSegment, total_length) == 64);
    static_assert(sizeof(VehicleTrack) == 24 and offsetof(VehicleTrack, segment_count) == 16);
    static_assert(sizeof(FxImpactEntry) == 304 and offsetof(FxImpactEntry, flesh) == 248);
    static_assert(sizeof(FxImpactTable) == 16 and offsetof(FxImpactTable, table) == 8);
    static_assert(sizeof(SurfaceFxEntry) == 248);
    static_assert(sizeof(SurfaceFxTable) == 16 and offsetof(SurfaceFxTable, table) == 8);
    static_assert(sizeof(LbColumnDef) == 56 and offsetof(LbColumnDef, ui_cal_col_y) == 48);
    static_assert(sizeof(LeaderboardDef) == 40 and offsetof(LeaderboardDef, track_types) == 36);
    static_assert(sizeof(ReverbPreset) == 72 and offsetof(ReverbPreset, rear_level) == 68);
    static_assert(sizeof(EquipmentClothData) == 8);
    static_assert(sizeof(EquipmentWeaponRattleData) == 16 and offsetof(EquipmentWeaponRattleData, priority) == 8);
    static_assert(sizeof(EquipmentSndChance) == 12 and offsetof(EquipmentSndChance, silent_chance) == 8);
    static_assert(sizeof(EquipmentChanceMoveTypes) == 8);
    static_assert(sizeof(EquipmentChanceRattleTypes) == 8);
    static_assert(sizeof(EquipmentSoundSet) == 16 and offsetof(EquipmentSoundSet, sound_npc) == 8);
    static_assert(sizeof(EquipSoundSetMoveTypes) == 8);
    static_assert(sizeof(EquipSoundSetMantleTypes) == 224);
    static_assert(sizeof(EquipmentSoundTable) == 88 and offsetof(EquipmentSoundTable, mvmt_mantle_sound_sets) == 80);
    static_assert(
        sizeof(XAudio2FxReverbI3DL2Parameters) == 52 and offsetof(XAudio2FxReverbI3DL2Parameters, hf_reference) == 48
    );
    static_assert(sizeof(XaReverbSettings) == 56 and offsetof(XaReverbSettings, reverb_settings) == 4);
    static_assert(sizeof(SndDriverGlobals) == 24 and offsetof(SndDriverGlobals, reverb_settings) == 16);
    static_assert(sizeof(XAssetHeader) == 8);
    static_assert(sizeof(XAsset) == 16 and offsetof(XAsset, header) == 8);
    static_assert(sizeof(XAssetEntry) == 32 and offsetof(XAssetEntry, next_pool_entry) == 28);
    static_assert(sizeof(ScriptStringList) == 16 and offsetof(ScriptStringList, strings) == 8);
    static_assert(sizeof(GfxZoneTableEntry) == 8);
    static_assert(sizeof(XGfxGlobals) == 104 and offsetof(XGfxGlobals, stable_constant_buffers) == 96);
    static_assert(sizeof(XGlobals) == 8);
    static_assert(sizeof(XAssetList) == 40 and offsetof(XAssetList, globals) == 32);
    static_assert(sizeof(XFile) == 72 and offsetof(XFile, block_size) == 16);
    static_assert(sizeof(XBlock) == 16 and offsetof(XBlock, size) == 8);
    static_assert(sizeof(XZoneMemory) == 112);
    static_assert(sizeof(XZoneInfo) == 16 and offsetof(XZoneInfo, free_flags) == 12);
    static_assert(sizeof(XZoneInfoInternal) == 72 and offsetof(XZoneInfoInternal, is_base_map) == 68);
    static_assert(sizeof(DBFile) == 88 and offsetof(DBFile, name) == 24);
}
