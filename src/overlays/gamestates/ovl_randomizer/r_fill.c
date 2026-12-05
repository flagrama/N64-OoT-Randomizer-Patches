#include "r_fill.h"

#include "randomizer.h"
#include "r_item.h"
#include "r_location.h"
#include "r_search.h"
#include "r_tables.h"

#include "ultra64.h"
#include "fault.h"
#include "printf.h"
#include "randomizer_play.h"
#include "randomizer_state.h"
#include "game.h"
#include "save.h"
#include "libc64/sprintf.h"

void FillDungeonItemsRestrictive(GameState* gameState, World* world, Search* search, LocationList* fillLocations);
void FillSongsRestrictive(GameState* gameState, World* world, Search* search, LocationList* songLocations,
                          ItemList* songPool);
void FillRestrictive(GameState* gameState, World* world, Search* baseSearch, LocationList* locations,
                     ItemList* itemPool);
void FastFill(World* world, LocationList* locations, ItemList* itemPool);

void DistributeItemsRestrictive(GameState* gameState, World* world) {
    RandomizerState* this = (RandomizerState*)gameState;

    /* Songs shuffled among themselves get their own locations and fill pass, songs shuffled anywhere do not */
    u32 songLocationTypes =
        (gSaveContext.save.randomizer.shuffleSongs == SHUFFLE_SONGS_SONGS) ? (1 << SONG_LOCATION) : 0;

    LocationList fillLocations;
    World_GetUnfilledLocations(world, &fillLocations, ~songLocationTypes);

    LocationList songLocations;
    World_GetUnfilledLocations(world, &songLocations, songLocationTypes);

    /* Start a search cache here */
    Search search;
    Search_Init(&search);
    Search_CollectProgressionLocations(world, &search);

    FillDungeonItemsRestrictive(&this->state, world, &search, &fillLocations);

    if (this->mode == RM_ERROR) {
        return;
    }

    Search_CollectProgressionLocations(world, &search);

    ItemList progItemPool;
    ItemList restItemPool;

    if (songLocations.count != 0) {
        u32 kept = 0;

        progItemPool.count = 0;
        restItemPool.count = 0;

        // Take the songs out of the pool
        for (u32 i = 0; i < world->itemPool.count; i++) {
            Item item = world->itemPool.items[i];

            if (itemTable[item.id].type != SONG) {
                world->itemPool.items[kept++] = item;
            } else if (itemTable[item.id].advancement == TRUE) {
                progItemPool.items[progItemPool.count++] = item;
            } else {
                restItemPool.items[restItemPool.count++] = item;
            }
        }

        world->itemPool.count = kept;

        ItemList_Shuffle(&progItemPool);

        FillSongsRestrictive(&this->state, world, &search, &songLocations, &progItemPool);

        if (this->mode == RM_ERROR) {
            return;
        }

        FastFill(world, &songLocations, &restItemPool);
        Search_CollectProgressionLocations(world, &search);
    }

    progItemPool.count = 0;
    restItemPool.count = 0;

    for (u32 i = 0; i < world->itemPool.count; i++) {
        Item item = world->itemPool.items[i];
        TriState advancement = itemTable[item.id].advancement;

        if (advancement == TRUE) {
            progItemPool.items[progItemPool.count++] = item;
        } else if (advancement == NONE) {
            restItemPool.items[restItemPool.count++] = item;
        }
    }

    ItemList_Shuffle(&progItemPool);
    ItemList_Shuffle(&restItemPool);

    FillRestrictive(&this->state, world, &search, &fillLocations, &progItemPool);

    if (this->mode == RM_ERROR) {
        return;
    }

    FastFill(world, &fillLocations, &restItemPool);
}

void FillDungeonItemsRestrictive(GameState* gameState, World* world, Search* search, LocationList* fillLocations) {
    Search baseSearch;
    Search_Copy(&baseSearch, search);
    Search_CollectAll(&baseSearch, &world->itemPool);
    Search_CollectProgressionLocations(world, &baseSearch);

    ItemList dungeonItems;
    World_GetRestrictedDungeonItems(world, &dungeonItems);

    FillRestrictive(gameState, world, &baseSearch, fillLocations, &dungeonItems);
}

void FillSongsRestrictive(GameState* gameState, World* world, Search* search, LocationList* songLocations,
                          ItemList* songPool) {
    Search baseSearch;
    Search_Copy(&baseSearch, search);
    Search_CollectAll(&baseSearch, &world->itemPool);
    Search_CollectProgressionLocations(world, &baseSearch);

    FillRestrictive(gameState, world, &baseSearch, songLocations, songPool);
}

void FillRestrictive(GameState* gameState, World* world, Search* baseSearch, LocationList* locations,
                     ItemList* itemPool) {
    RandomizerState* this = (RandomizerState*)gameState;

    Search itemSearch;
    Search_Copy(&itemSearch, baseSearch);
    Search_CollectAll(&itemSearch, itemPool);

    u32 next = 0;

    while (next < itemPool->count && locations->count) {
        Item itemToPlace = itemPool->items[next++];

        LocationList_Shuffle(locations);

        Search_Uncollect(&itemSearch, itemToPlace);
        Search maxSearch;
        Search_Copy(&maxSearch, &itemSearch);
        Search_CollectProgressionLocations(world, &maxSearch);

        u32 spotToFill = UINT32_MAX;

        for (u32 i = 0; i < locations->count; i++) {
            if (Location_CanFill(locations->ids[i], &maxSearch, itemToPlace, true)) {
                spotToFill = i;
                break;
            }
        }

        if (spotToFill == UINT32_MAX) {
#if RANDOMIZER_ERROR_ON_RETRY
            char msg[0x100];
            sprintf(msg, "Game unbeatable: Can't place %s", itemTable[itemToPlace.id].name);
            PRINTF("Randomizer error! %s\n", msg);
            Fault_AddHungupAndCrashImpl(" RANDOMIZER ERROR", msg);
#else
            this->mode = RM_ERROR;
            return;
#endif
        }

        // World_PushItem
        world->placedItems[locations->ids[spotToFill]] = itemToPlace.id;
        LocationList_Erase(locations, spotToFill);
    }

    if (next < itemPool->count) {
#if RANDOMIZER_ERROR_ON_RETRY
        char msg[0x100];
        sprintf(msg, "Number of items not placed: %i", itemPool->count - next);
        PRINTF("Randomizer error! %s\n", msg);
        Fault_AddHungupAndCrashImpl(" RANDOMIZER ERROR", msg);
#else
        this->mode = RM_ERROR;
        return;
#endif
    }
}

void FastFill(World* world, LocationList* locations, ItemList* itemPool) {
    LocationList_Shuffle(locations);

    for (u32 i = 0; i < locations->count && itemPool->count; i++) {
        world->placedItems[locations->ids[i]] = itemPool->items[i].id;
    }
}
