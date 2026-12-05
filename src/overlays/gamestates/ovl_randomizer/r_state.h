#ifndef R_STATE_H
#define R_STATE_H 1
#include "item.h"
#include "ultra64.h"

typedef struct State State;
struct State {
    u8 counts[ITEM_NONE];
};

void State_Collect(State* state, ItemID item);
void State_Remove(State* state, ItemID item);

#endif
