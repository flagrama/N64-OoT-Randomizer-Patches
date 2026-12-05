#ifndef R_LOCATION_H
#define R_LOCATION_H 1

#include "randomizer.h"
#include "r_item.h"
#include "r_search.h"

#include "randomizer_play.h"
#include "ultra64.h"

typedef struct LocationList {
    u32 count;
    u8 ids[LOCATION_TABLE_COUNT];
} LocationList;

void LocationList_Shuffle(LocationList* list);
void LocationList_Erase(LocationList* list, u32 index);

LocationShuffleMode Location_GetMode(u32 location);
bool Location_CanFill(u32 location, Search* search, Item item, bool checkAccess);

#endif
