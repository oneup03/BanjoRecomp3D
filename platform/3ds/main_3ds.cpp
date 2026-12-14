// Banjo: Recompiled, Nintendo 3DS entry point.
#include <cinttypes>
#include <cstdio>
#include <string>

extern "C" {
#include <3ds/types.h>
#include <3ds/services/hid.h>
}

#include "recomp3ds.h"
#include "recompui_stubs.h"
#include "ovl_patches.hpp"
#include "banjo_game.h"
#include "recomp_data.h"
#include "bk_settings.h"
#include "librecomp/rsp.hpp"
#include "librecomp/overlays.hpp"
#include "librecomp/game.hpp"
#include "librecomp/mods.hpp"
#include "ultramodern/ultra64.h"

extern "C" void recomp_entrypoint(uint8_t* rdram, recomp_context* ctx);
gpr get_entrypoint_address();
extern RspUcodeFunc n_aspMain;

namespace {

// A=A  B=B  L=Z  R=R  START=START; the C buttons on X (up), Y (down),
// ZL (left), ZR (right), the D-pad and the C-Stick. Banjo has no use for the
// N64 D-pad or L, but some built-in mods do: the D-pad's down for Banjo Bee
// (its bee flight), all four directions for Transform Anywhere, and L for
// Ability Anywhere (L + A), Cheats (hold L to moon jump) and Transform
// Anywhere (its "L + D-pad" mode). While one of them is on, the touch
// screen has a button for each thing a mod does (mod_touch_buttons below).
// A player who wants them on the 3DS's buttons maps those on the Controls
// page (a D-pad direction to the N64 D-pad's, ZL to N64 L).
using namespace recomp3ds;
constexpr const char* kBanjoBee = "bk_recomp_mod_banjo_bee";
constexpr const char* kTransformAnywhere = "ProxyMM_TransformAnywhere";
constexpr const char* kAbilityAnywhere = "ProxyMM_AbilityAnywhere";
constexpr const char* kCheats = "ProxyMM_Cheats";

const ButtonMap kButtons[] = {
    { KEY_A, N64_A }, { KEY_B, N64_B }, { KEY_L, N64_Z }, { KEY_R, N64_R }, { KEY_START, N64_START },
    { KEY_X | KEY_DUP, N64_CUP }, { KEY_Y | KEY_DDOWN, N64_CDOWN },
    { KEY_ZL | KEY_DLEFT, N64_CLEFT }, { KEY_ZR | KEY_DRIGHT, N64_CRIGHT },
};

// A mod option's value (an enum's index), 0 when it has none.
uint32_t mod_option(const char* mod_id, const char* option_id) {
    const recomp::config::ConfigValueVariant v = recomp::mods::get_mod_config_value(mod_id, option_id);
    if (const uint32_t* u = std::get_if<uint32_t>(&v)) return *u;
    if (const bool* b = std::get_if<bool>(&v)) return *b ? 1u : 0u;
    return 0;
}

// The touch screen's buttons: one for each thing the mods on now do, each
// pressing what that mod reads (touch_pad_set_buttons), so no button needs
// another held with it and one finger plays them all on an Old 3DS.
// - Ability Anywhere wants L held as A is pressed, then A alone (a tap
//   takes off, a hold Shock Jumps): L + A for the press, A after, so Cheats'
//   moon jump (L held) sees L only for that moment.
// - Transform Anywhere's buttons are its D-pad directions, with L for the
//   press in its "L + D-pad" mode. Its rows follow "Allowed
//   Transformations": all four, D-pad up alone (Current World: the world's
//   form; Banjo: back to Banjo), or none.
// - Banjo Bee's toggle reads D-pad down newly pressed, whatever else is
//   held: Transform's Croc / Walrus button toggles it too, and in Transform's
//   D-pad mode Bee flight also turns Banjo into the crocodile. Its "L +
//   D-pad" mode keeps Bee flight to itself.
size_t mod_touch_buttons(TouchButton* out) {
    auto on = [](const char* id) { return recomp::mods::is_mod_enabled(id); };
    size_t n = 0;
    if (on(kAbilityAnywhere)) out[n++] = { "Fly / Shock jump", N64_L | N64_A, N64_A, true };    // right column (Moon jump too): the right thumb, by A
    if (on(kCheats) && mod_option(kCheats, "moon_jump") != 0) out[n++] = { "Moon jump", N64_L, N64_L, true };
    if (on(kBanjoBee)) out[n++] = { "Bee flight", N64_DDOWN, 0 };
    if (on(kTransformAnywhere)) {
        const uint16_t l = mod_option(kTransformAnywhere, "button_mode") == 1 ? N64_L : 0;
        switch (mod_option(kTransformAnywhere, "allowed_transformations")) {
            case 0:     // All
                out[n++] = { "Washing machine", (uint16_t)(l | N64_DUP), 0 };
                out[n++] = { "Croc / Walrus", (uint16_t)(l | N64_DDOWN), 0 };
                out[n++] = { "Bee", (uint16_t)(l | N64_DLEFT), 0 };
                out[n++] = { "Termite / Pumpkin", (uint16_t)(l | N64_DRIGHT), 0 };
                break;
            case 1: out[n++] = { "Transform", (uint16_t)(l | N64_DUP), 0 }; break;        // Current World
            case 2: out[n++] = { "Back to Banjo", (uint16_t)(l | N64_DUP), 0 }; break;    // Banjo
            default: break;                                                               // None
        }
    }
    return n;
}

// The touch buttons for the mods on now: at the game's start, and whenever
// one is switched on the Mods page or one of their options changes (it
// takes effect at once).
void set_buttons() {
    TouchButton touch[kTouchButtonsMax];
    touch_pad_set_buttons(touch, mod_touch_buttons(touch));
}
void bk_on_init_3ds(uint8_t* rdram, recomp_context* ctx) {
    banjo::bk_on_init(rdram, ctx);
    set_buttons();
}
void mod_switched(const char*, bool) {
    set_buttons();
}
void mod_option_changed(const char*, const char*) {
    set_buttons();
}

const char* const kSavingNames[] = { "Off", "Notes", "Jinjos", "Both" };
const char* const kInvertNames[] = { "None", "X", "Y", "Both" };
const char* const kOffOnNames[] = { "Off", "On" };
const char* const kParticleNames[] = { "Full", "Half", "Quarter" };
const char* const kModelNames[] = { "Full", "Low" };
// The desktop's options on the 3DS menu's pages, with the desktop's defaults.
const MenuOption kOptions[] = {
    // The game turns the C-Stick's C buttons off itself while the analog
    // camera may turn (recomp_set_right_analog_suppressed).
    // Both read the C-Stick alone, which an Old 3DS hasn't: hidden there
    // (recomp_get_analog_cam_enabled also answers off there).
    { "analog_cam", "Analog camera", 0, 1, &g_bk_analog_cam, kOffOnNames, nullptr, PageControls, 1, nullptr, nullptr, true },
    { "analog_cam_speed", "Analog camera sensitivity", 1, 10, &g_bk_analog_cam_sensitivity, nullptr, nullptr, PageControls, 1, nullptr, nullptr, true },
    { "camera_invert", "Invert camera", 0, 3, &g_bk_camera_invert, kInvertNames, nullptr, PageControls },
    { "first_person_invert", "Invert first person view", 0, 3, &g_bk_first_person_invert, kInvertNames, nullptr, PageControls },
    { "fly_swim_invert", "Invert flying & swimming", 0, 3, &g_bk_fly_swim_invert, kInvertNames, nullptr, PageControls },
    { "note_saving", "Note & Jinjo saving", 0, 3, &g_bk_note_saving, kSavingNames, nullptr, PageGame },
    { "bgm_volume", "Music volume", 0, 100, &g_bk_bgm_volume, nullptr, nullptr, PageGame, 5, "%" },
    // Particle emission divided by 1, 2 or 4 (patches/particle_patches.c):
    // each particle is a draw of its own, which an Old 3DS can't afford by
    // the hundred.
    { "particles", "Particles", 0, 2, &g_bk_particles, kParticleNames, nullptr, PageGame },
    // Low: every model but the levels' own at the simplest of its levels of
    // detail, whatever the distance (patches/lod_patches.c).
    { "models", "Models", 0, 1, &g_bk_low_models, kModelNames, nullptr, PageGame },
    // Neither the level nor its objects drawn past it, a fade hiding the edge
    // (patches/culling_patches.c; Banjo-Tooie's row).
    { "level_cutoff", "Level cut-off", 0, 15000, &g_bk_level_cutoff, nullptr, nullptr, PageGame, 500, nullptr, "Off", false, 2000 },
};

// Built-in mods left out of the game modes (and off their Mods page): Exit
// to Lair returns to the original game's lair entrances, which the hacks
// rework (Nostalgia 64 replaces 60-odd of the lair's warps). No built-in mod
// replaces a function a game mode replaces (the mode would fail to load).
// The languages and their asset system replace the original game's text,
// which the game modes rework.
const char* const kModsNotInGameModes[] = {
    "ProxyMM_ExitToLair", "bk_spanish_translation", "de_v10lator_ger", "bardakoff_banjo", "bk_recomp_asset_expansion_pak",
};

// The translations (mods.list): one at a time, on the Mods page's Language
// row (GameDesc::mod_choice_*), applied at the next start: they replace the
// game's text assets as the asset cache starts. Each needs the Asset
// Expansion Pak (bk_recomp_asset_expansion_pak), which the row turns on
// with it and doesn't list. ASCII names: the menu's console font.
const char* const kLanguageIds[] = { "bk_spanish_translation", "de_v10lator_ger", "bardakoff_banjo" };
const char* const kLanguageNames[] = { "Espanol", "Deutsch", "Francais" };

// Defaults for the library's rows; settings.ini, once written, keeps what the
// player chose.
const MenuDefault kDefaults[] = {
    { "separation", 50 },               // 3D depth
    { "convergence_tenths", 100 },      // 10.0
    { "stereo_ghost_contrast", 100 },   // percent: 100 is ghost reduction off
    { "stick_deadzone", 15 },           // percent
    { "cstick_deadzone", 20 },          // percent
    // C-Up is Banjo's first-person view: a nudge of the C-Stick shouldn't
    // enter it (X and D-pad up still press C-Up).
    { "cstick_up", 0 },
    // "60 interp." on a New 3DS; an Old 3DS starts at the game's own rate
    // instead (GameDesc::old3ds_frame_cap below), its cores having no room
    // for in-betweens.
    { "frame_cap", 2 },
    // A quarter of the particles on an Old 3DS (the row above).
    { "particles", 2, MenuDefault::Old3dsOnly },
    // The simplest models on an Old 3DS (the Models row).
    { "models", 1, MenuDefault::Old3dsOnly },
    // The level cut off at this distance on an Old 3DS (the Level cut-off row).
    { "level_cutoff", 6000, MenuDefault::Old3dsOnly },
};

RspUcodeFunc* get_rsp_microcode(const OSTask* task) {
    switch (task->t.type) {
        case M_AUDTASK:
            return n_aspMain;
        default:
            fprintf(stderr, "Unknown RSP task: %" PRIu32 "\n", task->t.type);
            return nullptr;
    }
}

std::string get_game_thread_name(const OSThread* t) {
    std::string name = "[Game] ";
    switch (t->id) {
        case 0:  name += (t->priority == 150) ? "PIMGR" : (t->priority == 80) ? "VIMGR" : std::to_string(t->id); break;
        case 1:  name += "INIT"; break;
        case 2:  name += "DEFRAG"; break;
        case 4:  name += "AUDIO"; break;
        case 5:  name += "RESET"; break;
        case 6:  name += "MAIN"; break;
        case 7:  name += "CONT"; break;
        case 8:  name += "RUMBLE"; break;
        default: name += std::to_string(t->id); break;
    }
    return name;
}

// Projection-group ids the Banjo patches use (patches/transform_ids.h) and
// the owner's stereo classification of them (rt64-3D Stereo3D branch,
// rt64_projection_processor.cpp).
constexpr uint32_t PROJECTION_GAMEPLAY = 0x1000;
constexpr uint32_t PROJECTION_SKYBOX = 0x1001;
constexpr uint32_t PROJECTION_TRANSITION = 0x1002;
constexpr uint32_t PROJECTION_HUD_FIRST = 0x1003;     // press start .. the end
constexpr uint32_t PROJECTION_HUD_LAST = 0x1008;
constexpr uint32_t PROJECTION_PILLARBOX = 0x1009;
constexpr uint32_t PROJECTION_DIALOG_BUBBLE = 0x100A;
constexpr uint32_t PROJECTION_LENS_FLARE = 0x100B;    // the sun's lens flare, flat (the 3DS build's own)
constexpr uint32_t PROJECTION_PORTRAIT_FIRST = 0x1100;
constexpr uint32_t PROJECTION_PORTRAIT_LAST = 0x11FF;

using rt64_3ds::ProjKind;
using rt64_3ds::StereoClass;
// The touch-screen HUD's background (RenderDesc::hud_bottom_background):
// a darkened crop of a jiggy-puzzle image, 320x240 RGB565 (CMakeLists.txt).
__asm__(".section .rodata\n.balign 4\nbk_hud_background:\n.incbin \"" BK_HUD_BACKGROUND "\"\n.previous\n");
extern "C" const uint16_t bk_hud_background[320 * 240];

const rt64_3ds::StereoRule bk_stereo_rules[] = {
    { PROJECTION_GAMEPLAY,       PROJECTION_GAMEPLAY,       ProjKind::Perspective, StereoClass::World },
    { PROJECTION_SKYBOX,         PROJECTION_SKYBOX,         ProjKind::Perspective, StereoClass::Infinity },
    { PROJECTION_TRANSITION,     PROJECTION_TRANSITION,     ProjKind::Perspective, StereoClass::None },
    { PROJECTION_HUD_FIRST,      PROJECTION_HUD_LAST,       ProjKind::Any,         StereoClass::Hud },
    { PROJECTION_PILLARBOX,      PROJECTION_PILLARBOX,      ProjKind::Any,         StereoClass::Hud },
    { PROJECTION_DIALOG_BUBBLE,  PROJECTION_DIALOG_BUBBLE,  ProjKind::Perspective, StereoClass::HudBubble },
    { PROJECTION_LENS_FLARE,     PROJECTION_LENS_FLARE,     ProjKind::Perspective, StereoClass::None },
    { PROJECTION_PORTRAIT_FIRST, PROJECTION_PORTRAIT_LAST,  ProjKind::Any,         StereoClass::Hud },
};

}   // namespace

#define REGISTER_FUNC(name) recomp::overlays::register_base_export(#name, name)
extern "C" {
    void recomp_get_window_resolution(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_target_aspect_ratio(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_target_framerate(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_cutscene_aspect_ratio(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_analog_cam_enabled(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_right_analog_inputs(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_bgm_volume(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_inverted_axes(uint8_t* rdram, recomp_context* ctx);
    void recomp_get_analog_inverted_axes(uint8_t* rdram, recomp_context* ctx);
}

// RecompiledMods/static_mods.cpp (rt64-3ds tools/mod_bake): the mods built into the executable.
void recomp_register_static_mods();

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    // The host functions the desktop exports to mods (src/main/main.cpp).
    REGISTER_FUNC(recomp_get_window_resolution);
    REGISTER_FUNC(recomp_get_target_aspect_ratio);
    REGISTER_FUNC(recomp_get_target_framerate);
    REGISTER_FUNC(recomp_get_cutscene_aspect_ratio);
    REGISTER_FUNC(recomp_get_analog_cam_enabled);
    REGISTER_FUNC(recomp_get_right_analog_inputs);
    REGISTER_FUNC(recomp_get_bgm_volume);
    REGISTER_FUNC(recomp_get_inverted_axes);
    REGISTER_FUNC(recomp_get_analog_inverted_axes);
    recomputil::register_data_api_exports();
    // The desktop frontend's recompui API, as do-nothing stand-ins: the
    // German translation imports it for an error popup the 3DS never shows.
    recomp3ds::register_recompui_stubs();
    // Extension data for two object types: Props and ActorMarkers.
    recomputil::init_extended_object_data(2);
    recomp_register_static_mods();

    recomp3ds::GameDesc desc{};
    desc.game_id = u8"BK";
    // The ROM's header: US ("NBKE") v1.0. The US v1.1 has the same code.
    desc.rom_code = "NBKE";
    desc.rom_version = 0;
    // The desktop's version (src/main/main.cpp): mods check it.
    recomp::Version::from_string("1.0.2", desc.project_version);
    desc.mods_not_in_game_modes = kModsNotInGameModes;
    desc.on_mod_switched = mod_switched;
    desc.on_mod_option_changed = mod_option_changed;
    desc.mods_not_in_game_modes_count = sizeof(kModsNotInGameModes) / sizeof(kModsNotInGameModes[0]);
    desc.mod_choice_label = "Language (at restart)";
    desc.mod_choice_off_name = "English";
    desc.mod_choice_ids = kLanguageIds;
    desc.mod_choice_names = kLanguageNames;
    desc.mod_choice_count = sizeof(kLanguageIds) / sizeof(kLanguageIds[0]);
    desc.sd_dir = "BanjoRecomp";
    // The ROM (16 MB) is held in memory on a New 3DS. On an Old 3DS it
    // needs 44 MB beside RDRAM (16 MB) and the rest (about 12 MB: the game
    // peaked at 30.3 MB of a 37.6 MB heap with a 2 MB stream cache in the
    // 64 MB mode): the CIA asks for the 80 MB mode (CMakeLists.txt; 96 MB
    // crashed the HOME Menu), whose heap (about 53 MB) holds it, and the
    // heap test decides: rom_room_mb, the measured rest, less the list
    // reader's 8 MB, which the library counts itself (RenderDesc::read_room).
    // A .3dsx in the Homebrew Launcher's 64 MB streams it. The
    // cache is what that heap can spare with room to grow. A level load
    // reads its data once (whole minutes pass without a read), so a bigger
    // cache only saves the revisits. A game mode's 64 MB ROM is streamed
    // on both consoles through the same cache.
    desc.rom_new3ds = recomp3ds::GameDesc::RomPlace::Memory;
    desc.rom_old3ds = recomp3ds::GameDesc::RomPlace::Auto;
    desc.rom_room_mb = 5;
    desc.rom_cache_mb = 4;
    desc.entry = recomp::GameEntry{
        .rom_hash = 0x1B67585D56E07F8CULL,
        .internal_name = "Banjo-Kazooie",
        .display_name = "Banjo-Kazooie",
        .game_id = u8"BK",
        .mod_game_id = "bk",               // mods baked into the executable (BAKE_MODS)
        // Eep16k rather than Eep4k: room for the note and jinjo saving data.
        .save_type = recomp::SaveType::Eep16k,
        .thumbnail_bytes = {},
        .is_enabled = false,
        .decompression_routine = nullptr,  // only mod hooking needs it
        .has_compressed_code = true,
        .entrypoint_address = get_entrypoint_address(),
        .entrypoint = recomp_entrypoint,
        .on_init_callback = bk_on_init_3ds,
    };
    desc.rsp.get_rsp_microcode = get_rsp_microcode;
    desc.register_overlays = banjo::register_bk_overlays;
    desc.register_patches = banjo::register_bk_patches;
    desc.get_game_thread_name = get_game_thread_name;

    desc.render.game_name = "Banjo-Kazooie";
    desc.render.gbi = rt64_3ds::Gbi::F3DEX;
    // The game's own frame (DEFAULT_FRAMEBUFFER_WIDTH x HEIGHT), placed on the
    // top screen as RT64 places it; the patches widen it to the screen's 5:3.
    desc.render.vi_width = 292;
    desc.render.vi_height = 216;
    desc.render.rules = bk_stereo_rules;
    desc.render.rule_count = sizeof(bk_stereo_rules) / sizeof(bk_stereo_rules[0]);
    desc.render.unclassified_persp = StereoClass::None;
    desc.render.unclassified_ortho = StereoClass::Hud;
    desc.render.frame_head_proj_id = PROJECTION_GAMEPLAY;
    // The jiggy transition and the picture puzzles render the world into an
    // image of their own and sample it; the pause copies the screen.
    desc.render.render_to_texture = true;
    // RT64's "Fix LR with Scissor", on by default on the desktop: the
    // full-screen tints (gcbound_draw: underwater, fades) stop a pixel short,
    // at gFramebufferWidth - 1, and only a rectangle reaching the frame's
    // edge is stretched across the wide screen.
    desc.render.fix_rect_lr = true;
    // The ending's photos and the picture puzzles clear the depth after their
    // background and draw the picture over it.
    desc.render.mid_frame_depth_clear = true;
    // The text is point sampled, and 216 rows on the screen's 240 drew some
    // of its rows and columns twice.
    desc.render.smooth_scaled_text = true;
    desc.render.hud_k_persp = 1.5455f;     // the desktop's perspective HUD shift for Banjo
    // The counters on the touch screen (patches/hud_screen_patches.c marks
    // them; the timers stay on top), the Game page's HUD row choosing.
    desc.render.hud_on_bottom_supported = true;
    desc.render.hud_bottom_background = bk_hud_background;
    // Its touch buttons there: the right half (x 168..319, y 64..191), below
    // the honeycombs, the counters moved to the left (hud_screen_shift).
    desc.touch_area_hud = { 21, 8, 19, 16 };
    // No aiming reticle for the renderer to place: no Crosshair row.
    desc.render.crosshair_row = false;
    // The original game's level of detail (gSPBranchLessZ), not the desktop's
    // always-near models: the far ones save the console work. The patches
    // keep the original culling and model LOD too (BK_3DS).
    desc.render.force_lod_branch = false;
    // Auto convergence that keeps up with cutscenes: close-ups often sit low
    // in the frame and cut often, at 20 fps. Sample most of the frame's
    // height, filter over fewer frames and follow faster than DK64 does.
    desc.render.autoconv.region_bottom = 0.9f;
    desc.render.autoconv.history = 5;
    desc.render.autoconv.approach = 0.4f;
    desc.render.autoconv.retreat = 0.08f;
    desc.render.autoconv.cut_ratio = 1.8f;
    desc.render.autoconv.ease_in = 0.25f;
    desc.render.autoconv.ease_out = 0.08f;
    // The patches tag the cameras, models and bones for RT64's high frame
    // rate (transform_tagging.c): offer "60 interp." on the Frame rate row,
    // interpolated frames between each two of the game's: one while it runs
    // at 30, two (at 1/3 and 2/3) in the cutscenes at 20. Frames that render
    // to a texture (the jiggy transition, the puzzles) go without. The
    // in-betweens draw into eye targets of their own (double_eyes, 1500 KB of
    // VRAM: RGBA8 and D24S8) so the game's frame of each pair is recorded
    // while the GPU still draws its in-betweens. settings.ini's
    // gpu_double_eyes switches it.
    desc.render.frame_interpolation = true;
    desc.render.double_eyes = true;
    // The game's frame limiter waits for the last list to be drawn (the RDP's
    // completion) every frame: it hears that once the renderer has read the
    // list, not after the renderer's waits for the screen, which would make
    // it miss retraces (and its cutscenes fall behind the music).
    desc.render.early_drawn = true;
    // The GPU's fill is the limit in the busiest levels (Treasure Trove Cove:
    // about 5 screens of fragments an eye, 10 ms an eye): 16-bit eye depth,
    // I/IA textures as LA8, and the frame's leading full-screen fill (Banjo
    // starts every frame with one) turned into the eyes' clear. Same pictures.
    desc.render.eye_depth16 = true;
    desc.render.intensity_textures16 = true;
    desc.render.fill_clear = true;
    desc.audio_hle = true;      // n_aspMain interpreted on the CPU (rt64-3ds naudio_hle.cpp)
    desc.audio_hle_variant = recomp3ds::NaudioVariant::BanjoKazooie;   // no phase-inverted voices in this build
    // The Audio engine row's DSP mode (rt64-3ds dsp_synth.h): the voices
    // play on DSP channels, as banjo.us.rev0.toml's n_alSyn* hooks report
    // them, and the audio task is skipped. Rare's N_ALSynth has player
    // slots before the stock fields (each 0xC later): its clock at
    // +0x28/+0x2C, its free updates at +0x38, its lame voices at +0x20, its
    // aux bus at +0x40; n_syn (the synthesizer's pointer) at 0x80276E84.
    // banjo.us.rev0.toml's n_alAudioFrame hook at 0x8025C974 then skips the
    // command list the skipped task would have run.
    desc.synth = recomp3ds::SynthFlavor::NAudio;
    desc.synth.synth_global = 0x80276E84;
    desc.synth.param_samples = 0x28;
    desc.synth.cur_samples = 0x2C;
    desc.synth.aux_bus = 0x40;
    desc.synth.param_list = 0x38;
    desc.synth.lame_list = 0x20;
    // With two cores (an Old 3DS) the game takes core 0, which the
    // application has whole, and the renderer and audio core 1's 80%: at the
    // Old clock the game's own work filled core 1 (13-20 lists a second
    // against the 30 asked) while core 0 sat about 55% busy. settings.ini's
    // dbg_cores=1 is the other layout ("2, game on 1"), for comparison.
    desc.two_cores_game_on_core0 = true;
    // game_draw waits on "parsed" every frame, so core 0 sits idle while
    // core 1 reads the list (26 ms there against about 21 on core 0): the
    // read goes to core 0, and the triangles' output and the drawing stay on
    // core 1. At the Old clock, over the attract demos: 17.94 lists a second
    // without it, 19.40 with it.
    desc.two_cores_read_on_game_core = true;
    desc.button_map = kButtons;
    desc.button_map_count = sizeof(kButtons) / sizeof(kButtons[0]);
    desc.menu_options = kOptions;
    desc.menu_option_count = sizeof(kOptions) / sizeof(kOptions[0]);
    desc.menu_defaults = kDefaults;
    desc.menu_default_count = sizeof(kDefaults) / sizeof(kDefaults[0]);
    // On an Old 3DS the "60 interp." default becomes the game's own rate.
    desc.old3ds_frame_cap = 0;
#ifdef BK_NULL_RENDERER
    desc.null_renderer = true;
#endif

    return recomp3ds::run(desc);
}
