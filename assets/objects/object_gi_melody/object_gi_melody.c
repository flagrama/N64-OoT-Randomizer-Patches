#include "object_gi_melody.h"
#include "assets/objects/gameplay_keep/gameplay_keep.h"

#include "gfx.h"
#include "sys_matrix.h"

Vtx gGiSongNoteVtx[] = {
#include "assets/objects/object_gi_melody/gGiSongNoteVtx.inc.c"
};

Gfx gGiMinuetColorDL[2] = {
#include "assets/objects/object_gi_melody/gGiMinuetColorDL.inc.c"
};

Gfx gGiBoleroColorDL[2] = {
#include "assets/objects/object_gi_melody/gGiBoleroColorDL.inc.c"
};

Gfx gGiSerenadeColorDL[2] = {
#include "assets/objects/object_gi_melody/gGiSerenadeColorDL.inc.c"
};

Gfx gGiRequiemColorDL[2] = {
#include "assets/objects/object_gi_melody/gGiRequiemColorDL.inc.c"
};

Gfx gGiNocturneColorDL[2] = {
#include "assets/objects/object_gi_melody/gGiNocturneColorDL.inc.c"
};

Gfx gGiPreludeColorDL[2] = {
#include "assets/objects/object_gi_melody/gGiPreludeColorDL.inc.c"
};

Gfx gGiSongNoteDL[72] = {
#include "assets/objects/object_gi_melody/gGiSongNoteDL.inc.c"
};

Gfx gGiNormalSongColorDL[2] = {
    gsDPSetEnvColor(200, 200, 200, 255),
    gsSPEndDisplayList(),
};
