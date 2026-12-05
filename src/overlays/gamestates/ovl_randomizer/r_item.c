#include "r_item.h"

#include "item.h"
#include "libc64/qrand.h"

void ItemList_Push(ItemList* list, ItemID id, SceneID scene) {
    list->items[list->count++] = (Item){ .id = id, .scene = scene };
}

void ItemList_Shuffle(ItemList* list) {
    for (u32 i = 0; i < list->count; i++) {
        u32 pick = i + Rand_Next_Mod(list->count - i);
        Item picked = list->items[pick];

        for (u32 j = pick; j > i; j--) {
            list->items[j] = list->items[j - 1];
        }

        list->items[i] = picked;
    }
}
