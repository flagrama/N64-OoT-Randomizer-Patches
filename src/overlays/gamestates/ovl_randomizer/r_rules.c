#include "r_rules.h"

#include "randomizer.h"

#include "item.h"

#define CAN_REACH(region, asAge) Search_CanReach(search, (region), (asAge))

static bool has(Search* search, ItemID item, u8 count) {
    if (item == ITEM_HOOKSHOT) {
        return search->state.counts[ITEM_HOOKSHOT] + search->state.counts[ITEM_LONGSHOT] >= count;
    }

    return search->state.counts[item] >= count;
}

#define HAS(item) has(search, (item), 1)
#define HAS_COUNT(item, count) has(search, (item), (count))

static bool hasProjectile(Search* search, LinkAge forAge) {
    bool child = HAS(ITEM_SLINGSHOT) || HAS(ITEM_BOOMERANG);
    bool adult = HAS(ITEM_BOW) || HAS(ITEM_HOOKSHOT);

    return HAS(ITEM_BOMB_BAG_20) || (forAge == LINK_AGE_CHILD && child) || (forAge == LINK_AGE_ADULT && adult) ||
           (forAge == LINK_AGE_BOTH && child && adult) || (forAge == LINK_AGE_EITHER && (child || adult));
}

#define HAS_PROJECTILE(forAge) hasProjectile(search, (forAge))

static bool hasAllStones(Search* search) {
    return HAS(EVENT_DEFEAT_GOHMA) && HAS(EVENT_DEFEAT_KING_DODONGO) && HAS(EVENT_DEFEAT_BARINADE);
}

#define HAS_ALL_STONES hasAllStones(search)

static bool canLeaveForestNormally(Search* search) {
    return HAS(EVENT_DEFEAT_GOHMA);
}

#define CAN_LEAVE_FOREST_NORMALLY canLeaveForestNormally(search)

static bool canTimeTravel(Search* search) {
    return CAN_LEAVE_FOREST_NORMALLY && has(search, ITEM_SONG_TIME, 1);
}

static bool isAdult(Search* search, LinkAge age) {
    return age == LINK_AGE_ADULT && canTimeTravel(search);
}

#define IS_ADULT isAdult(search, age)
#define IS_CHILD (age == LINK_AGE_CHILD)

static bool isAdultItem(ItemID item) {
    return (item == ITEM_BOW || item == ITEM_HAMMER || item == ITEM_BOOTS_IRON || item == ITEM_HOOKSHOT ||
            item == ITEM_LONGSHOT || item == ITEM_SHIELD_MIRROR || item == ITEM_BOOTS_HOVER);
}

static bool canPlay(Search* search, ItemID song) {
    return CAN_LEAVE_FOREST_NORMALLY && HAS(song);
}

#define CAN_PLAY(song) canPlay(search, (song))

static bool hasMagic(Search* search) {
    return CAN_PLAY(ITEM_SONG_LULLABY) &&
           ((HAS(ITEM_BOMB_BAG_20) && CAN_REACH(DEATH_MOUNTAIN_CRATER_UPPER, LINK_AGE_EITHER)) ||
            (HAS(ITEM_HAMMER) && CAN_REACH(DEATH_MOUNTAIN_CRATER_UPPER, LINK_AGE_ADULT)));
}

static bool hasStrength(Search* search, LinkAge age, ItemID upgrade) {
    bool gold = HAS(ITEM_STRENGTH_GOLD_GAUNTLETS);
    bool silver = gold || HAS(ITEM_STRENGTH_SILVER_GAUNTLETS);

    if (upgrade == ITEM_STRENGTH_GOLD_GAUNTLETS) {
        return age == LINK_AGE_ADULT && gold;
    }

    if (upgrade == ITEM_STRENGTH_SILVER_GAUNTLETS) {
        return age == LINK_AGE_ADULT && silver;
    }

    return silver || (CAN_REACH(GORON_CITY_DARUNIAS_CHAMBER, LINK_AGE_CHILD) && CAN_PLAY(ITEM_SONG_SARIA));
}

#define HAS_STRENGTH(upgrade) hasStrength(search, age, (upgrade))

// Either the child's diving game or the adult's fishing prize, whichever is won first
static bool hasScale(Search* search) {
    return CAN_REACH(ZORAS_DOMAIN, LINK_AGE_CHILD) ||
           (CAN_REACH(LAKE_HYLIA, LINK_AGE_ADULT) && (HAS(ITEM_HOOKSHOT) || HAS(EVENT_DEFEAT_MORPHA)));
}

#define HAS_SCALE hasScale(search)

static bool canUse(Search* search, LinkAge age, ItemID item) {
    if (isAdultItem(item)) {
        return age == LINK_AGE_ADULT && HAS(item);
    }

    if (item == ITEM_LENS_OF_TRUTH) {
        return hasMagic(search) && HAS(item);
    }

    if (item == ITEM_TUNIC_GORON) {
        return age == LINK_AGE_ADULT && CAN_REACH(GORON_CITY, LINK_AGE_ADULT) &&
               (HAS(ITEM_BOMB_BAG_20) || HAS(ITEM_BOW) || HAS_STRENGTH(ITEM_STRENGTH_GORONS_BRACELET));
    }

    if (item == ITEM_TUNIC_ZORA) {
        return age == LINK_AGE_ADULT && CAN_REACH(ICE_CAVERN_LOBBY, LINK_AGE_ADULT);
    }

    if (item == ITEM_ARROW_FIRE) {
        return age == LINK_AGE_ADULT && HAS(ITEM_BOW) && hasMagic(search) && CAN_REACH(LAKE_HYLIA, LINK_AGE_ADULT) &&
               (HAS(EVENT_DEFEAT_MORPHA) || HAS(ITEM_LONGSHOT));
    }

    if (item == ITEM_ARROW_LIGHT) {
        return age == LINK_AGE_ADULT && HAS(ITEM_BOW) && hasMagic(search) && HAS(EVENT_DEFEAT_BONGO_BONGO) &&
               HAS(EVENT_DEFEAT_TWINROVA);
    }

    if (item == ITEM_DINS_FIRE) {
        return hasMagic(search) && HAS(ITEM_BOMB_BAG_20) && CAN_PLAY(ITEM_SONG_LULLABY) &&
               CAN_REACH(HYRULE_CASTLE_GROUNDS, LINK_AGE_CHILD);
    }

    return age == LINK_AGE_CHILD && has(search, item, 1);
}

#define CAN_USE(item) canUse(search, age, (item))
#define HAS_FIRE_SOURCE (CAN_USE(ITEM_DINS_FIRE) || CAN_USE(ITEM_ARROW_FIRE))
#define HAS_BOMBCHUS (HAS(EVENT_DEFEAT_KING_DODONGO) && HAS(ITEM_BOMB_BAG_20))
#define CAN_TIME_TRAVEL canTimeTravel(search)
#define CAN_BLAST_OR_SMASH (HAS(ITEM_BOMB_BAG_20) || CAN_USE(ITEM_HAMMER))
#define CAN_MAKE_RAINBOW_BRIDGE \
    (CAN_REACH(SHADOW_TEMPLE_BOSS, LINK_AGE_ADULT) && CAN_REACH(SPIRIT_TEMPLE_BOSS, LINK_AGE_ADULT))

enum {
    EXIT_RULE_BASE = __COUNTER__ + 1
};

bool Rule_EvalExit(u32 exitIndex, Search* search, LinkAge age) {
    switch (exitIndex) {
#define DEFINE_EXIT(from, to, rule)    \
    case __COUNTER__ - EXIT_RULE_BASE: \
        return (rule);
#include "logic/exits.h"
#undef DEFINE_EXIT
    }

    return false;
}

enum {
    LOCATION_RULE_BASE = __COUNTER__ + 1
};

bool Rule_EvalLocation(u32 locationIndex, Search* search, LinkAge age) {
    switch (locationIndex) {
#define DEFINE_LOCATION(name, type, scene, flag, worldMapPoint, area, region, vanillaItem, rule) \
    case __COUNTER__ - LOCATION_RULE_BASE:                                                       \
        return (rule);
#include "tables/randomizer/location_table.h"
#undef DEFINE_LOCATION
#define DEFINE_EVENT(region, name, scene, event, rule) \
    case __COUNTER__ - LOCATION_RULE_BASE:             \
        return (rule);
#include "logic/events.h"
#undef DEFINE_EVENT
    }

    return false;
}
