#ifndef R_ITEM_H
#define R_ITEM_H 1

#include "randomizer_play.h"

#include "item.h"
#include "scene.h"
#include "ultra64.h"

typedef struct Item Item;
struct Item {
    u8 id;
    u8 scene;
};

typedef struct ItemList {
    u32 count;
    Item items[LOCATION_MAX];
} ItemList;

void ItemList_Push(ItemList* list, ItemID id, SceneID scene);
void ItemList_Shuffle(ItemList* list);

#endif
