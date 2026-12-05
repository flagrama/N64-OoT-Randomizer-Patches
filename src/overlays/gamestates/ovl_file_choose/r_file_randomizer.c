#include "array_count.h"
#include "file_select.h"
#include "file_select_state.h"

#include "controller.h"
#include "message.h"
#include "regs.h"
#include "rumble.h"
#include "sfx.h"
#include "sram.h"
#include "sys_matrix.h"
#include "audio.h"
#include "save.h"
#include "z_lib.h"
#include "z_math.h"
#include "libu64/pad.h"

#include "assets/textures/title_static/title_static.h"

void FileSelect_LoadSave(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    gSaveContext.fileNum = this->buttonIndex;
    Sram_OpenSave(&this->sramCtx);
    if (gSaveContext.save.randomizer.initialized) {
        Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_L, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);

        this->selectMode = SM_FADE_OUT;
        func_800F6964(0xF);
    } else {
        Audio_PlaySfxGeneral(NA_SE_SY_FSEL_DECIDE_S, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale,
                             &gSfxDefaultFreqAndVolScale, &gSfxDefaultReverb);
        this->menuMode = FS_MENU_MODE_CONFIG;
        this->configMode = CM_MAIN_TO_RANDOMIZER;
        // Ensure seed entry screen starts in first column
        this->newFileNameCharCount = 0;
    }
}

void FileSelect_RotateToRandomizerSettings(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    this->windowRot += VREG(16);

    if (this->configMode == CM_SEED_ENTRY_TO_RANDOMIZER) {
        if (this->windowRot >= 942.0f) {
            this->windowRot = 314.0f;
            this->configMode = CM_START_RANDOMIZER_OPTIONS;
        }
    } else {
        if (this->windowRot >= 314.0f) {
            this->windowRot = 314.0f;
            this->configMode = CM_START_RANDOMIZER_OPTIONS;
        }
    }
}

void FileSelect_StartRandomizerOptions(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    this->randomizerAlpha += 25;

    if (this->randomizerAlpha >= 255) {
        this->randomizerAlpha = 255;
        this->configMode = CM_RANDOMIZER_MENU;
    }
}

enum RandomizerSetting {
    SETTING_SEED,
    SETTING_CHEST,
    SETTING_SONG,
};

enum RandomizerSettingType {
    CHOICE,
    STRING,
};

typedef struct RandomizerMenuTextureInfo {
    void* texture;
    u16 width;
    u16 height;
} RandomizerMenuTextureInfo;

typedef struct RandomizerSettingInfo {
    enum RandomizerSetting setting;
    enum RandomizerSettingType type;
    RandomizerMenuTextureInfo* choices;
    u8 choiceCount;
} RandomizerSettingInfo;

static RandomizerMenuTextureInfo sRandomizerToggleOptions[] = {
    { gRandoNoENGTex, 32, 16 },
    { gRandoYesENGTex, 32, 16 },
};

static RandomizerMenuTextureInfo sRandomizerSongOptions[] = {
    { gRandoNoENGTex, 32, 16 },
    { gRandoSongsENGTex, 48, 16 },
    { gRandoAnyENGTex, 32, 16 },
};

static RandomizerSettingInfo sRandomizerSettings[] = {
    { SETTING_SEED, STRING, NULL, 0 },
    { SETTING_CHEST, CHOICE, sRandomizerToggleOptions, ARRAY_COUNT(sRandomizerToggleOptions) },
    { SETTING_SONG, CHOICE, sRandomizerSongOptions, ARRAY_COUNT(sRandomizerSongOptions) },
};

static int sSelectedRandomizerSetting = 0;

static u8 FileSelect_GetRandomizerSetting(enum RandomizerSetting setting) {
    switch (setting) {
        case SETTING_CHEST:
            return gSaveContext.save.randomizer.shuffleChests;
        case SETTING_SONG:
            return gSaveContext.save.randomizer.shuffleSongs;
        default:
            ASSERT(false, "No variable for randomizer setting", __FILE_NAME__, __LINE__);
    }
}

static void FileSelect_SetRandomizerSetting(enum RandomizerSetting setting, u8 value) {
    switch (setting) {
        case SETTING_CHEST:
            gSaveContext.save.randomizer.shuffleChests = value;
            break;
        case SETTING_SONG:
            gSaveContext.save.randomizer.shuffleSongs = value;
            break;
        default:
            ASSERT(false, "No variable for randomizer setting", __FILE_NAME__, __LINE__);
    }
}

void FileSelect_UpdateRandomizerOptionsMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;
    SramContext* sramCtx = &this->sramCtx;
    Input* input = &this->state.input[0];

    if (CHECK_BTN_ALL(input->press.button, BTN_A)) {
        if (sSelectedRandomizerSetting == SETTING_SEED) {
            SFX_PLAY_CENTERED(NA_SE_SY_FSEL_DECIDE_L);
            this->configMode = CM_RANDOMIZER_TO_SEED_ENTRY;
            this->kbdButton = FS_KBD_BTN_NONE;
            this->charPage = FS_CHAR_PAGE_ENG;
            this->kbdX = 0;
            this->kbdY = 0;
            this->charIndex = 0;
            this->charBgAlpha = 0;
            if (this->newFileNameCharCount < 0 || this->newFileNameCharCount > 9) {
                this->newFileNameCharCount = 0;
            }
            this->nameEntryBoxPosX = 120;
            this->nameEntryBoxAlpha = 0;
        } else if (sSelectedRandomizerSetting == SETTING_CHEST) {
            SFX_PLAY_CENTERED(NA_SE_SY_FSEL_DECIDE_L);
            FileSelect_OpenLocationMenu(thisx, CHEST_LOCATION);
        } else if (sSelectedRandomizerSetting == SETTING_SONG) {
            SFX_PLAY_CENTERED(NA_SE_SY_FSEL_DECIDE_L);
            FileSelect_OpenLocationMenu(thisx, SONG_LOCATION);
        }
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CLOSE);
        this->configMode = CM_RANDOMIZER_TO_MAIN;
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_START)) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_DECIDE_L);
        Rumble_Request(300.0f, 180, 20, 100);
        gSaveContext.save.randomizer.initialized = true;
        Sram_WriteSave(sramCtx);
        this->menuMode = FS_MENU_MODE_SELECT;
        this->selectMode = SM_FADE_OUT;
        func_800F6964(0xF);
        return;
    }

    RandomizerSettingInfo* selected = &sRandomizerSettings[sSelectedRandomizerSetting];
    s32 step = (this->stickAdjX > 30) - (this->stickAdjX < -30);

    if (step != 0 && selected->type == CHOICE) {
        // Left of the first choice wraps to the last and right of the last to the first
        u8 choice =
            (FileSelect_GetRandomizerSetting(selected->setting) + selected->choiceCount + step) % selected->choiceCount;

        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
        FileSelect_SetRandomizerSetting(selected->setting, choice);
    }

    if (this->stickAdjY < -30) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
        sSelectedRandomizerSetting++;
        if (sSelectedRandomizerSetting > ARRAY_COUNT(sRandomizerSettings) - 1) {
            sSelectedRandomizerSetting = 0;
        }
    } else if (this->stickAdjY > 30) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
        sSelectedRandomizerSetting--;
        if (sSelectedRandomizerSetting < 0) {
            sSelectedRandomizerSetting = ARRAY_COUNT(sRandomizerSettings) - 1;
        }
    }
}

void FileSelect_RotateToMainFromRandomizer(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    this->windowRot += VREG(16);

    if (this->windowRot > 500) {
        this->newFileNameCharCount = 0;
        this->seed[this->selectedFileIndex] = 0;
        Lib_MemSet(this->seedChars[this->selectedFileIndex], sizeof(this->seedChars[0]), FILENAME_SPACE);
    }

    if (this->windowRot >= 628.0f) {
        this->windowRot = 0.0f;
        this->randomizerAlpha = 0;
        this->configMode = CM_MAIN_MENU;
        this->menuMode = FS_MENU_MODE_SELECT;
        this->selectMode = SM_CONFIRM_FILE;
    }
}

void FileSelect_SetRandomizerSettingsVtx(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    OPEN_DISPS(this->state.gfxCtx, __FILE_NAME__, __LINE__);

    gDPPipeSync(POLY_OPA_DISP++);

    CLOSE_DISPS(this->state.gfxCtx, __FILE_NAME__, __LINE__);
}

typedef enum RandomizerTitleLabel {
    RANDO_TITLE_SETTINGS,
    RANDO_TITLE_LOCATION_SHUFFLE
} RandomizerTitleLabel;

static void* sRandomizerTitleLabels[] = {
    gRandoSettingsENGTex,
    gRandoLocationShuffleENGTex,
};

static RandomizerMenuTextureInfo sRandomizerMenuHeaders[] = {
    { gRandoShuffleENGTex, 64, 16 },
};

void* sRandomizerSettingButtonTextures[] = {
    gRandoSeedButtonENGTex,
};

static void* sRandomizerSettingsLabels[] = {
    gRandoChestsENGTex,
    gRandoSongsENGTex,
};

void FileSelect_DrawRandomizerSettings(GameState* thisx) {
    static s16 cursorPrimRed = 255;
    static s16 cursorPrimGreen = 255;
    static s16 cursorPrimBlue = 255;
    static s16 cursorEnvRed = 0;
    static s16 cursorEnvGreen = 0;
    static s16 cursorEnvBlue = 0;
    static s16 cursorPulseDir = 1;
    static s16 cursorFlashTimer = 20;
    static s16 cursorPrimColors[][3] = {
        { 255, 255, 255 },
        { 0, 255, 255 },
    };
    static s16 cursorEnvColors[][3] = {
        { 0, 0, 0 },
        { 0, 150, 150 },
    };
    FileSelectState* this = (FileSelectState*)thisx;
    u8 alpha = 255 - this->locationsAlpha;
    s16 cursorRed;
    s16 cursorGreen;
    s16 cursorBlue;

    OPEN_DISPS(this->state.gfxCtx, __FILE_NAME__, __LINE__);

    cursorRed = ABS(cursorPrimRed - cursorPrimColors[cursorPulseDir][0]) / cursorFlashTimer;
    cursorGreen = ABS(cursorPrimGreen - cursorPrimColors[cursorPulseDir][1]) / cursorFlashTimer;
    cursorBlue = ABS(cursorPrimBlue - cursorPrimColors[cursorPulseDir][2]) / cursorFlashTimer;

    if (cursorPrimRed >= cursorPrimColors[cursorPulseDir][0]) {
        cursorPrimRed -= cursorRed;
    } else {
        cursorPrimRed += cursorRed;
    }

    if (cursorPrimGreen >= cursorPrimColors[cursorPulseDir][1]) {
        cursorPrimGreen -= cursorGreen;
    } else {
        cursorPrimGreen += cursorGreen;
    }

    if (cursorPrimBlue >= cursorPrimColors[cursorPulseDir][2]) {
        cursorPrimBlue -= cursorBlue;
    } else {
        cursorPrimBlue += cursorBlue;
    }

    cursorRed = ABS(cursorEnvRed - cursorEnvColors[cursorPulseDir][0]) / cursorFlashTimer;
    cursorGreen = ABS(cursorEnvGreen - cursorEnvColors[cursorPulseDir][1]) / cursorFlashTimer;
    cursorBlue = ABS(cursorEnvBlue - cursorEnvColors[cursorPulseDir][2]) / cursorFlashTimer;

    if (cursorEnvRed >= cursorEnvColors[cursorPulseDir][0]) {
        cursorEnvRed -= cursorRed;
    } else {
        cursorEnvRed += cursorRed;
    }

    if (cursorEnvGreen >= cursorEnvColors[cursorPulseDir][1]) {
        cursorEnvGreen -= cursorGreen;
    } else {
        cursorEnvGreen += cursorGreen;
    }

    if (cursorEnvBlue >= cursorEnvColors[cursorPulseDir][2]) {
        cursorEnvBlue -= cursorBlue;
    } else {
        cursorEnvBlue += cursorBlue;
    }

    if (--cursorFlashTimer == 0) {
        cursorPrimRed = cursorPrimColors[cursorPulseDir][0];
        cursorPrimGreen = cursorPrimColors[cursorPulseDir][1];
        cursorPrimBlue = cursorPrimColors[cursorPulseDir][2];

        cursorEnvRed = cursorEnvColors[cursorPulseDir][0];
        cursorEnvGreen = cursorEnvColors[cursorPulseDir][1];
        cursorEnvBlue = cursorEnvColors[cursorPulseDir][2];

        cursorFlashTimer = 20;

        if (++cursorPulseDir > 1) {
            cursorPulseDir = 0;
        }
    }

    // Headers
    gSPVertex(POLY_OPA_DISP++, &gRandoMenuHeadersVtx[8], 8, 0);

    gDPPipeSync(POLY_OPA_DISP++);

    gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);

    for (int i = 0, vtx = 0; i < ARRAY_COUNT(sRandomizerMenuHeaders); i++, vtx += 4) {
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);

        gDPLoadTextureBlock(POLY_OPA_DISP++, sRandomizerMenuHeaders[i].texture, G_IM_FMT_IA, G_IM_SIZ_8b,
                            sRandomizerMenuHeaders[i].width, sRandomizerMenuHeaders[i].height, 0,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        gSP1Quadrangle(POLY_OPA_DISP++, vtx, vtx + 2, vtx + 3, vtx + 1, 0);

        // Divider line
        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 0, 255, 255, alpha);
        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

        gDPLoadTextureBlock_4b(POLY_OPA_DISP++, gFileSelOptionsDividerTex, G_IM_FMT_IA, 256, 2, 0,
                               G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                               G_TX_NOLOD, G_TX_NOLOD);

        vtx += 4;

        Matrix_Push();
        Matrix_Translate(0.0f, 0.1f, 0.0f, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, this->state.gfxCtx, "../z_file_nameset_PAL.c", 1009);
        gSP1Quadrangle(POLY_OPA_DISP++, vtx, vtx + 2, vtx + 3, vtx + 1, 0);
        Matrix_Pop();
    }

    gSPVertex(POLY_OPA_DISP++, &gRandoMenuHeadersVtx[16], 4 * ARRAY_COUNT(sRandomizerSettingsLabels), 0);

    gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);

    for (int i = 0, vtx = 0; i < ARRAY_COUNT(sRandomizerSettingsLabels); i++, vtx += 4) {
        gDPLoadTextureBlock(POLY_OPA_DISP++, sRandomizerSettingsLabels[i], G_IM_FMT_IA, G_IM_SIZ_8b, 48, 16, 0,
                            G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD,
                            G_TX_NOLOD);
        gSP1Quadrangle(POLY_OPA_DISP++, vtx, vtx + 2, vtx + 3, vtx + 1, 0);
    }

    // Settings
    for (int i = 0, vtx = 0; i < ARRAY_COUNT(sRandomizerSettings); i++) {
        switch (sRandomizerSettings[i].type) {
            case CHOICE:
                gDPPipeSync(POLY_OPA_DISP++);
                gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                                  PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
                // Settings choices
                gSPVertex(POLY_OPA_DISP++, &gRandoMenuSettingsVtx[vtx], 4 * sRandomizerSettings[i].choiceCount, 0);
                for (int j = 0, vtxOffset = 0; j < sRandomizerSettings[i].choiceCount; j++, vtx += 4, vtxOffset += 4) {
                    RandomizerMenuTextureInfo* options = sRandomizerSettings[i].choices;

                    gDPPipeSync(POLY_OPA_DISP++);
                    if (j == FileSelect_GetRandomizerSetting(sRandomizerSettings[i].setting)) {
                        if (i == sSelectedRandomizerSetting) {
                            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, cursorPrimRed, cursorPrimGreen, cursorPrimBlue,
                                            alpha);
                            gDPSetEnvColor(POLY_OPA_DISP++, cursorEnvRed, cursorEnvGreen, cursorEnvBlue, 255);
                        } else {
                            gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, alpha);
                            gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);
                        }
                    } else {
                        gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 120, 120, 120, alpha);
                        gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);
                    }

                    gDPLoadTextureBlock(POLY_OPA_DISP++, options[j].texture, G_IM_FMT_IA, G_IM_SIZ_8b, options[j].width,
                                        options[j].height, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP,
                                        G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);

                    gSP1Quadrangle(POLY_OPA_DISP++, vtxOffset, 2 + vtxOffset, 3 + vtxOffset, 1 + vtxOffset, 0);
                }
                break;
            case STRING:
                gDPPipeSync(POLY_OPA_DISP++);
                gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                                  PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);

                // draw seed button, textbox, and text
                FileSelect_DrawFileSeedInfo(thisx, gRandoMenuSettingsVtx, this->selectedFileIndex);
                vtx += 52;

                gSPVertex(POLY_OPA_DISP++, &gRandoMenuSettingsVtx[vtx], 4, 0);

                if (i == sSelectedRandomizerSetting) {
                    gDPPipeSync(POLY_OPA_DISP++);
                    gDPSetCombineLERP(POLY_OPA_DISP++, 1, 0, PRIMITIVE, 0, TEXEL0, 0, PRIMITIVE, 0, 1, 0, PRIMITIVE, 0,
                                      TEXEL0, 0, PRIMITIVE, 0);
                    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, this->highlightColor[0], this->highlightColor[1],
                                    this->highlightColor[2],
                                    this->randomizerAlpha == 255 && this->locationsAlpha == 0 ? this->highlightColor[3]
                                                                                              : 0);
                    gDPLoadTextureBlock(POLY_OPA_DISP++, gFileSelBigButtonHighlightTex, G_IM_FMT_I, G_IM_SIZ_8b, 72, 24,
                                        0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK,
                                        G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                    gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);
                }
                vtx += 4;
                break;
            default:
        }
    }

    CLOSE_DISPS(this->state.gfxCtx, __FILE_NAME__, __LINE__);
}

void FileSelect_DrawRandomizerMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;

    OPEN_DISPS(this->state.gfxCtx, __FILE_NAME__, __LINE__);

    gDPPipeSync(POLY_OPA_DISP++);

    gDPSetCombineLERP(POLY_OPA_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, 255 - this->locationsAlpha);
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 0);

    gSPVertex(POLY_OPA_DISP++, gRandoMenuHeadersVtx, 4, 0);

    gDPLoadTextureBlock(POLY_OPA_DISP++, sRandomizerTitleLabels[RANDO_TITLE_SETTINGS], G_IM_FMT_IA, G_IM_SIZ_8b, 176,
                        16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                        G_TX_NOLOD, G_TX_NOLOD);
    gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

    gDPPipeSync(POLY_OPA_DISP++);

    gDPSetPrimColor(POLY_OPA_DISP++, 0, 0, 255, 255, 255, this->locationsAlpha);

    gDPLoadTextureBlock(POLY_OPA_DISP++, sRandomizerTitleLabels[RANDO_TITLE_LOCATION_SHUFFLE], G_IM_FMT_IA, G_IM_SIZ_8b,
                        176, 16, 0, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMIRROR | G_TX_WRAP, G_TX_NOMASK, G_TX_NOMASK,
                        G_TX_NOLOD, G_TX_NOLOD);
    gSP1Quadrangle(POLY_OPA_DISP++, 0, 2, 3, 1, 0);

    if (this->locationsAlpha < 255) {
        FileSelect_DrawRandomizerSettings(&this->state);
    }

    gDPPipeSync(POLY_OPA_DISP++);

    if (this->locationsAlpha > 0) {
        FileSelect_DrawLocationMenu(&this->state);
    }

    CLOSE_DISPS(this->state.gfxCtx, __FILE_NAME__, __LINE__);
}
