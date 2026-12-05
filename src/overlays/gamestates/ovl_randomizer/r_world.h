#ifndef R_WORLD_H
#define R_WORLD_H 1

#include "randomizer.h"
#include "r_item.h"
#include "r_location.h"

#include "ultra64.h"

typedef struct Dungeon Dungeon;
typedef struct World World;

struct Dungeon {
    const char* name;
    bool map;
    bool compass;
    bool bossKey;
    u8 smallKeys;
};

struct World {
    u8 placedItems[LOCATION_TABLE_COUNT];
    ItemList itemPool;
    Dungeon dungeons[12];
};

World World_BuildWorldGraph();
void World_SetDungeonNames(World* world);
void World_GetUnfilledLocations(World* world, LocationList* list, u32 typeMask);
void World_GetRestrictedDungeonItems(World* world, ItemList* list);

#endif
