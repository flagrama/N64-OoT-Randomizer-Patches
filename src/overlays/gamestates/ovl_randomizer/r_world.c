#include "r_world.h"

#include "randomizer.h"
#include "r_location.h"
#include "r_tables.h"

#include "item.h"
#include "randomizer_play.h"
#include "save.h"
#include "scene.h"
#include "string.h"

void GenerateItemPool(World* world);

void World_SetDungeonNames(World* world) {
    world->dungeons[SCENE_DEKU_TREE].name = "Deku Tree";
    world->dungeons[SCENE_DODONGOS_CAVERN].name = "Dodongo's Cavern";
    world->dungeons[SCENE_JABU_JABU].name = "Jabu Jabu";
    world->dungeons[SCENE_FOREST_TEMPLE].name = "Forest Temple";
    world->dungeons[SCENE_FIRE_TEMPLE].name = "Fire Temple";
    world->dungeons[SCENE_WATER_TEMPLE].name = "Water Temple";
    world->dungeons[SCENE_SPIRIT_TEMPLE].name = "Spirit Temple";
    world->dungeons[SCENE_SHADOW_TEMPLE].name = "Shadow Temple";
    world->dungeons[SCENE_BOTTOM_OF_THE_WELL].name = "Bottom of the Well";
    world->dungeons[SCENE_ICE_CAVERN].name = "Ice Cavern";
    world->dungeons[SCENE_GANONS_TOWER].name = "Ganon's Castle";
    world->dungeons[SCENE_GERUDO_TRAINING_GROUND].name = "Gerudo Training Ground";
}

World World_BuildWorldGraph() {
    World world = {};

    memset(world.placedItems, ITEM_NONE, sizeof(world.placedItems));
    GenerateItemPool(&world);

    return world;
}

void World_GetUnfilledLocations(World* world, LocationList* list, u32 typeMask) {
    list->count = 0;

    for (u32 i = 0; i < LOCATION_TABLE_COUNT; i++) {
        u32 location = locationsByRegion[i];

        if (world->placedItems[location] == ITEM_NONE && typeMask & (1 << locationTable[location].type)) {
            list->ids[list->count++] = location;
        }
    }
}

void GenerateItemPool(World* world) {
    for (u32 i = 0; i < LOCATION_TABLE_COUNT; i++) {
        u32 index = locationsByRegion[i];
        LocationTableRow location = locationTable[index];
        SceneID dungeon = Randomizer_GetDungeonScene(location.scene);

        TriState shuffleItem;

        if (itemTable[location.vanillaItem].type == EVENT_ITEM || Location_GetMode(index) == LOCATION_SHUFFLE_VANILLA ||
            (location.type == CHEST_LOCATION && !gSaveContext.save.randomizer.shuffleChests) ||
            (location.type == SONG_LOCATION && gSaveContext.save.randomizer.shuffleSongs == SHUFFLE_SONGS_NONE)) {
            /* Always placed items */
            shuffleItem = FALSE;
        } else if (dungeon <= SCENE_GERUDO_TRAINING_GROUND) {
            /* Dungeon Items */
            ItemType dungeonItemType;

            if (location.vanillaItem >= ITEM_DUNGEON_BOSS_KEY_FOREST_TEMPLE &&
                location.vanillaItem <= ITEM_DUNGEON_BOSS_KEY_GANONS_CASTLE) {
                dungeonItemType = BOSS_KEY;
                shuffleItem = NONE;
            } else if (location.vanillaItem >= ITEM_SMALL_KEY_FOREST_TEMPLE &&
                       location.vanillaItem <= ITEM_SMALL_KEY_GERUDO_TRAINING_GROUND) {
                dungeonItemType = SMALL_KEY;
                shuffleItem = NONE;
            } else if (location.vanillaItem == ITEM_DUNGEON_MAP) {
                dungeonItemType = MAP;
                shuffleItem = NONE;
            } else if (location.vanillaItem == ITEM_DUNGEON_COMPASS) {
                dungeonItemType = COMPASS;
                shuffleItem = NONE;
            } else {
                dungeonItemType = ITEM;
                shuffleItem = TRUE;
            }

            switch (dungeonItemType) {
                case BOSS_KEY:
                    world->dungeons[dungeon].bossKey = true;
                    break;
                case MAP:
                    world->dungeons[dungeon].map = true;
                    break;
                case COMPASS:
                    world->dungeons[dungeon].compass = true;
                    break;
                case SMALL_KEY:
                    world->dungeons[dungeon].smallKeys += 1;
                    break;
                default:
            }
        } else {
            /* Rest of the items */
            shuffleItem = TRUE;
        }

        if (shuffleItem == TRUE) {
            ItemList_Push(&world->itemPool, location.vanillaItem, SCENE_ID_MAX);
        } else if (shuffleItem != NONE) {
            world->placedItems[index] = location.vanillaItem;
        }
    }
}

void World_GetRestrictedDungeonItems(World* world, ItemList* list) {
    list->count = 0;

    for (SceneID dungeon = SCENE_DEKU_TREE; dungeon <= SCENE_GERUDO_TRAINING_GROUND; dungeon++) {
        if (world->dungeons[dungeon].bossKey) {
            ItemList_Push(list, ITEM_DUNGEON_BOSS_KEY_DEKU_TREE + dungeon, dungeon);
        }
    }

    for (SceneID dungeon = SCENE_DEKU_TREE; dungeon <= SCENE_GERUDO_TRAINING_GROUND; dungeon++) {
        for (u32 i = 0; i < world->dungeons[dungeon].smallKeys; i++) {
            ItemList_Push(list, ITEM_SMALL_KEY_DEKU_TREE + dungeon, dungeon);
        }
    }

    for (SceneID dungeon = SCENE_DEKU_TREE; dungeon <= SCENE_GERUDO_TRAINING_GROUND; dungeon++) {
        if (world->dungeons[dungeon].map) {
            ItemList_Push(list, ITEM_DUNGEON_MAP, dungeon);
        }
        if (world->dungeons[dungeon].compass) {
            ItemList_Push(list, ITEM_DUNGEON_COMPASS, dungeon);
        }
    }
}
