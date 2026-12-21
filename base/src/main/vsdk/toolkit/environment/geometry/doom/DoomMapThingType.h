#ifndef __DOOM_MAP_THING_TYPE__
#define __DOOM_MAP_THING_TYPE__

#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"

/**
The types of the things of the maps of DOOM and DOOM II: the number that a record of the THINGS lump gives
(DoomEdNum, the number of the thing in the map editor of id Software) and its category. The numbers are those of the
info table of the Doom engine (`mobjinfo`, the `doomednum` of each `mobjtype_t`), and the starts of the players
(1 to 4) and of the deathmatch (11), which the engine handles by their numbers. Any other number is UNKNOWN: a thing
of another game of the engine (Heretic, Hexen, Strife) or of a modified one.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomMapThingType`.
C++ port note: the Java enum fields `doomEdNum` and `category`, and `of`,
`values` and `name`, are the methods of `DoomMapThingTypeUtil` (the
convention of the C++ port for Java enums, see `ShadingTypeUtil`); the
constants keep the order of the Java ones, so that `values()[i]` is the
constant of ordinal i.
*/
enum class DoomMapThingType {
    // player start
    PLAYER_1_START,
    PLAYER_2_START,
    PLAYER_3_START,
    PLAYER_4_START,

    // deathmatch start
    DEATHMATCH_START,

    // teleport destination
    TELEPORT_DESTINATION,

    // monster
    ZOMBIEMAN,
    SHOTGUN_GUY,
    ARCH_VILE,
    REVENANT,
    MANCUBUS,
    HEAVY_WEAPON_DUDE,
    IMP,
    DEMON,
    SPECTRE,
    CACODEMON,
    BARON_OF_HELL,
    HELL_KNIGHT,
    LOST_SOUL,
    SPIDER_MASTERMIND,
    ARACHNOTRON,
    CYBERDEMON,
    PAIN_ELEMENTAL,
    WOLFENSTEIN_SS,
    COMMANDER_KEEN,
    BOSS_BRAIN,

    // weapon
    SHOTGUN,
    SUPER_SHOTGUN,
    CHAINGUN,
    ROCKET_LAUNCHER,
    PLASMA_GUN,
    CHAINSAW,
    BFG9000,

    // ammunition
    CLIP,
    BOX_OF_BULLETS,
    SHOTGUN_SHELLS,
    BOX_OF_SHELLS,
    ROCKET,
    BOX_OF_ROCKETS,
    ENERGY_CELL,
    ENERGY_CELL_PACK,
    BACKPACK,

    // health
    STIMPACK,
    MEDIKIT,
    HEALTH_BONUS,

    // armor
    GREEN_ARMOR,
    BLUE_ARMOR,
    ARMOR_BONUS,

    // power up
    SOULSPHERE,
    MEGASPHERE,
    INVULNERABILITY,
    BERSERK,
    PARTIAL_INVISIBILITY,
    RADIATION_SUIT,
    COMPUTER_AREA_MAP,
    LIGHT_AMPLIFICATION_VISOR,

    // key
    BLUE_KEYCARD,
    YELLOW_KEYCARD,
    RED_KEYCARD,
    RED_SKULL_KEY,
    YELLOW_SKULL_KEY,
    BLUE_SKULL_KEY,

    // obstacle
    BARREL,
    BURNING_BARREL,
    TALL_TECHNO_FLOOR_LAMP,
    SHORT_TECHNO_FLOOR_LAMP,
    FLOOR_LAMP,
    TALL_GREEN_PILLAR,
    SHORT_GREEN_PILLAR,
    TALL_RED_PILLAR,
    SHORT_RED_PILLAR,
    SHORT_RED_PILLAR_WITH_SKULL,
    SHORT_GREEN_PILLAR_WITH_HEART,
    EVIL_EYE,
    FLOATING_SKULL_ROCK,
    BURNT_TREE,
    TALL_BLUE_FIRESTICK,
    TALL_GREEN_FIRESTICK,
    TALL_RED_FIRESTICK,
    SHORT_BLUE_FIRESTICK,
    SHORT_GREEN_FIRESTICK,
    SHORT_RED_FIRESTICK,
    BROWN_STUMP,
    TALL_TECHNO_COLUMN,
    CANDELABRA,
    LARGE_BROWN_TREE,
    IMPALED_HUMAN,
    TWITCHING_IMPALED_HUMAN,
    SKULL_ON_A_POLE,
    FIVE_SKULLS_SHISH_KEBAB,
    PILE_OF_SKULLS_AND_CANDLES,
    HANGING_VICTIM_TWITCHING,
    HANGING_VICTIM_ARMS_OUT,
    HANGING_VICTIM_ONE_LEGGED,
    HANGING_PAIR_OF_LEGS,
    HANGING_LEG,
    HANGING_VICTIM_GUTS_REMOVED,
    HANGING_VICTIM_GUTS_AND_BRAIN_REMOVED,
    HANGING_TORSO_LOOKING_DOWN,
    HANGING_TORSO_OPEN_SKULL,
    HANGING_TORSO_LOOKING_UP,
    HANGING_TORSO_BRAIN_REMOVED,

    // decoration
    CANDLE,
    PASSABLE_HANGING_VICTIM_ARMS_OUT,
    PASSABLE_HANGING_PAIR_OF_LEGS,
    PASSABLE_HANGING_VICTIM_ONE_LEGGED,
    PASSABLE_HANGING_LEG,
    PASSABLE_HANGING_VICTIM_TWITCHING,
    DEAD_PLAYER,
    DEAD_ZOMBIEMAN,
    DEAD_SHOTGUN_GUY,
    DEAD_IMP,
    DEAD_DEMON,
    DEAD_CACODEMON,
    DEAD_LOST_SOUL,
    BLOODY_MESS,
    BLOODY_MESS_2,
    POOL_OF_BLOOD_AND_FLESH,
    POOL_OF_BLOOD,
    POOL_OF_BLOOD_2,
    POOL_OF_BRAINS,

    // game control
    MONSTER_SPAWNER,
    SPAWN_SPOT,

    UNKNOWN
};

class DoomMapThingTypeUtil {
public:
    /// The number of constants, as the length of Java's `values()`
    static const int COUNT = 124;

    /**
    The number of the type in the THINGS lump, or -1 for UNKNOWN
    */
    static int getDoomEdNum(DoomMapThingType type);

    static DoomMapThingCategory getCategory(DoomMapThingType type);

    /**
    The type of a number of the THINGS lump, or UNKNOWN when no thing of DOOM or DOOM II has it
    */
    static DoomMapThingType of(int doomEdNum);

    /**
    @return the COUNT constants, in the order of Java's `values()`
    */
    static const DoomMapThingType* values();

    /**
    @return the name of the Java enum constant (i.e. "IMP"), as Java's
    `DoomMapThingType.name()`
    */
    static const char* name(DoomMapThingType type);

private:
    DoomMapThingTypeUtil();
};

#endif
