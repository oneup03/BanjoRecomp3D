// Stop 'n' Swop on the 3DS: the six mystery eggs and the Ice Key can be
// collected without the sandcastle's secret codes. (The desktop build leaves
// BK_3DS undefined and keeps the game's rule.)
//
// Each item has two flags in the save's global block, shared by the three
// files: unlocked (set by its code, or meant to be by the game swapped in)
// and collected. sns_get_item_state answers for both, and everything an
// unlocked item changes asks it: the items themselves, Sharkfood Island
// risen, the doors in Gobi's Valley and Mad Monster Mansion, the ice wall in
// Freezeezy Peak, their music. So an item counts as unlocked here and the
// save is left as it is. Banjo-Tooie's 3DS port reads the collected flags
// from that save.
#ifdef BK_3DS
#include "patches.h"
#include "patch_helpers.h"
#include "core1/sns.h"

DECLARE_FUNC(s32, recomp_get_stop_n_swop_unlocked);
bool recomp_in_demo_playback_game_mode(void);

// @recomp An item not unlocked in the save answers as unlocked. Not in the
// demos, recorded with the levels as they were, nor in the game modes (the
// host says), whose levels may use these flags their own way.
RECOMP_PATCH bool sns_get_item_state(enum StopNSwop_Item item, s32 set) {
    // The save's two runs of seven flags, yellow egg to Ice Key, from bit 31.
    u32 flags = gSaveData.snsw;
    if (item <= SNS_ITEM_NULL || item >= SNS_ITEM_length) {
        return FALSE;
    }
    if (set == SNS_COLLECTED) {
        return (flags >> (25 - item)) & 1;
    }
    if ((flags >> (32 - item)) & 1) {
        return TRUE;
    }
    return !recomp_in_demo_playback_game_mode() && recomp_get_stop_n_swop_unlocked();
}

#endif
