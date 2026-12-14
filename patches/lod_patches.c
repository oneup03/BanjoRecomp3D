#include "patches.h"
#include "core1/mlmtx.h"
#include "functions.h"
#include "transform_ids.h"
#ifdef BK_3DS
#include "patch_helpers.h"

DECLARE_FUNC(s32, recomp_get_low_models);
#endif

typedef struct {
    s32 cmd_0;
    s32 size_4;
    f32 max_8;
    f32 min_C;
    f32 unk10[3];
    s32 subgeo_offset_1C;
}GeoCmd8;

extern f32 D_80383C98[3];
extern void func_80339124(Gfx **gfx, Mtx **mtx, BKGeoList *geo_list);
extern float gu_sqrtf(float val);

#ifdef BK_3DS
// @recomp 3DS: whether a level of detail is drawn. The game's rule is its range of distances from the camera, which
// the level geometry keeps. For the other models:
// - The Models setting at Low draws the simplest of a model's levels, its last, wherever the game would draw any of
//   them. The levels come one after another, each starting where the one before ends: one that has a next passes
//   its turn on to it, so a model still disappears where its levels end, and one seen only from afar stays so.
// - At Full, Banjo is at his most detailed at any distance. His model changes at 350 and 800, about where the camera
//   keeps him swimming or in the Talon Trot, and the frame interpolation showed each switch.
static bool bk3ds_lod_drawn(GeoCmd8 *cmd, f32 dist) {
    static GeoCmd8 *passed_to = NULL;
    static bool passed_drawn = FALSE;
    bool drawn = cmd->min_C < dist && dist <= cmd->max_8;

    if (cur_drawn_model_is_map) {
        return drawn;
    }
    if (recomp_get_low_models()) {
        GeoCmd8 *next = (GeoCmd8 *)((s32)cmd + cmd->size_4);
        drawn = drawn || (passed_to == cmd && passed_drawn);
        passed_to = NULL;
        if (cmd->size_4 != 0 && next->cmd_0 == cmd->cmd_0 && next->min_C == cmd->max_8 && next->subgeo_offset_1C != 0) {
            passed_to = next;
            passed_drawn = drawn;
            return FALSE;
        }
        return drawn;
    }
    if (cur_drawn_model_transform_id == BANJO_TRANSFORM_ID_START) {
        return cmd->min_C < 50.0f && 50.0f <= cmd->max_8;
    }
    return drawn;
}
#endif

// @recomp Patched to force all LODs to act as if they were a fixed distance from the camera.
RECOMP_PATCH void func_80338B50(Gfx **gfx, Mtx **mtx, void *arg2) {
    GeoCmd8 *cmd = (GeoCmd8 *)arg2;
    f32 dist;

    if (cmd->subgeo_offset_1C) {
        mlMtx_apply_vec3f(D_80383C98, cmd->unk10);
#ifdef BK_3DS
        // @recomp 3DS: the model's distance; bk3ds_lod_drawn decides.
        dist = gu_sqrtf(D_80383C98[0] * D_80383C98[0] + D_80383C98[1] * D_80383C98[1] + D_80383C98[2] * D_80383C98[2]);
#else
        // @recomp Force distance for LOD to be 50.
        dist = 50.0f; //gu_sqrtf(D_80383C98[0] * D_80383C98[0] + D_80383C98[1] * D_80383C98[1] + D_80383C98[2] * D_80383C98[2]);
#endif
#ifdef BK_3DS
        if (bk3ds_lod_drawn(cmd, dist)) {
#else
        if (cmd->min_C < dist && dist <= cmd->max_8) {
#endif
#ifdef BK_3DS
            // @recomp 3DS: each level's parts under transform IDs of their own. The levels' parts are not in the same
            // order, and sharing the IDs, a switch interpolated between different parts (Banjo's left leg and his
            // right, shrunk to nothing halfway) for a frame. Bits 30 and 31 are in no other ID (transform_ids.h).
            s32 prev_transform_id = cur_drawn_model_transform_id;
            if (prev_transform_id != 0 && cmd->min_C > 0.0f) {
                cur_drawn_model_transform_id = (s32)((u32)prev_transform_id | (cmd->max_8 >= 9999.0f ? 0x80000000u : 0x40000000u));
            }
#endif
            func_80339124(gfx, mtx, (BKGeoList *)((s32)cmd + cmd->subgeo_offset_1C));
#ifdef BK_3DS
            cur_drawn_model_transform_id = prev_transform_id;
#endif
        }
    }
}
