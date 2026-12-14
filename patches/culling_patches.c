#include "patches.h"
#include "core1/ml.h"
#include "core1/mlmtx.h"
#include "core1/core1.h"
#include "core1/vimgr.h"
#include "functions.h"
#ifdef BK_3DS
#include "patch_helpers.h"
#endif

extern f32 sViewportPosition[3];
extern f32 sViewportFrustumPlanes[4][4];
#ifdef BK_3DS
extern f32 modelRenderScale;
#endif
void animMtxList_setBoned(AnimMtxList **this_ptr, BKAnimationList *anim_list, BoneTransformList *arg2);

extern s32 cur_model_would_have_been_culled_in_demo;
bool recomp_in_demo_playback_game_mode();
void recomp_setup_marker_skinning(ActorMarker *marker);

#ifdef BK_3DS
// How far out the side planes are moved for the eyes in stereo 3D (viewport_update).
static f32 bk3ds_side_out = 0.0f;
#endif

int frustum_checks_enabled = TRUE;
void set_frustum_checks_enabled(int enabled) {
    frustum_checks_enabled = enabled;
}

// Unpatched copy of viewport_isBoundingBoxInFrustum, used to check if a cube would have been culled originally.
bool viewport_isBoundingBoxInFrustumCopy(f32 min[3], f32 max[3]) {
    if (((sViewportFrustumPlanes[0][0] * min[0] + sViewportFrustumPlanes[0][1] * min[1] + sViewportFrustumPlanes[0][2] * min[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * min[0] + sViewportFrustumPlanes[0][1] * min[1] + sViewportFrustumPlanes[0][2] * max[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * min[0] + sViewportFrustumPlanes[0][1] * max[1] + sViewportFrustumPlanes[0][2] * min[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * min[0] + sViewportFrustumPlanes[0][1] * max[1] + sViewportFrustumPlanes[0][2] * max[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * max[0] + sViewportFrustumPlanes[0][1] * min[1] + sViewportFrustumPlanes[0][2] * min[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * max[0] + sViewportFrustumPlanes[0][1] * min[1] + sViewportFrustumPlanes[0][2] * max[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * max[0] + sViewportFrustumPlanes[0][1] * max[1] + sViewportFrustumPlanes[0][2] * min[2] + sViewportFrustumPlanes[0][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[0][0] * max[0] + sViewportFrustumPlanes[0][1] * max[1] + sViewportFrustumPlanes[0][2] * max[2] + sViewportFrustumPlanes[0][3]) >= 0.0f))
        return FALSE;

    if (((sViewportFrustumPlanes[1][0] * min[0] + sViewportFrustumPlanes[1][1] * min[1] + sViewportFrustumPlanes[1][2] * min[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * min[0] + sViewportFrustumPlanes[1][1] * min[1] + sViewportFrustumPlanes[1][2] * max[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * min[0] + sViewportFrustumPlanes[1][1] * max[1] + sViewportFrustumPlanes[1][2] * min[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * min[0] + sViewportFrustumPlanes[1][1] * max[1] + sViewportFrustumPlanes[1][2] * max[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * max[0] + sViewportFrustumPlanes[1][1] * min[1] + sViewportFrustumPlanes[1][2] * min[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * max[0] + sViewportFrustumPlanes[1][1] * min[1] + sViewportFrustumPlanes[1][2] * max[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * max[0] + sViewportFrustumPlanes[1][1] * max[1] + sViewportFrustumPlanes[1][2] * min[2] + sViewportFrustumPlanes[1][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[1][0] * max[0] + sViewportFrustumPlanes[1][1] * max[1] + sViewportFrustumPlanes[1][2] * max[2] + sViewportFrustumPlanes[1][3]) >= 0.0f))
        return FALSE;

    if (((sViewportFrustumPlanes[2][0] * min[0] + sViewportFrustumPlanes[2][1] * min[1] + sViewportFrustumPlanes[2][2] * min[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * min[0] + sViewportFrustumPlanes[2][1] * min[1] + sViewportFrustumPlanes[2][2] * max[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * min[0] + sViewportFrustumPlanes[2][1] * max[1] + sViewportFrustumPlanes[2][2] * min[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * min[0] + sViewportFrustumPlanes[2][1] * max[1] + sViewportFrustumPlanes[2][2] * max[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * max[0] + sViewportFrustumPlanes[2][1] * min[1] + sViewportFrustumPlanes[2][2] * min[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * max[0] + sViewportFrustumPlanes[2][1] * min[1] + sViewportFrustumPlanes[2][2] * max[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * max[0] + sViewportFrustumPlanes[2][1] * max[1] + sViewportFrustumPlanes[2][2] * min[2] + sViewportFrustumPlanes[2][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[2][0] * max[0] + sViewportFrustumPlanes[2][1] * max[1] + sViewportFrustumPlanes[2][2] * max[2] + sViewportFrustumPlanes[2][3]) >= 0.0f))
        return FALSE;

    if (((sViewportFrustumPlanes[3][0] * min[0] + sViewportFrustumPlanes[3][1] * min[1] + sViewportFrustumPlanes[3][2] * min[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * min[0] + sViewportFrustumPlanes[3][1] * min[1] + sViewportFrustumPlanes[3][2] * max[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * min[0] + sViewportFrustumPlanes[3][1] * max[1] + sViewportFrustumPlanes[3][2] * min[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * min[0] + sViewportFrustumPlanes[3][1] * max[1] + sViewportFrustumPlanes[3][2] * max[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * max[0] + sViewportFrustumPlanes[3][1] * min[1] + sViewportFrustumPlanes[3][2] * min[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * max[0] + sViewportFrustumPlanes[3][1] * min[1] + sViewportFrustumPlanes[3][2] * max[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * max[0] + sViewportFrustumPlanes[3][1] * max[1] + sViewportFrustumPlanes[3][2] * min[2] + sViewportFrustumPlanes[3][3]) >= 0.0f) &&
        ((sViewportFrustumPlanes[3][0] * max[0] + sViewportFrustumPlanes[3][1] * max[1] + sViewportFrustumPlanes[3][2] * max[2] + sViewportFrustumPlanes[3][3]) >= 0.0f))
        return FALSE;

    return TRUE;
}

typedef struct {
    s32 cmd_0;
    s32 size_4;
    s16 unk8[3];
    s16 unkE[3];
    s16 unk14;
}GeoCmdD;

#ifdef BK_3DS
// ---- the Level cut-off row: for speed, what is farther ahead of the camera than it isn't drawn. The big levels are
// 60 to 225 boxes some 1000 to 2000 units wide; the other models go by their distance, as the game's own far limit has
// them (modelRender_draw). The world fades into what is behind it before that, so nothing is seen to go.
#include "rt64_3ds_gbi.h"

DECLARE_FUNC(s32, recomp_get_level_cutoff);
extern s32 getGameMode(void);
extern enum map_e map_get(void);
extern f32 sViewportLookVector[3];
extern s32 cur_drawn_model_is_map;

static f32 bk3ds_cutoff = 0.0f;     // this frame's, 0 none

// The cutscenes' own maps, with views of a whole level.
static bool bk3ds_cutscene_map(void) {
    switch (map_get()) {
    case MAP_1E_CS_START_NINTENDO:
    case MAP_1F_CS_START_RAREWARE:
    case MAP_20_CS_END_NOT_100:
    case MAP_7B_CS_INTRO_GL_DINGPOT_1:
    case MAP_7C_CS_INTRO_BANJOS_HOUSE_1:
    case MAP_7D_CS_SPIRAL_MOUNTAIN_1:
    case MAP_7E_CS_SPIRAL_MOUNTAIN_2:
    case MAP_81_CS_INTRO_GL_DINGPOT_2:
    case MAP_82_CS_ENTERING_GL_MACHINE_ROOM:
    case MAP_83_CS_GAME_OVER_MACHINE_ROOM:
    case MAP_84_CS_UNUSED_MACHINE_ROOM:
    case MAP_85_CS_SPIRAL_MOUNTAIN_3:
    case MAP_86_CS_SPIRAL_MOUNTAIN_4:
    case MAP_87_CS_SPIRAL_MOUNTAIN_5:
    case MAP_88_CS_SPIRAL_MOUNTAIN_6:
    case MAP_89_CS_INTRO_BANJOS_HOUSE_2:
    case MAP_8A_CS_INTRO_BANJOS_HOUSE_3:
    case MAP_94_CS_INTRO_SPIRAL_7:
    case MAP_95_CS_END_ALL_100:
    case MAP_96_CS_END_BEACH_1:
    case MAP_97_CS_END_BEACH_2:
    case MAP_98_CS_END_SPIRAL_MOUNTAIN_1:
    case MAP_99_CS_END_SPIRAL_MOUNTAIN_2:
        return TRUE;
    default:
        return FALSE;
    }
}

// From the sky's draw, which a frame's scene starts with: the frame's cut-off, and the fade from 55% of the way to it
// until 95% (Banjo-Tooie's), in the projection's w, half the distance. Not for the photos and puzzles, whose level is
// drawn into a picture that doesn't fade.
void bk3ds_cutoff_frame(Gfx **gfx) {
    s32 mode = getGameMode();
    bk3ds_cutoff = 0.0f;
    if (mode == GAME_MODE_8_BOTTLES_BONUS || mode == GAME_MODE_A_SNS_PICTURE || bk3ds_cutscene_map()) {
        return;
    }
    bk3ds_cutoff = (f32)recomp_get_level_cutoff();
    if (bk3ds_cutoff > 0.0f) {
        gEX3DSFog(*gfx, (u32)(bk3ds_cutoff * 0.55f * 0.5f), (u32)(bk3ds_cutoff * 0.95f * 0.5f));
        *gfx += 2;
    }
}

// Whether a box of the level lies wholly past the cut-off, along the view as the fade counts distance.
static bool bk3ds_box_past_cutoff(f32 min[3], f32 max[3]) {
    f32 ahead = 0.0f;
    s32 i;
    if (bk3ds_cutoff <= 0.0f || !cur_drawn_model_is_map) {
        return FALSE;
    }
    for (i = 0; i < 3; i++) {
        ahead += sViewportLookVector[i] * ((sViewportLookVector[i] >= 0.0f ? min[i] : max[i]) - sViewportPosition[i]);
    }
    return ahead > bk3ds_cutoff;
}

// Whether another model is past it, by its distance from the camera less its size (modelRender_draw). Not in the
// demos, whose play depends on what is drawn.
bool bk3ds_model_past_cutoff(f32 distance, f32 size) {
    return bk3ds_cutoff > 0.0f && !cur_drawn_model_is_map && distance - size > bk3ds_cutoff &&
        !recomp_in_demo_playback_game_mode();
}
#endif

void func_80339124(Gfx **, Mtx **, BKGeoList *);

// @recomp Patched to disable culling in model rendering.
RECOMP_PATCH void func_80338DCC(Gfx ** gfx, Mtx ** mtx, void *arg2){
    f32 sp2C[3];
    f32 sp20[3];
    GeoCmdD * cmd = (GeoCmdD *)arg2;
#ifdef BK_3DS
    // @recomp 3DS: cull as the original game does, against the frustum widened to the screen (viewport_update).
    if(cmd->unk14){
        sp2C[0] = (f32)cmd->unk8[0] * modelRenderScale;
        sp2C[1] = (f32)cmd->unk8[1] * modelRenderScale;
        sp2C[2] = (f32)cmd->unk8[2] * modelRenderScale;
        sp20[0] = (f32)cmd->unkE[0] * modelRenderScale;
        sp20[1] = (f32)cmd->unkE[1] * modelRenderScale;
        sp20[2] = (f32)cmd->unkE[2] * modelRenderScale;
        if(viewport_isBoundingBoxInFrustum(sp2C, sp20) && !bk3ds_box_past_cutoff(sp2C, sp20)){
            func_80339124(gfx, mtx, (BKGeoList*)((s32)cmd + cmd->unk14));
        }
    }
    return;
#endif
    if(cmd->unk14){
        // @recomp Always run the child command.
        // sp2C[0] = (f32)cmd->unk8[0] * modelRenderScale;
        // sp2C[1] = (f32)cmd->unk8[1] * modelRenderScale;
        // sp2C[2] = (f32)cmd->unk8[2] * modelRenderScale;

        // sp20[0] = (f32)cmd->unkE[0] * modelRenderScale;
        // sp20[1] = (f32)cmd->unkE[1] * modelRenderScale;
        // sp20[2] = (f32)cmd->unkE[2] * modelRenderScale;
        if(TRUE){//viewport_isBoundingBoxInFrustum(sp2C, sp20)){
            func_80339124(gfx, mtx, (BKGeoList*)((s32)cmd + cmd->unk14));
        }
    }
}

// @recomp Patched to disable frustum culling.
RECOMP_PATCH bool viewport_isBoundingBoxInFrustum(f32 min[3], f32 max[3]) {
#ifdef BK_3DS
    // @recomp 3DS: the original culling, against the frustum widened to the screen (viewport_update).
    return viewport_isBoundingBoxInFrustumCopy(min, max);
#endif
    // @recomp Disable frustum culling for cubes outside of demos. Demos need to maintain the original
    // culling for cubes to prevent them from behaving differently than the original game.
    if (recomp_in_demo_playback_game_mode()) {
        return viewport_isBoundingBoxInFrustumCopy(min, max);
    }

    return TRUE;
}

// @recomp Patched to allow globally disabling frustum checks.
RECOMP_PATCH bool viewport_func_8024DB50(f32 pos[3], f32 distance) {
    // @recomp Return true if frustum checks are disabled (always pass the frustum check).
    if (!frustum_checks_enabled) {
        return TRUE;
    }
    f32 delta[3];
    s32 i;

    delta[0] = pos[0] - sViewportPosition[0];
    delta[1] = pos[1] - sViewportPosition[1];
    delta[2] = pos[2] - sViewportPosition[2];

    for(i = 0; i < 4; i++) {
#ifdef BK_3DS
        // @recomp 3DS: the side planes (the first two) as viewport_update has them.
        if(distance + (i < 2 ? bk3ds_side_out : 0.0f) <= ml_vec3f_dot_product(delta, sViewportFrustumPlanes[i])) {
            return FALSE;
        }
        continue;
#endif
        if(distance <= ml_vec3f_dot_product(delta, sViewportFrustumPlanes[i])) {
            return FALSE;
        }
    }

    return TRUE;
}


// @recomp Patched to use the frustum culling result to set the marker's field.
// This is only enabled during demos, and is needed so that demos play back correctly.
RECOMP_PATCH void actor_postdrawMethod(ActorMarker *marker){
    if (!cur_model_would_have_been_culled_in_demo) {
        marker->unk14_21 = TRUE;
    }
}

extern struct5Bs *D_8036E568;
bool func_80330534(Actor *actor);
bool func_8033056C(Actor *actor);
void anim_802897D4(AnimMtxList *this, BKAnimationList *arg0, Animation *dst);
void modelRender_setBoneTransformList(s32);
void modelRender_setAnimatedTexturesCacheId(s32 arg0);
s32 actor_getAnimatedTexturesCacheId(Actor *actor);

// @recomp Patched to not call the actor's callback if the actor's model would have been culled.
// This is only enabled during demos, and is needed so that demos play back correctly.
RECOMP_PATCH void actor_predrawMethod(Actor *this){
    s32 pad4C;
    BKModelBin *sp48;
    bool sp44;
    BKVertexList *sp40;
    f32 sp34[3];
    
    sp48 = marker_loadModelBin(this->marker);
    func_80330534(this);
    if(this->anctrl != NULL){
        anctrl_drawSetup(this->anctrl, this->position, 1);
    }

    if(this->marker->unk20 != NULL){
        sp44 = FALSE;
        if(this->unk148 != NULL){
            animMtxList_setBoned(&this->marker->unk20, model_getAnimationList(sp48), skeletalAnim_getBoneTransformList(this->unk148));
            sp44 = TRUE;
        }//L8032542C
        else if(this->anctrl != NULL && model_getAnimationList(sp48)){
            anim_802897D4(&this->marker->unk20, model_getAnimationList(sp48), anctrl_getAnimPtr(this->anctrl));
            sp44 = TRUE;
        }//L80325474

        if(sp44){
            func_8033A444((AnimMtxList*)this->marker->unk20);
        }
    }//L8032548C

    if(this->alpha_124_19 < 0xFF){
        modelRender_setAlpha(this->alpha_124_19);
    }

    modelRender_setDepthMode(this->depth_mode);
    if(this->marker->unk44 != 0){
        if((s32)this->marker->unk44 == 1){
            func_8033A450(D_8036E568);
        }
        else{
            func_8033A450(this->marker->unk44);
        }
    }

    // @recomp Set up skinning data for this actor.
    recomp_setup_marker_skinning(this->marker);

    if(this->unkF4_30){
        sp40 = func_80330C74(this);
        if(this->unk138_29){
            sp34[0] = this->pitch;
            sp34[1] = this->yaw;
            sp34[2] = this->roll;
            codeAC520_func_80333D48(sp40, this->position, sp34, this->scale, 0, model_getVtxList(sp48));
        }//L80325560
        modelRender_setVertexList(sp40);
        this->unkF4_29 = NOT(this->unkF4_29);
    }//L80325594

    // @recomp Only call the actor's callback if the model wouldn't have been frustum culled.
    // This only has an effect during demos, as the in frustum flag always set to true outside of demos.
    if (!cur_model_would_have_been_culled_in_demo) {
        if(this->unk130){
            this->unk130(this);
        }
    }

    if(this->unk148 && !this->marker->unk20){
        modelRender_setBoneTransformList((s32)skeletalAnim_getBoneTransformList(this->unk148));
    }

    func_8033056C(this);
    modelRender_setAnimatedTexturesCacheId(actor_getAnimatedTexturesCacheId(this));
}

#ifdef BK_3DS
extern f32 sViewportLookVector[3];
extern f32 sViewportRotation[3];
extern MtxF sViewportMatrix;

// The 3DS draws the game's frame at 5:3, a quarter wider than the 4:3 its
// side frustum planes were built for (the renderer widens the projection).
#define BK3DS_FRUSTUM_WIDEN 1.25f

// The eyes in stereo 3D (rt64_3ds::stereo_separation and stereo_near_reach, a fraction of the half width, and that times
// the projection's w).
DECLARE_FUNC(f32, recomp_get_stereo_separation);
DECLARE_FUNC(f32, recomp_get_stereo_near_reach);

// The projection's w is half the distance along the view (viewport_setRenderViewportAndPerspectiveMatrix).
#define BK3DS_DISTANCE_PER_W 2.0f

// @recomp 3DS: the original frustum update with the side planes widened to
// the screen, so the original culling can stay on: drawing everything, as
// the desktop does, costs the console too much.
// In stereo 3D the side planes are also moved for the eyes: each shifts what is farther than the convergence by up to
// the separation, so the view is that much wider, and what is nearer the other way, by more the nearer it is, so the
// planes are that much further out. Without it one eye lost pieces of the level at its edge. Not in the demos, whose
// play depends on what is culled.
RECOMP_PATCH void viewport_update(void) {
    f32 side_x = 89.21774f;
    f32 side_z = 45.168514251708984f * BK3DS_FRUSTUM_WIDEN;
    bk3ds_side_out = 0.0f;
    if (!recomp_in_demo_playback_game_mode()) {
        bk3ds_side_out = recomp_get_stereo_near_reach() * BK3DS_DISTANCE_PER_W * side_z / gu_sqrtf(side_x * side_x + side_z * side_z);
        side_z *= 1.0f + recomp_get_stereo_separation();
    }
    func_80256E24(sViewportFrustumPlanes[0], sViewportRotation[0], sViewportRotation[1], -side_x, 0.0f, side_z);
    func_80256E24(sViewportFrustumPlanes[1], sViewportRotation[0], sViewportRotation[1], side_x, 0.0f, side_z);
    func_80256E24(sViewportFrustumPlanes[2], sViewportRotation[0], sViewportRotation[1], 0.0f, 93.9692611694336f, 34.20201110839844f);
    func_80256E24(sViewportFrustumPlanes[3], sViewportRotation[0], sViewportRotation[1], 0.0f, -93.9692611694336f, 34.20201110839844f);

    ml_vec3f_normalize(sViewportFrustumPlanes[0]);
    ml_vec3f_normalize(sViewportFrustumPlanes[1]);
    ml_vec3f_normalize(sViewportFrustumPlanes[2]);
    ml_vec3f_normalize(sViewportFrustumPlanes[3]);

    sViewportFrustumPlanes[0][3] = -(sViewportPosition[0]*sViewportFrustumPlanes[0][0] + sViewportPosition[1]*sViewportFrustumPlanes[0][1] + sViewportPosition[2]*sViewportFrustumPlanes[0][2]) - bk3ds_side_out;
    sViewportFrustumPlanes[1][3] = -(sViewportPosition[0]*sViewportFrustumPlanes[1][0] + sViewportPosition[1]*sViewportFrustumPlanes[1][1] + sViewportPosition[2]*sViewportFrustumPlanes[1][2]) - bk3ds_side_out;
    sViewportFrustumPlanes[2][3] = -(sViewportPosition[0]*sViewportFrustumPlanes[2][0] + sViewportPosition[1]*sViewportFrustumPlanes[2][1] + sViewportPosition[2]*sViewportFrustumPlanes[2][2]);
    sViewportFrustumPlanes[3][3] = -(sViewportPosition[0]*sViewportFrustumPlanes[3][0] + sViewportPosition[1]*sViewportFrustumPlanes[3][1] + sViewportPosition[2]*sViewportFrustumPlanes[3][2]);

    mlMtxIdent();
    mlMtxRotYaw(sViewportRotation[1]);
    mlMtxRotPitch(sViewportRotation[0]);
    mlMtxGet(&sViewportMatrix);

    sViewportLookVector[0] = 0.0f;
    sViewportLookVector[1] = 0.0f;
    sViewportLookVector[2] = -1.0f;

    mlMtx_apply_vec3f(sViewportLookVector, sViewportLookVector);
}
#endif
