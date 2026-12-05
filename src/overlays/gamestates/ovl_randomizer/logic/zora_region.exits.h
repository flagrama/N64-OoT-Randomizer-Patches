/**
 * Randomizer exit logic: zora region
 *
 * DEFINE_EXIT should be used for every connection between two regions
 *    - Argument 1: Region the exit leaves from (RegionEnum)
 *    - Argument 2: Region the exit leads to (RegionEnum)
 *    - Argument 3: Rule that must hold to use the exit, written as a C expression of the rule macros
 */
DEFINE_EXIT(ZORA_RIVER_FRONT, ZORA_RIVER,
    IS_ADULT || HAS(ITEM_BOMB_BAG_20))
DEFINE_EXIT(ZORA_RIVER, ZORAS_DOMAIN,
    CAN_PLAY(ITEM_SONG_LULLABY))
DEFINE_EXIT(ZORA_RIVER, ZORA_RIVER_FRONT,
    true)
DEFINE_EXIT(ZORA_RIVER, LOST_WOODS,
    true)
DEFINE_EXIT(ZORAS_DOMAIN, ZORA_RIVER,
    true)
DEFINE_EXIT(ZORAS_DOMAIN, ZORAS_FOUNTAIN,       // Child Link able to move King Zora for Adult Link
    CAN_REACH(ZORAS_DOMAIN, LINK_AGE_CHILD))
DEFINE_EXIT(ZORAS_DOMAIN, LAKE_HYLIA,
    IS_CHILD)
DEFINE_EXIT(ZORAS_FOUNTAIN, ZORAS_DOMAIN,
    true)
DEFINE_EXIT(ZORAS_FOUNTAIN, JABU_JABUS_BELLY_LOBBY,
    IS_CHILD)
DEFINE_EXIT(ZORAS_FOUNTAIN, ICE_CAVERN_LOBBY,
    IS_ADULT)
