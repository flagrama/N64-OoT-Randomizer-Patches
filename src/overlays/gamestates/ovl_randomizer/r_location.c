#include "r_location.h"

#include "r_tables.h"

#include "randomizer_play.h"
#include "save.h"
#include "libc64/qrand.h"

void LocationList_Shuffle(LocationList* list) {
    for (u32 i = 0; i < list->count; i++) {
        u32 pick = i + Rand_Next_Mod(list->count - i);
        u8 picked = list->ids[pick];

        for (u32 j = pick; j > i; j--) {
            list->ids[j] = list->ids[j - 1];
        }

        list->ids[i] = picked;
    }
}

void LocationList_Erase(LocationList* list, u32 index) {
    list->count--;
    for (u32 i = index; i < list->count; i++) {
        list->ids[i] = list->ids[i + 1];
    }
}

LocationShuffleMode Location_GetMode(u32 location) {
    return (location < LOCATION_MAX) ? LOCATION_GET_MODE(location) : LOCATION_SHUFFLE_ANY;
}

bool Location_CanFill(u32 location, Search* search, Item item, bool checkAccess) {
    if (Location_GetMode(location) == LOCATION_SHUFFLE_NO_PROGRESSION && itemTable[item.id].advancement == TRUE) {
        return false;
    }

    ItemType type = itemTable[item.id].type;
    if (type >= BOSS_KEY && type <= SMALL_KEY &&
        Randomizer_GetDungeonScene(locationTable[location].scene) != item.scene) {
        return false;
    }

    return !checkAccess || Search_LocationAccess(search, location, LINK_AGE_EITHER);
}
