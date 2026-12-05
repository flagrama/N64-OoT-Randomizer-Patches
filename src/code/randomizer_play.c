#include "randomizer_play.h"

#include "array_count.h"
#include "interface.h"
#include "inventory.h"
#include "item.h"
#include "message.h"
#include "ocarina.h"
#include "play_state.h"
#include "save.h"

typedef struct LocationKey {
    u8 type;
    u8 scene;
    u8 flag;
} LocationKey;

static const LocationKey sLocationKeys[] = {
#define DEFINE_LOCATION(name, type, scene, flag, worldMapPoint, area, ...) { type, scene, flag },
#include "tables/randomizer/location_table.h"
#undef DEFINE_LOCATION
};

GetItemID Randomizer_GetLocationItem(const LocationType type, const SceneID scene, const u8 flag) {
    for (u32 id = 0; id < ARRAY_COUNT(sLocationKeys); id++) {
        if (sLocationKeys[id].type == type && sLocationKeys[id].flag == flag &&
            // Songs flag is unique enough to not need a scene as part of the key
            (type == SONG_LOCATION || sLocationKeys[id].scene == scene)) {
            return gSaveContext.save.randomizer.locationItems[id];
        }
    }

    return GI_NONE;
}

static u8 sDeferredItems[3];
static u8 sDeferredItemCount = 0;

// Must match the text ids of the GI_SONG_* get item entries, which are private to the player overlay
static const u8 sLearnedTextIds[] = {
    0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0xD4, 0xD2, 0xD1, 0xD3, 0xD5, 0xD6,
};

// The song a song location teaches as ITEM_SONG_*, or ITEM_NONE if it holds another item
static u8 Randomizer_GetSongAt(const u8 songLocation) {
    if (!gSaveContext.save.randomizer.generated) {
        return songLocation;
    }

    const GetItemID getItemId = Randomizer_GetLocationItem(SONG_LOCATION, SCENE_ID_MAX, songLocation);

    if (getItemId < GI_SONG_MINUET || getItemId > GI_SONG_STORMS) {
        return ITEM_NONE;
    }

    return ITEM_SONG_MINUET + (getItemId - GI_SONG_MINUET);
}

bool Randomizer_SongLocationHasSong(const u8 songLocation) {
    return Randomizer_GetSongAt(songLocation) != ITEM_NONE;
}

bool Randomizer_IsSongLocationCollected(u8 songLocation) {
    if (!gSaveContext.save.randomizer.generated) {
        return CHECK_QUEST_ITEM(songLocation - ITEM_SONG_MINUET + QUEST_SONG_MINUET) != 0;
    }

    return (gSaveContext.save.randomizer.songLocationsCollected & gBitFlags[songLocation - ITEM_SONG_MINUET]) != 0;
}

// Gives song or queues non-song item
void Randomizer_GiveSongLocation(PlayState* play, const u8 songLocation) {
    if (Randomizer_IsSongLocationCollected(songLocation)) {
        return;
    }

    const u8 song = Randomizer_GetSongAt(songLocation);

    if (song != ITEM_NONE) {
        Item_Give(play, song);
    } else {
        ASSERT(sDeferredItemCount < ARRAY_COUNT(sDeferredItems), "Deferred item queue is full", __FILE_NAME__,
               __LINE__);
        sDeferredItems[sDeferredItemCount++] = Randomizer_GetLocationItem(SONG_LOCATION, SCENE_ID_MAX, songLocation);
    }

    gSaveContext.save.randomizer.songLocationsCollected |= gBitFlags[songLocation - ITEM_SONG_MINUET];
}

GetItemID Randomizer_PeekDeferredItem(void) {
    return (sDeferredItemCount != 0) ? sDeferredItems[0] : GI_NONE;
}

bool Randomizer_DeferredItemBlocksPause(void) {
    for (size_t i = 0; i < sDeferredItemCount; i++) {
        // Prevent Ice Trap holding pause screen hostage
        if (sDeferredItems[i] != GI_ICE_TRAP) {
            return true;
        }
    }

    return false;
}

void Randomizer_PopDeferredItem(void) {
    sDeferredItemCount--;

    for (size_t i = 0; i < sDeferredItemCount; i++) {
        sDeferredItems[i] = sDeferredItems[i + 1];
    }
}

static u16 Randomizer_GetSongActionBase(const u16 ocarinaAction) {
    if (ocarinaAction >= OCARINA_ACTION_TEACH_MINUET && ocarinaAction <= OCARINA_ACTION_TEACH_STORMS) {
        return OCARINA_ACTION_TEACH_MINUET;
    }

    if (ocarinaAction >= OCARINA_ACTION_PLAYBACK_MINUET && ocarinaAction <= OCARINA_ACTION_PLAYBACK_STORMS) {
        return OCARINA_ACTION_PLAYBACK_MINUET;
    }

    return OCARINA_ACTION_UNK_0;
}

/*
 * Changes "teach" and "play back" ocarina actions for vanilla songs to the action of the song now on that location
 */
u16 Randomizer_RemapSongAction(const u16 ocarinaAction, u8* songLocation) {
    const u16 songActionBase = Randomizer_GetSongActionBase(ocarinaAction);

    if (songActionBase == OCARINA_ACTION_UNK_0) {
        return ocarinaAction;
    }

    *songLocation = ITEM_SONG_MINUET + gOcarinaSongItemMap[ocarinaAction - songActionBase];

    return songActionBase + gOcarinaSongItemMap[Randomizer_GetSongAt(*songLocation) - ITEM_SONG_MINUET];
}

// The song location whose "You learned" text this is, or ITEM_NONE
static u8 Randomizer_FindLearnedTextLocation(const u16 textId) {
    for (size_t i = 0; i < ARRAY_COUNT(sLearnedTextIds); i++) {
        if (sLearnedTextIds[i] == textId) {
            return ITEM_SONG_MINUET + i;
        }
    }

    return ITEM_NONE;
}

u8 Randomizer_GetCsOriginalSongLocation(const bool isOcarinaAction, const u16 textId) {
    if (!isOcarinaAction) {
        return Randomizer_FindLearnedTextLocation(textId);
    }

    const u16 songActionBase = Randomizer_GetSongActionBase(textId);

    if (songActionBase == OCARINA_ACTION_UNK_0) {
        return ITEM_NONE;
    }

    return ITEM_SONG_MINUET + gOcarinaSongItemMap[textId - songActionBase];
}

u16 Randomizer_RemapLearnedTextId(const u16 textId) {
    const u8 songLocation = Randomizer_FindLearnedTextLocation(textId);

    if (songLocation == ITEM_NONE) {
        return textId;
    }

    return sLearnedTextIds[Randomizer_GetSongAt(songLocation) - ITEM_SONG_MINUET];
}

SceneID Randomizer_GetDungeonScene(const SceneID scene) {
    if (scene >= SCENE_DEKU_TREE_BOSS && scene <= SCENE_SHADOW_TEMPLE_BOSS) {
        return scene - SCENE_DEKU_TREE_BOSS;
    }

    if ((scene >= SCENE_INSIDE_GANONS_CASTLE && scene <= SCENE_INSIDE_GANONS_CASTLE_COLLAPSE) ||
        (scene >= SCENE_GANONDORF_BOSS && scene <= SCENE_GANONS_TOWER_COLLAPSE_EXTERIOR) || scene == SCENE_GANON_BOSS) {
        return SCENE_GANONS_TOWER;
    }

    return scene;
}

GetItemID Randomizer_GetScaleItem(const GetItemID vanillaItem) {
    if (!gSaveContext.save.randomizer.generated) {
        return vanillaItem;
    }

    return (CUR_UPG_VALUE(UPG_SCALE) == 0) ? GI_SCALE_SILVER : GI_SCALE_GOLDEN;
}

// Same hold time as the pause menu page turn
#define LIST_WRAP_DELAY 10

s16 Randomizer_MoveListCursor(s16* wrapTimer, const s16 index, const s16 last, const s16 stepStickY,
                              const s8 heldStickY) {
    const bool heldUp = heldStickY > 30;
    const bool heldDown = heldStickY < -30;

    if ((heldDown && index == last) || (heldUp && index == 0)) {
        (*wrapTimer)++;
        if (*wrapTimer != 0 && *wrapTimer < LIST_WRAP_DELAY) {
            return index;
        }

        // Below -1 counts the same hold again before moving on from the wrap
        *wrapTimer = -1 - LIST_WRAP_DELAY;
        return heldDown ? 0 : last;
    }

    if (*wrapTimer < -1 && (heldUp || heldDown)) {
        (*wrapTimer)++;
        if (*wrapTimer < -1) {
            return index;
        }

        *wrapTimer = 0;
        return heldDown ? index + 1 : index - 1;
    }

    // Starting at -1 makes a fresh push at an end wrap at once
    const bool restingAtEnd = !heldUp && !heldDown && (index == 0 || index == last);

    *wrapTimer = restingAtEnd ? -1 : 0;

    if (stepStickY < -30 && index < last) {
        return index + 1;
    }

    if (stepStickY > 30 && index > 0) {
        return index - 1;
    }

    return index;
}
