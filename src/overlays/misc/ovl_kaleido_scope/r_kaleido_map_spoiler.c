#include "r_kaleido_scope.h"

#include "array_count.h"
#include "color.h"
#include "controller.h"
#include "font.h"
#include "gfx.h"
#include "gfx_setupdl.h"
#include "interface.h"
#include "inventory.h"
#include "item.h"
#include "message.h"
#include "randomizer_play.h"
#include "save.h"
#include "sfx.h"
#include "sram.h"
#include "ss_sram.h"
#include "z_math.h"
#include "zelda_arena.h"

#include <stddef.h>

#define SPOILER_MAX_GLYPH_REQUESTS 348
#define SPOILER_UNIQUE_GLYPH_COUNT 58
#define SPOILER_TEXT_DL_SIZE (SPOILER_MAX_GLYPH_REQUESTS * 4 + SPOILER_UNIQUE_GLYPH_COUNT * 8 + 1)

typedef struct SpoilerLocationRow {
    const char* name;
    SceneID scene;
    u8 flag;
    u8 type;
    WorldMapPoint worldMapPoint; // WORLD_MAP_POINT_MAX for dungeon-interior rows, which only ever show via scene match
    WorldMapArea area;           // WORLD_MAP_AREA_MAX for rows that should always show once their scene/point matches
} SpoilerLocationRow;

typedef struct SpoilerItemNameRow {
    GetItemID id;
    const char* name;
} SpoilerItemNameRow;

static SpoilerLocationRow sSpoilerLocations[] = {
#define DEFINE_LOCATION(name, type, scene, flag, worldMapPoint, area, ...) \
    { name, scene, flag, type, worldMapPoint, area },
#include "tables/randomizer/location_table.h"
#undef DEFINE_LOCATION
};

static SpoilerItemNameRow sSpoilerItemNames[] = {
#define DEFINE_ITEM(item, getItem, name, ...) { getItem, name },
#include "tables/randomizer/item_table.h"
#undef DEFINE_ITEM
};

typedef enum KaleidoMapSpoilerState {
    KALEIDO_MAP_SPOILER_CLOSED,
    KALEIDO_MAP_SPOILER_OPENING,
    KALEIDO_MAP_SPOILER_OPEN,
} KaleidoMapSpoilerState;

typedef enum SpoilerAreaMode {
    SPOILER_AREA_DUNGEON,
    SPOILER_AREA_WORLD_MAP,
} SpoilerAreaMode;

static KaleidoMapSpoilerState sSpoilerState = KALEIDO_MAP_SPOILER_CLOSED;
static SpoilerAreaMode sAreaMode;
static SceneID sAreaScene;
static WorldMapPoint sAreaWorldMapPoint;
static s16 sCursor;
static s16 sScrollOffset;
static Gfx* sSpoilerTextDL[2];
static u8 sSpoilerTextDLIndex;

bool KaleidoMapSpoiler_IsOpen(void) {
    return sSpoilerState != KALEIDO_MAP_SPOILER_CLOSED;
}

bool KaleidoMapSpoiler_IsOfferedOn(u16 pageIndex) {
    return (pageIndex == PAUSE_MAP) && gSaveContext.save.randomizer.generated;
}

static bool KaleidoMapSpoiler_HasListedRows(void);

static void KaleidoMapSpoiler_TryOpen(Input* input) {
    if (!gSaveContext.save.randomizer.generated) {
        return;
    }

    if ((sSpoilerState != KALEIDO_MAP_SPOILER_CLOSED) || !CHECK_BTN_ALL(input->press.button, BTN_A)) {
        return;
    }

    if (!KaleidoMapSpoiler_HasListedRows()) {
        SFX_PLAY_CENTERED(NA_SE_SY_ERROR);
        return;
    }

    for (u8 index = 0; index < 2; index++) {
        sSpoilerTextDL[index] =
            ZELDA_ARENA_MALLOC(SPOILER_TEXT_DL_SIZE * sizeof(Gfx), "../r_kaleido_map_spoiler.c", __LINE__);
        if (sSpoilerTextDL[index] == NULL) {
            if (index == 1) {
                ZELDA_ARENA_FREE(sSpoilerTextDL[0], "../r_kaleido_map_spoiler.c", __LINE__);
            }
            return;
        }
    }

    sSpoilerTextDLIndex = 0;
    sCursor = 0;
    sScrollOffset = 0;
    sSpoilerState = KALEIDO_MAP_SPOILER_OPENING;
}

void KaleidoMapSpoiler_HandleDungeonMapInput(Input* input, SceneID sceneId) {
    sAreaMode = SPOILER_AREA_DUNGEON;
    sAreaScene = Randomizer_GetDungeonScene(sceneId);
    KaleidoMapSpoiler_TryOpen(input);
}

void KaleidoMapSpoiler_HandleWorldMapInput(Input* input, WorldMapPoint hoveredPoint) {
    sAreaMode = SPOILER_AREA_WORLD_MAP;
    sAreaWorldMapPoint = hoveredPoint;
    KaleidoMapSpoiler_TryOpen(input);
}

static bool KaleidoMapSpoiler_RowIsRevealed(const SpoilerLocationRow* row) {
    if (row->area == WORLD_MAP_AREA_MAX) {
        return true;
    }

    return (gSaveContext.save.info.worldMapAreaData & gBitFlags[row->area]) != 0;
}

static bool KaleidoMapSpoiler_RowIsShuffled(const SpoilerLocationRow* row) {
    if (row->type == SONG_LOCATION) {
        return gSaveContext.save.randomizer.shuffleSongs != SHUFFLE_SONGS_NONE;
    }

    return gSaveContext.save.randomizer.shuffleChests;
}

static bool KaleidoMapSpoiler_RowIsListed(const SpoilerLocationRow* row) {
    if (!KaleidoMapSpoiler_RowIsRevealed(row) || !KaleidoMapSpoiler_RowIsShuffled(row)) {
        return false;
    }

    if (sAreaMode == SPOILER_AREA_DUNGEON) {
        return Randomizer_GetDungeonScene(row->scene) == sAreaScene;
    }

    return row->worldMapPoint == sAreaWorldMapPoint;
}

static bool KaleidoMapSpoiler_HasListedRows(void) {
    for (s32 i = 0; i < ARRAY_COUNT(sSpoilerLocations); i++) {
        if (KaleidoMapSpoiler_RowIsListed(&sSpoilerLocations[i])) {
            return true;
        }
    }

    return false;
}

// Flags_GetTreasure only reads the currently-loaded scene; rows here span many scenes at once.
static bool KaleidoMapSpoiler_RowIsObtained(PlayState* play, const SpoilerLocationRow* row) {
    if (row->type == SONG_LOCATION) {
        return Randomizer_IsSongLocationCollected(row->flag);
    }

    // The Treasure Chest Game clears its chest flags on every visit and tracks its reward with this flag instead
    if (row->scene == SCENE_TREASURE_BOX_SHOP) {
        return GET_ITEMGETINF(ITEMGETINF_1B) != 0;
    }

    // The currently-loaded scene's flags aren't copied into sceneFlags until it unloads or the game
    // saves, so that one scene must be read live from actorCtx instead.
    u32 chestFlags = ((s16)row->scene == play->sceneId) ? play->actorCtx.flags.chest
                                                        : gSaveContext.save.info.sceneFlags[row->scene].chest;
    return (chestFlags & (1 << row->flag)) != 0;
}

static bool KaleidoMapSpoiler_RowIsUnmasked(const SpoilerLocationRow* row) {
    size_t location = row - sSpoilerLocations;

    return (gSaveContext.save.spoilerUnmasked[location >> 3] & gBitFlags[location & 7]) != 0;
}

// Runs to the end of Save, padding included, so the SRAM transfer is never an odd size
#define SPOILER_SRAM_SIZE (sizeof(Save) - offsetof(Save, spoilerUnmasked))

static void KaleidoMapSpoiler_UnmaskRow(const SpoilerLocationRow* row) {
    size_t location = row - sSpoilerLocations;

    gSaveContext.save.spoilerUnmasked[location >> 3] |= gBitFlags[location & 7];

    // The bits' place in gSaveContext is not sure to suit a transfer, this copy is
    ALIGNED(8) u8 sramData[SPOILER_SRAM_SIZE];

    bcopy(gSaveContext.save.spoilerUnmasked, sramData, sizeof(sramData));
    SsSram_ReadWrite(OS_K1_TO_PHYSICAL(0xA8000000) + gSramSlotOffsets[gSaveContext.fileNum] +
                         offsetof(Save, spoilerUnmasked),
                     sramData, sizeof(sramData), OS_WRITE);
}

static const char* KaleidoMapSpoiler_GetItemName(const SpoilerLocationRow* row) {
    GetItemID giIndex = gSaveContext.save.randomizer.locationItems[row - sSpoilerLocations];

    for (s32 i = 0; i < ARRAY_COUNT(sSpoilerItemNames); i++) {
        if (sSpoilerItemNames[i].id == giIndex) {
            return sSpoilerItemNames[i].name;
        }
    }

    return "Unknown Item";
}

static void KaleidoMapSpoiler_Close(PlayState* play) {
    sSpoilerState = KALEIDO_MAP_SPOILER_CLOSED;
    ZELDA_ARENA_FREE(sSpoilerTextDL[0], "../r_kaleido_map_spoiler.c", __LINE__);
    ZELDA_ARENA_FREE(sSpoilerTextDL[1], "../r_kaleido_map_spoiler.c", __LINE__);
    Interface_LoadActionLabelB(play, DO_ACTION_SAVE);
}

void KaleidoMapSpoiler_ForceClose(PlayState* play) {
    if (sSpoilerState != KALEIDO_MAP_SPOILER_CLOSED) {
        KaleidoMapSpoiler_Close(play);
    }
}

#define SPOILER_FONT_SCALE 0.6f
#define SPOILER_BOX_X1 49
#define SPOILER_BOX_Y1 61
#define SPOILER_BOX_X2 271
#define SPOILER_BOX_Y2 192
#define SPOILER_MARGIN 8
#define SPOILER_MARGIN_V 5
#define SPOILER_ROW_HEIGHT 10
#define SPOILER_ENTRY_HEIGHT (2 * SPOILER_ROW_HEIGHT)
#define SPOILER_LINE_X1 (SPOILER_BOX_X1 + SPOILER_MARGIN)
#define SPOILER_LINE_X2 (SPOILER_BOX_X2 - SPOILER_MARGIN)
#define SPOILER_LINE_WIDTH (SPOILER_LINE_X2 - SPOILER_LINE_X1)
#define SPOILER_VISIBLE_ROWS 6
// Scroll arrows
#define SPOILER_ARROW_GLYPH (0xA9 - ' ')
#define SPOILER_ARROW_SIZE 10
#define SPOILER_ARROW_X (SPOILER_LINE_X2 - 1)
#define SPOILER_ARROW_UP_Y (SPOILER_BOX_Y1)
#define SPOILER_ARROW_DOWN_Y (SPOILER_ARROW_UP_Y + SPOILER_VISIBLE_ROWS * SPOILER_ENTRY_HEIGHT)
#define SPOILER_ITEM_X2 (SPOILER_ARROW_X - 2)
#define SPOILER_CURSOR_SIZE 8
// A fixed length, so the mask does not hint at the item through its width
#define SPOILER_ITEM_MASK "******"

static MessageGlyph sSpoilerGlyphs[SPOILER_MAX_GLYPH_REQUESTS];

void KaleidoMapSpoiler_Draw(PlayState* play) {
    Input* input = &play->state.input[0];
    s32 rowCount;
    s32 maxScroll;
    s32 matchIndex;
    s32 i;

    MessageTextBatch batch = {
        .glyphs = sSpoilerGlyphs,
        .capacity = ARRAY_COUNT(sSpoilerGlyphs),
        .scale = SPOILER_FONT_SCALE,
    };

    rowCount = 0;
    for (i = 0; i < ARRAY_COUNT(sSpoilerLocations); i++) {
        if (KaleidoMapSpoiler_RowIsListed(&sSpoilerLocations[i])) {
            rowCount++;
        }
    }

    maxScroll = CLAMP_MIN(rowCount - SPOILER_VISIBLE_ROWS, 0);

    static s16 sWrapTimer;
    s16 cursor =
        Randomizer_MoveListCursor(&sWrapTimer, sCursor, rowCount - 1, play->pauseCtx.stickAdjY, input->rel.stick_y);

    if (cursor != sCursor) {
        SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
        sCursor = cursor;
    }

    if (sCursor < sScrollOffset) {
        sScrollOffset = sCursor;
    } else if (sCursor >= sScrollOffset + SPOILER_VISIBLE_ROWS) {
        sScrollOffset = sCursor - SPOILER_VISIBLE_ROWS + 1;
    }

    const SpoilerLocationRow* cursorRow = NULL;
    bool cursorRowShown = true;

    OPEN_DISPS(play->state.gfxCtx, "../r_kaleido_map_spoiler.c", __LINE__);

    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 0, 0, 220);
    gDPFillRectangle(POLY_OPA_DISP++, SPOILER_BOX_X1, SPOILER_BOX_Y1, SPOILER_BOX_X2, SPOILER_BOX_Y2);
    gDPPipeSync(POLY_OPA_DISP++);

    Gfx_SetupDL_39Opa(play->state.gfxCtx);

    gDPSetAlphaCompare(POLY_OPA_DISP++, G_AC_NONE);
    gDPSetCombineLERP(POLY_OPA_DISP++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0,
                      PRIMITIVE, 0);

    // Position
    matchIndex = 0;
    for (i = 0; i < ARRAY_COUNT(sSpoilerLocations); i++) {
        const SpoilerLocationRow* row = &sSpoilerLocations[i];
        s32 visibleRow;
        s16 y;
        bool obtained;
        const char* itemName;

        if (!KaleidoMapSpoiler_RowIsListed(row)) {
            continue;
        }

        visibleRow = matchIndex - sScrollOffset;
        matchIndex++;

        if ((visibleRow < 0) || (visibleRow >= SPOILER_VISIBLE_ROWS)) {
            continue;
        }

        y = SPOILER_BOX_Y1 + SPOILER_MARGIN_V + visibleRow * SPOILER_ENTRY_HEIGHT;
        obtained = KaleidoMapSpoiler_RowIsObtained(play, row);
        bool shown = obtained || KaleidoMapSpoiler_RowIsUnmasked(row);
        itemName = shown ? KaleidoMapSpoiler_GetItemName(row) : SPOILER_ITEM_MASK;

        if (visibleRow == sCursor - sScrollOffset) {
            cursorRow = row;
            cursorRowShown = shown;
        }

        Color_RGBA8 color = obtained ? (Color_RGBA8){ 0, 255, 0, 255 } : (Color_RGBA8){ 255, 255, 255, 255 };
        s16 itemX = SPOILER_ITEM_X2 - Message_WalkText(&batch, itemName, 0, 0, SPOILER_LINE_WIDTH, color, false);

        Message_WalkText(&batch, row->name, SPOILER_LINE_X1, y, SPOILER_LINE_WIDTH, color, true);
        Message_WalkText(&batch, itemName, itemX, y + SPOILER_ROW_HEIGHT, SPOILER_LINE_WIDTH, color, true);
    }

    s16 arrowStep = (FONT_CHAR_TEX_HEIGHT << 10) / SPOILER_ARROW_SIZE;

    gDPPipeSync(POLY_OPA_DISP++);
    gDPLoadTextureBlock_4b(POLY_OPA_DISP++, &play->msgCtx.font.charsetBuf[SPOILER_ARROW_GLYPH * FONT_CHAR_TEX_SIZE],
                           G_IM_FMT_I, FONT_CHAR_TEX_WIDTH, FONT_CHAR_TEX_HEIGHT, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                           G_TX_MIRROR | G_TX_WRAP, G_TX_NOMASK, 4, G_TX_NOLOD, G_TX_NOLOD);

    // Cursor. The flipped rectangle turns the down arrow to point right
    {
        s16 cursorY = SPOILER_BOX_Y1 + SPOILER_MARGIN_V + (sCursor - sScrollOffset) * SPOILER_ENTRY_HEIGHT +
                      SPOILER_ROW_HEIGHT + 1;
        s16 cursorStep = (FONT_CHAR_TEX_HEIGHT << 10) / SPOILER_CURSOR_SIZE;

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255);
        gSPTextureRectangleFlip(POLY_OPA_DISP++, SPOILER_LINE_X1 << 2, cursorY << 2,
                                (SPOILER_LINE_X1 + SPOILER_CURSOR_SIZE) << 2, (cursorY + SPOILER_CURSOR_SIZE) << 2,
                                G_TX_RENDERTILE, 0, 0, cursorStep, cursorStep);
    }

    // Scroll arrows
    if (maxScroll > 0) {
        u8 upShade = sScrollOffset > 0 ? 255 : 50;
        u8 downShade = sScrollOffset < maxScroll ? 255 : 50;

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, upShade, upShade, upShade, 255);
        gSPTextureRectangle(POLY_OPA_DISP++, SPOILER_ARROW_X << 2, SPOILER_ARROW_UP_Y << 2,
                            (SPOILER_ARROW_X + SPOILER_ARROW_SIZE) << 2, (SPOILER_ARROW_UP_Y + SPOILER_ARROW_SIZE) << 2,
                            G_TX_RENDERTILE, 0, FONT_CHAR_TEX_HEIGHT << 5, arrowStep, arrowStep);

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, downShade, downShade, downShade, 255);
        gSPTextureRectangle(POLY_OPA_DISP++, SPOILER_ARROW_X << 2, SPOILER_ARROW_DOWN_Y << 2,
                            (SPOILER_ARROW_X + SPOILER_ARROW_SIZE) << 2,
                            (SPOILER_ARROW_DOWN_Y + SPOILER_ARROW_SIZE) << 2, G_TX_RENDERTILE, 0, 0, arrowStep,
                            arrowStep);
    }

    // Draw Text
    {
        Gfx* buf = sSpoilerTextDL[sSpoilerTextDLIndex];
        Gfx* textGfx = buf;

        Message_FlushTextBatch(&textGfx, &play->msgCtx.font, &batch);
        gSPEndDisplayList(textGfx++);
        gSPDisplayList(POLY_OPA_DISP++, buf);
        sSpoilerTextDLIndex ^= 1;
    }

    Gfx_SetupDL_42Opa(play->state.gfxCtx);
    gDPSetCombineMode(POLY_OPA_DISP++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

    CLOSE_DISPS(play->state.gfxCtx, "../r_kaleido_map_spoiler.c", __LINE__);

    if (sSpoilerState == KALEIDO_MAP_SPOILER_OPENING) {
        sSpoilerState = KALEIDO_MAP_SPOILER_OPEN;
        Interface_LoadActionLabelB(play, DO_ACTION_RETURN);
    } else if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        KaleidoMapSpoiler_Close(play);
    } else if (CHECK_BTN_ALL(input->press.button, BTN_A) && !cursorRowShown) {
        SFX_PLAY_CENTERED(NA_SE_SY_MESSAGE_END);
        KaleidoMapSpoiler_UnmaskRow(cursorRow);
    }
}
