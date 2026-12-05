#pragma once
#include "r_search.h"

#include "save.h"
#include "ultra64.h"

bool Rule_EvalExit(u32 exitIndex, Search* search, LinkAge age);
bool Rule_EvalLocation(u32 locationIndex, Search* search, LinkAge age);
