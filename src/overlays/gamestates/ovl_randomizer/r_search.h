#ifndef R_SEARCH_H
#define R_SEARCH_H 1

#include "randomizer.h"
#include "r_containers.h"
#include "r_item.h"
#include "r_state.h"

#include "save.h"
#include "ultra64.h"

typedef struct World World;

// Exits that failed their rule
typedef struct ExitQueue {
    u8 count;
    u8 exits[EXIT_TABLE_COUNT];
} ExitQueue;

typedef struct Search Search;
struct Search {
    ExitQueue childQueue;
    ExitQueue adultQueue;
    u32 visitedLocations[BITSET_WORDS(LOCATION_TABLE_COUNT)];
    u32 childRegions[BITSET_WORDS(REGION_MAX)];
    u32 adultRegions[BITSET_WORDS(REGION_MAX)];
    State state;
};

void Search_Init(Search* search);
void Search_Copy(Search* dest, Search const* source);
void Search_Collect(Search* search, Item item);
void Search_CollectAll(Search* search, ItemList const* itemPool);
void Search_CollectProgressionLocations(World* world, Search* search);
void Search_Uncollect(Search* search, Item item);
bool Search_CanReach(Search* search, RegionEnum region, LinkAge age);
bool Search_LocationAccess(Search* search, u32 location, LinkAge age);

#endif
