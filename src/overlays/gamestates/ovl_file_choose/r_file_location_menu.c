#include "file_select.h"
#include "file_select_state.h"

#include "array_count.h"
#include "color.h"
#include "controller.h"
#include "font.h"
#include "gfx_setupdl.h"
#include "message.h"
#include "save.h"
#include "sfx.h"
#include "z_math.h"
#include "libu64/pad.h"
#include "assets/textures/title_static/title_static.h"

#define LOCATION_MENU_LEGEND_Y 24

typedef struct LocationMenuLegendEntry {
    void* texture;
    u16 width;
    s16 x;
} LocationMenuLegendEntry;

static const LocationMenuLegendEntry sLegend[LOCATION_SHUFFLE_MODE_MAX] = {
    { gRandoShuffleENGTex, 64, 63 },
    { gRandoLocationNoProgressENGTex, 96, 112 },
    { gRandoLocationVanillaENGTex, 48, 202 },
};

#define LOCATION_MENU_VISIBLE_ROWS 12
#define LOCATION_MENU_FONT_SCALE 0.6f
#define LOCATION_MENU_X 52
#define LOCATION_MENU_Y 70
#define LOCATION_MENU_ROW_HEIGHT 10

#define LOCATION_MENU_ARROW_GLYPH (0xA9 - ' ')
#define LOCATION_MENU_ARROW_SIZE 10
#define LOCATION_MENU_ARROW_X 270
#define LOCATION_MENU_ARROW_UP_Y LOCATION_MENU_Y
#define LOCATION_MENU_ARROW_DOWN_Y (LOCATION_MENU_Y + (LOCATION_MENU_VISIBLE_ROWS - 1) * LOCATION_MENU_ROW_HEIGHT)
#define LOCATION_MENU_NAME_WIDTH (LOCATION_MENU_ARROW_X - LOCATION_MENU_X - 12)

typedef struct LocationMenuRow {
    const char* name;
    u8 type;
} LocationMenuRow;

static LocationMenuRow sLocations[] = {
#define DEFINE_LOCATION(name, type, scene, flag, worldMapPoint, area, ...) { name, type },
#include "tables/randomizer/location_table.h"
#undef DEFINE_LOCATION
};

static u8 sListRows[ARRAY_COUNT(sLocations)];
static s16 sListCount;
static s16 sListCursor;
static s16 sListScroll;

static MessageGlyph sLocationMenuGlyphs[500];

static const Color_RGB8 sShuffleModeColors[LOCATION_SHUFFLE_MODE_MAX] = {
    { 255, 255, 255 },
    { 255, 255, 0 },
    { 120, 120, 120 },
};

void FileSelect_OpenLocationMenu(GameState* thisx, LocationType type) {
    FileSelectState* this = (FileSelectState*)thisx;

    sListCount = 0;
    for (size_t index = 0; index < ARRAY_COUNT(sLocations); index++) {
        if (sLocations[index].type == type) {
            sListRows[sListCount++] = index;
        }
    }
    sListCursor = 0;
    sListScroll = 0;

    this->configMode = CM_RANDOMIZER_TO_LOCATIONS;
}

void FileSelect_FadeToLocationMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    this->locationsAlpha += 25;

    if (this->locationsAlpha >= 255) {
        this->locationsAlpha = 255;
        this->configMode = CM_LOCATIONS_MENU;
    }
}

void FileSelect_FadeFromLocationMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    this->locationsAlpha -= 25;

    if (this->locationsAlpha <= 0) {
        this->locationsAlpha = 0;
        this->configMode = CM_RANDOMIZER_MENU;
    }
}

void FileSelect_UpdateLocationMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;
    Input* input = &this->state.input[0];

    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CLOSE);
        this->configMode = CM_LOCATIONS_TO_RANDOMIZER;
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_A)) {
        const LocationMenuRow* row = &sLocations[sListRows[sListCursor]];

        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
        LocationShuffleMode mode = (LOCATION_GET_MODE(row - sLocations) + 1) % 3;
        LOCATION_SET_MODE(row - sLocations, mode);
    }

    static s16 sWrapTimer;
    s16 cursor =
        Randomizer_MoveListCursor(&sWrapTimer, sListCursor, sListCount - 1, this->stickAdjY, input->rel.stick_y);

    if (cursor != sListCursor) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
        sListCursor = cursor;
    }

    if (sListCursor < sListScroll) {
        sListScroll = sListCursor;
    } else if (sListCursor >= sListScroll + LOCATION_MENU_VISIBLE_ROWS) {
        sListScroll = sListCursor - LOCATION_MENU_VISIBLE_ROWS + 1;
    }
}

void FileSelect_DrawLocationMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    MessageTextBatch batch = {
        .glyphs = sLocationMenuGlyphs,
        .capacity = ARRAY_COUNT(sLocationMenuGlyphs),
        .scale = LOCATION_MENU_FONT_SCALE,
    };

    u8 alpha = this->locationsAlpha;

    OPEN_DISPS(this->state.gfxCtx, "../z_file_select.c", __LINE__);

    Gfx_SetupDL_39Opa(this->state.gfxCtx);

    // Legend
    gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

    for (s8 mode = 0; mode < LOCATION_SHUFFLE_MODE_MAX; mode++) {
        const LocationMenuLegendEntry* entry = &sLegend[mode];
        Color_RGB8 rgb = sShuffleModeColors[mode];

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, rgb.r, rgb.g, rgb.b, alpha);
        gDPLoadTextureBlock(POLY_OPA_DISP++, entry->texture, G_IM_FMT_IA, G_IM_SIZ_8b, entry->width, 16, 0,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        gSPTextureRectangle(POLY_OPA_DISP++, entry->x << 2, LOCATION_MENU_LEGEND_Y << 2, (entry->x + entry->width) << 2,
                            (LOCATION_MENU_LEGEND_Y + 16) << 2, G_TX_RENDERTILE, 0, 0, 1 << 10, 1 << 10);
    }

    // Menu
    gDPSetAlphaCompare(POLY_OPA_DISP++, G_AC_NONE);
    gDPSetCombineLERP(POLY_OPA_DISP++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0,
                      PRIMITIVE, 0);

    for (s16 offset = 0; offset < LOCATION_MENU_VISIBLE_ROWS && sListScroll + offset < sListCount; offset++) {
        const LocationMenuRow* row = &sLocations[sListRows[sListScroll + offset]];
        Color_RGB8 rgb = sShuffleModeColors[LOCATION_GET_MODE(row - sLocations)];
        Color_RGBA8 color = { rgb.r, rgb.g, rgb.b, alpha };
        s16 y = LOCATION_MENU_Y + offset * LOCATION_MENU_ROW_HEIGHT;

        Message_WalkText(&batch, row->name, LOCATION_MENU_X + 10, y, LOCATION_MENU_NAME_WIDTH, color, true);
    }

    Message_FlushTextBatch(&POLY_OPA_DISP, &this->font, &batch);

    // Cursor
    s16 cursorY = LOCATION_MENU_Y + (sListCursor - sListScroll) * LOCATION_MENU_ROW_HEIGHT + 1;

    gDPPipeSync(POLY_OPA_DISP);
    gDPLoadTextureBlock_4b(POLY_OPA_DISP++, this->font.iconBuf, G_IM_FMT_I, FONT_CHAR_TEX_WIDTH, FONT_CHAR_TEX_HEIGHT,
                           0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                           G_TX_NOLOD, G_TX_NOLOD);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
    gSPTextureRectangle(POLY_OPA_DISP++, LOCATION_MENU_X << 2, cursorY << 2, (LOCATION_MENU_X + 8) << 2,
                        (cursorY + 8) << 2, G_TX_RENDERTILE, 0, 0, 2 << 10, 2 << 10);

    // Scroll arrows. Mirror T to make second copy Up arrow
    if (sListCount > LOCATION_MENU_VISIBLE_ROWS) {
        u8 upShade = sListScroll > 0 ? 255 : 50;
        u8 downShade = sListScroll + LOCATION_MENU_VISIBLE_ROWS < sListCount ? 255 : 50;
        s16 arrowStep = (FONT_CHAR_TEX_HEIGHT << 10) / LOCATION_MENU_ARROW_SIZE;

        gDPPipeSync(POLY_OPA_DISP++);
        gDPLoadTextureBlock_4b(POLY_OPA_DISP++, &this->font.charsetBuf[LOCATION_MENU_ARROW_GLYPH * FONT_CHAR_TEX_SIZE],
                               G_IM_FMT_I, FONT_CHAR_TEX_WIDTH, FONT_CHAR_TEX_HEIGHT, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                               G_TX_MIRROR | G_TX_WRAP, G_TX_NOMASK, 4, G_TX_NOLOD, G_TX_NOLOD);

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, upShade, upShade, upShade, alpha);
        gSPTextureRectangle(POLY_OPA_DISP++, LOCATION_MENU_ARROW_X << 2, LOCATION_MENU_ARROW_UP_Y << 2,
                            (LOCATION_MENU_ARROW_X + LOCATION_MENU_ARROW_SIZE) << 2,
                            (LOCATION_MENU_ARROW_UP_Y + LOCATION_MENU_ARROW_SIZE) << 2, G_TX_RENDERTILE, 0,
                            FONT_CHAR_TEX_HEIGHT << 5, arrowStep, arrowStep);

        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, downShade, downShade, downShade, alpha);
        gSPTextureRectangle(POLY_OPA_DISP++, LOCATION_MENU_ARROW_X << 2, LOCATION_MENU_ARROW_DOWN_Y << 2,
                            (LOCATION_MENU_ARROW_X + LOCATION_MENU_ARROW_SIZE) << 2,
                            (LOCATION_MENU_ARROW_DOWN_Y + LOCATION_MENU_ARROW_SIZE) << 2, G_TX_RENDERTILE, 0, 0,
                            arrowStep, arrowStep);
    }

    CLOSE_DISPS(this->state.gfxCtx, "../z_file_select.c", __LINE__);
}
