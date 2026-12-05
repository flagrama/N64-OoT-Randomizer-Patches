#ifndef RANDOMIZER_PLAY_H
#define RANDOMIZER_PLAY_H 1

#include "item.h"
#include "scene.h"
#include "ultra64.h"

enum {
    LOCATION_MAX = 0
#define DEFINE_LOCATION(name, type, scene, flag, worldMapPoint, area, ...) + 1
#include "tables/randomizer/location_table.h"
#undef DEFINE_LOCATION
};

typedef enum {
    CHEST_LOCATION,
    EVENT_LOCATION,
    SONG_LOCATION,
} LocationType;

typedef enum LocationShuffleMode {
    LOCATION_SHUFFLE_ANY,
    LOCATION_SHUFFLE_NO_PROGRESSION,
    LOCATION_SHUFFLE_VANILLA,
    LOCATION_SHUFFLE_MODE_MAX
} LocationShuffleMode;

typedef enum ShuffleSongs {
    SHUFFLE_SONGS_NONE,
    SHUFFLE_SONGS_SONGS,
    SHUFFLE_SONGS_ANYWHERE,
} ShuffleSongs;

#define LOCATION_MODE_SHIFT(id) (((id) & 3) * 2)
#define LOCATION_GET_MODE(id) ((gSaveContext.save.randomizer.locationModes[(id) >> 2] >> LOCATION_MODE_SHIFT(id)) & 3)
#define LOCATION_SET_MODE(id, mode) (gSaveContext.save.randomizer.locationModes[(id) >> 2] = (gSaveContext.save.randomizer.locationModes[(id) >> 2] & ~(3 << LOCATION_MODE_SHIFT(id))) | ((mode) << LOCATION_MODE_SHIFT(id)))

struct PlayState;

GetItemID Randomizer_GetLocationItem(LocationType type, SceneID scene, u8 flag);
SceneID Randomizer_GetDungeonScene(SceneID scene);
GetItemID Randomizer_GetScaleItem(GetItemID vanillaItem);

bool Randomizer_SongLocationHasSong(u8 songLocation);
bool Randomizer_IsSongLocationCollected(u8 songLocation);
void Randomizer_GiveSongLocation(struct PlayState* play, u8 songLocation);
GetItemID Randomizer_PeekDeferredItem(void);
bool Randomizer_DeferredItemBlocksPause(void);
void Randomizer_PopDeferredItem(void);
u16 Randomizer_RemapSongAction(u16 ocarinaAction, u8* songLocation);
u8 Randomizer_GetCsOriginalSongLocation(bool isOcarinaAction, u16 textId);
u16 Randomizer_RemapLearnedTextId(const u16 textId);

s16 Randomizer_MoveListCursor(s16* wrapTimer, s16 index, s16 last, s16 stepStickY, s8 heldStickY);

#endif
