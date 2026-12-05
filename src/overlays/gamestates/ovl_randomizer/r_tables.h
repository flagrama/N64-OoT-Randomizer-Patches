#ifndef R_RANDOMIZER_LOCATION_TABLE_H
#define R_RANDOMIZER_LOCATION_TABLE_H 1

#include "randomizer.h"

#include "item.h"
#include "randomizer_play.h"
#include "scene.h"
#include "ultra64.h"

typedef struct LocationTableRow {
    RegionEnum regionKey;
    const char* name;
    LocationType type;
    SceneID scene;
    u8 flag;
    ItemID vanillaItem;
} LocationTableRow;

extern LocationTableRow locationTable[LOCATION_TABLE_COUNT];

typedef struct ItemTableRow {
    GetItemID id;
    const char* name;
    ItemType type;
    TriState advancement;
    bool junk;
} ItemTableRow;

extern ItemTableRow itemTable[ITEM_NONE];

typedef struct ExitTableRow {
    u8 regionKey;
    u8 connectedRegion;
} ExitTableRow;

extern ExitTableRow exitTable[EXIT_TABLE_COUNT];
extern u8 exitsByRegion[EXIT_TABLE_COUNT];
extern u8 regionFirstExit[REGION_MAX + 1];
extern u8 locationsByRegion[LOCATION_TABLE_COUNT];

void Tables_BuildIndexes(void);

#endif
