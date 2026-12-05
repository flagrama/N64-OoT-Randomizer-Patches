#include "randomizer.h"

#include "r_tables.h"

#include "item.h"

LocationTableRow locationTable[] = {
#define DEFINE_LOCATION(name, type, scene, flag, worldMapPoint, area, region, vanillaItem, rule) \
    { region, name, type, scene, flag, vanillaItem },
#include "tables/randomizer/location_table.h"
#undef DEFINE_LOCATION
#define DEFINE_EVENT(region, name, scene, event, rule) { region, name, EVENT_LOCATION, scene, 0, event },
#include "logic/events.h"
#undef DEFINE_EVENT
};

ExitTableRow exitTable[] = {
#define DEFINE_EXIT(from, to, rule) { from, to },
#include "logic/exits.h"
#undef DEFINE_EXIT
};

_Static_assert(EXIT_TABLE_COUNT <= 255, "exit indexes are stored in a u8");
_Static_assert(LOCATION_TABLE_COUNT <= 255, "location indexes are stored in a u8");

u8 exitsByRegion[EXIT_TABLE_COUNT];
u8 regionFirstExit[REGION_MAX + 1];
u8 locationsByRegion[LOCATION_TABLE_COUNT];

void Tables_BuildIndexes(void) {
    u32 exitCount = 0;
    u32 locationCount = 0;

    for (u32 region = 0; region < REGION_MAX; region++) {
        regionFirstExit[region] = exitCount;

        for (u32 exit = 0; exit < EXIT_TABLE_COUNT; exit++) {
            if (exitTable[exit].regionKey == region) {
                exitsByRegion[exitCount++] = exit;
            }
        }

        for (u32 location = 0; location < LOCATION_TABLE_COUNT; location++) {
            if (locationTable[location].regionKey == region) {
                locationsByRegion[locationCount++] = location;
            }
        }
    }

    regionFirstExit[REGION_MAX] = exitCount;
}

ItemTableRow itemTable[] = {
#define DEFINE_ITEM(item, getItem, name, type, advancement, junk) [item] = { getItem, name, type, advancement, junk },
#include "tables/randomizer/item_table.h"
#undef DEFINE_ITEM
#define DEFINE_EVENT(region, name, scene, event, rule) [event] = { GI_NONE, name, EVENT_ITEM, TRUE, false },
#include "logic/events.h"
#undef DEFINE_EVENT
};
