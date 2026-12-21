#ifndef __DOOM_MAP_THING_CATEGORY__
#define __DOOM_MAP_THING_CATEGORY__

/**
What a thing of a map of the Doom engine is for the one who looks at the map: where a player starts, where the
teleports take it, a monster, something the player picks up (a weapon, its ammunition, health, armor, a power up or a
key), something that stops the player (an obstacle: a barrel, a lamp, a pillar, a tree), something that only adorns
the map (a decoration: a corpse, a pool of blood, a candle), or a point the game itself uses (the monster spawner of
the last map of DOOM II and its targets)

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomMapThingCategory`.
C++ port note: Java's `name()` is `DoomMapThingCategoryUtil::name`.
*/
enum class DoomMapThingCategory {
    PLAYER_START,
    DEATHMATCH_START,
    TELEPORT_DESTINATION,
    MONSTER,
    WEAPON,
    AMMUNITION,
    HEALTH,
    ARMOR,
    POWER_UP,
    KEY,
    OBSTACLE,
    DECORATION,
    GAME_CONTROL,
    UNKNOWN
};

class DoomMapThingCategoryUtil {
public:
    /** @return the name of the Java enum constant (i.e. "MONSTER") */
    static const char* name(DoomMapThingCategory category)
    {
        switch ( category ) {
          case DoomMapThingCategory::PLAYER_START: return "PLAYER_START";
          case DoomMapThingCategory::DEATHMATCH_START: return "DEATHMATCH_START";
          case DoomMapThingCategory::TELEPORT_DESTINATION: return "TELEPORT_DESTINATION";
          case DoomMapThingCategory::MONSTER: return "MONSTER";
          case DoomMapThingCategory::WEAPON: return "WEAPON";
          case DoomMapThingCategory::AMMUNITION: return "AMMUNITION";
          case DoomMapThingCategory::HEALTH: return "HEALTH";
          case DoomMapThingCategory::ARMOR: return "ARMOR";
          case DoomMapThingCategory::POWER_UP: return "POWER_UP";
          case DoomMapThingCategory::KEY: return "KEY";
          case DoomMapThingCategory::OBSTACLE: return "OBSTACLE";
          case DoomMapThingCategory::DECORATION: return "DECORATION";
          case DoomMapThingCategory::GAME_CONTROL: return "GAME_CONTROL";
          case DoomMapThingCategory::UNKNOWN: default: return "UNKNOWN";
        }
    }

private:
    DoomMapThingCategoryUtil() {}
};

#endif
