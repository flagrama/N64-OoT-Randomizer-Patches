#include "r_thread.h"

#include "randomizer.h"
#include "r_fill.h"
#include "r_search.h"
#include "r_tables.h"
#include "r_world.h"

#include "ultra64.h"
#include "fault.h"
#include "game.h"
#include "item.h"
#include "printf.h"
#include "randomizer_play.h"
#include "randomizer_state.h"
#include "save.h"
#include "terminal.h"
#include "libc64/qrand.h"

void PlaceItems(GameState* gameState, World* world) {
    RandomizerState* this = (RandomizerState*)gameState;

    DistributeItemsRestrictive(&this->state, world);
}

void Randomizer_Generate(GameState* gameState) {
    RandomizerState* this = (RandomizerState*)gameState;

    this->mode = RM_RUNNING;

    World world = World_BuildWorldGraph();
    World_SetDungeonNames(&world);

    PlaceItems(&this->state, &world);

    /* A fresh search over the finished world must reach the Triforce */
    Search search;
    Search_Init(&search);
    Search_CollectProgressionLocations(&world, &search);

    if (search.state.counts[EVENT_TRIFORCE] == 0) {
#if RANDOMIZER_ERROR_ON_RETRY
        Fault_AddHungupAndCrashImpl(" RANDOMIZER ERROR", "Filled world is not beatable");
#else
        this->mode = RM_ERROR;
#endif
    }

    if (this->mode == RM_ERROR) {
        return;
    }

    u32 placementHash = 2166136261u;

    for (u32 i = 0; i < LOCATION_TABLE_COUNT; i++) {
        u32 location = locationsByRegion[i];
        u8 item = world.placedItems[location];

        if (item == ITEM_NONE) {
            continue;
        }

        if (location < LOCATION_MAX) {
            // Actually "place" the items
            gSaveContext.save.randomizer.locationItems[location] = itemTable[item].id;
        }

        placementHash = (placementHash ^ item) * 16777619u;
    }

    PRINTF("Seed %u placement hash %08x\n", gSaveContext.save.randomizer.seed, placementHash);

    gSaveContext.save.randomizer.generated = true;
}

void Randomizer_ThreadEntry(void* arg) {
    RandomizerState* randomizer = arg;

    PRINTF(VT_CLS);

    Rand_Seed(gSaveContext.save.randomizer.seed);
    Tables_BuildIndexes();

    unsigned retries = 0;
    while (retries++ < 10) {
        OSTime start = osGetTime();
        Randomizer_Generate(&randomizer->state);
        OSTime final = osGetTime() - start;
        OSTime finalSec = OS_CYCLES_TO_USEC(final) / 1000000;
        OSTime finalMsecPart = (OS_CYCLES_TO_USEC(final) / 1000) - (finalSec) * 1000;
        if (randomizer->mode == RM_ERROR) {
            PRINTF(VT_COL(YELLOW, WHITE) "Generation failed in %llu.%llumsec" VT_RST "\n", finalSec, finalMsecPart);
            PRINTF("Retrying...\n");
        } else {
            PRINTF(VT_COL(GREEN, WHITE) "Generated in %llu.%llumsec" VT_RST "\n", finalSec, finalMsecPart);
            break;
        }
    }

    if (randomizer->mode == RM_ERROR) {
        randomizer->mode = RM_FINISHED_ERROR;
    } else {
        randomizer->mode = RM_FINISHING;
    }
}
