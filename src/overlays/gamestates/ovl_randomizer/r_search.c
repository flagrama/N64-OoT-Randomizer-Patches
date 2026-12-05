#include "r_search.h"

#include "r_containers.h"
#include "r_rules.h"
#include "r_state.h"
#include "r_tables.h"
#include "r_world.h"

#include "item.h"
#include "string.h"
#include "save.h"

void NextSphere(Search* search);
void ExpandRegions(Search* search, LinkAge age);

void Search_Init(Search* search) {
    memset(search, 0, sizeof(Search));

    // Vanilla dungeons should not have doors accessible out of order
    if (!gSaveContext.save.randomizer.shuffleChests) {
        for (ItemID key = ITEM_SMALL_KEY_FOREST_TEMPLE; key <= ITEM_SMALL_KEY_GERUDO_TRAINING_GROUND; key++) {
            search->state.counts[key] = 9;
        }
    }

    for (u32 i = regionFirstExit[ROOT]; i < regionFirstExit[ROOT + 1]; i++) {
        search->childQueue.exits[search->childQueue.count++] = exitsByRegion[i];
        search->adultQueue.exits[search->adultQueue.count++] = exitsByRegion[i];
    }

    BITSET_SET(search->childRegions, ROOT);
    BITSET_SET(search->adultRegions, ROOT);
    NextSphere(search);
}

void Search_Copy(Search* dest, Search const* source) {
    *dest = *source;
    NextSphere(dest);
}

void NextSphere(Search* search) {
    ExpandRegions(search, LINK_AGE_ADULT);
    ExpandRegions(search, LINK_AGE_CHILD);
}

void ExpandRegions(Search* search, LinkAge age) {
    ExitQueue* queue;
    u32* regions;

    if (age == LINK_AGE_ADULT) {
        queue = &search->adultQueue;
        regions = search->adultRegions;
    } else {
        queue = &search->childQueue;
        regions = search->childRegions;
    }

    u8 pending[EXIT_TABLE_COUNT];
    u32 pendingCount = queue->count;

    memcpy(pending, queue->exits, pendingCount);

    // Exits that fail go back in the queue for the next sphere
    queue->count = 0;

    for (u32 i = 0; i < pendingCount; i++) {
        u8 exit = pending[i];
        u8 target = exitTable[exit].connectedRegion;

        if (BITSET_GET(regions, target)) {
            continue;
        }

        if (!Rule_EvalExit(exit, search, age)) {
            queue->exits[queue->count++] = exit;
            continue;
        }

        BITSET_SET(regions, target);
        for (u32 j = regionFirstExit[target]; j < regionFirstExit[target + 1]; j++) {
            pending[pendingCount++] = exitsByRegion[j];
        }
    }
}

void Search_CollectAll(Search* search, ItemList const* itemPool) {
    for (u32 i = 0; i < itemPool->count; i++) {
        State_Collect(&search->state, itemPool->items[i].id);
    }
}

void Search_Collect(Search* search, Item item) {
    State_Collect(&search->state, item.id);
}

void Search_Uncollect(Search* search, Item item) {
    State_Remove(&search->state, item.id);
}

bool Search_CanReach(Search* search, RegionEnum region, LinkAge age) {
    if (age == LINK_AGE_ADULT) {
        return BITSET_GET(search->adultRegions, region);
    }
    if (age == LINK_AGE_CHILD) {
        return BITSET_GET(search->childRegions, region);
    }
    if (age == LINK_AGE_BOTH) {
        return BITSET_GET(search->adultRegions, region) && BITSET_GET(search->childRegions, region);
    }
    return BITSET_GET(search->adultRegions, region) || BITSET_GET(search->childRegions, region);
}

bool Search_LocationAccess(Search* search, u32 location, LinkAge age) {
    RegionEnum region = locationTable[location].regionKey;

    if (age == LINK_AGE_ADULT || age == LINK_AGE_CHILD) {
        return Search_CanReach(search, region, age) && Rule_EvalLocation(location, search, age);
    }
    if (age == LINK_AGE_BOTH) {
        return (Search_CanReach(search, region, age) && Rule_EvalLocation(location, search, LINK_AGE_ADULT)) &&
               (Rule_EvalLocation(location, search, LINK_AGE_CHILD));
    }
    return (Search_CanReach(search, region, LINK_AGE_ADULT) && Rule_EvalLocation(location, search, LINK_AGE_ADULT)) ||
           (Search_CanReach(search, region, LINK_AGE_CHILD) && Rule_EvalLocation(location, search, LINK_AGE_CHILD));
}

void Search_CollectProgressionLocations(World* world, Search* search) {
    bool hadReachableLocations = true;

    while (hadReachableLocations) {
        NextSphere(search);
        hadReachableLocations = false;

        for (u32 i = 0; i < LOCATION_TABLE_COUNT; i++) {
            u32 location = locationsByRegion[i];
            u8 item = world->placedItems[location];

            if (item == ITEM_NONE || itemTable[item].advancement != TRUE ||
                BITSET_GET(search->visitedLocations, location)) {
                continue;
            }

            if (Search_LocationAccess(search, location, LINK_AGE_EITHER)) {
                hadReachableLocations = true;
                BITSET_SET(search->visitedLocations, location);
                State_Collect(&search->state, item);
            }
        }
    }
}
