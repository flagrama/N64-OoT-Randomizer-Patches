#include "r_state.h"

void State_Collect(State* state, ItemID item) {
    state->counts[item] += 1;
}

void State_Remove(State* state, ItemID item) {
    if (state->counts[item] > 0) {
        state->counts[item] -= 1;
    }
}
