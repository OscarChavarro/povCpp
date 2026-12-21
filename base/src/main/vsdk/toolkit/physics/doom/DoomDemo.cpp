#include "vsdk/toolkit/physics/doom/DoomDemo.h"

constexpr int DoomDemo::MAXIMUM_PLAYERS;
constexpr int DoomDemo::NO_VERSION;
constexpr int DoomDemo::LONG_TICS_VERSION;

DoomDemo::DoomDemo(int inVersion, int inSkill, int inEpisode, int inMap, int inDeathmatch, bool inRespawn,
                   bool inFast, bool inNoMonsters, int inConsolePlayer, const bool inPlaying[MAXIMUM_PLAYERS],
                   const java::ArrayList<DoomTicCommand> &inCommands)
    : version(inVersion), skill(inSkill), episode(inEpisode), map(inMap), deathmatch(inDeathmatch),
      respawn(inRespawn), fast(inFast), noMonsters(inNoMonsters), consolePlayer(inConsolePlayer), playing(),
      commands(inCommands)
{
    for (int i = 0; i < MAXIMUM_PLAYERS; i++)
    {
        playing[i] = inPlaying[i];
    }
}

/**
The version that recorded the demo: 109 for Doom 1.9, LONG_TICS_VERSION
or NO_VERSION
*/
int DoomDemo::getVersion() const
{
    return version;
}

/**
From 0 (I'm too young to die) to 4 (Nightmare!)
*/
int DoomDemo::getSkill() const
{
    return skill;
}

/**
The episode, from 1, or 1 in Doom II
*/
int DoomDemo::getEpisode() const
{
    return episode;
}

int DoomDemo::getMap() const
{
    return map;
}

/**
The name of the map of the demo: ExMy in the games of episodes (Doom,
The Ultimate Doom), MAPxx in the others (Doom II, Final Doom)
*/
java::String DoomDemo::getMapName(bool withEpisodes) const
{
    if (withEpisodes)
    {
        return java::String("E") + java::String::valueOf(static_cast<long>(episode)) + "M" +
               java::String::valueOf(static_cast<long>(map));
    }
    // Java's String.format("MAP%02d", map)
    return java::String(map >= 0 && map < 10 ? "MAP0" : "MAP") + java::String::valueOf(static_cast<long>(map));
}

/**
0 for a cooperative game, 1 for deathmatch, 2 for altdeath
*/
int DoomDemo::getDeathmatch() const
{
    return deathmatch;
}

bool DoomDemo::isRespawn() const
{
    return respawn;
}

bool DoomDemo::isFast() const
{
    return fast;
}

bool DoomDemo::isNoMonsters() const
{
    return noMonsters;
}

/**
The player whose view the demo shows
*/
int DoomDemo::getConsolePlayer() const
{
    return consolePlayer;
}

bool DoomDemo::isPlaying(int player) const
{
    return playing[player];
}

int DoomDemo::getPlayerCount() const
{
    int count = 0;
    for (int i = 0; i < MAXIMUM_PLAYERS; i++)
    {
        count += playing[i] ? 1 : 0;
    }
    return count;
}

/**
The position of a player among the ones that play, the index of its
commands in a tic (0 for a player that does not play)
*/
int DoomDemo::getPlayerIndex(int player) const
{
    int index = 0;
    for (int i = 0; i < player; i++)
    {
        index += playing[i] ? 1 : 0;
    }
    return playing[player] ? index : 0;
}

int DoomDemo::getTicCount() const
{
    return static_cast<int>(commands.size()) / getPlayerCount();
}

/**
The command of a tic for the player number playerIndex among the ones
that play (getPlayerIndex)
*/
const DoomTicCommand &DoomDemo::getCommand(int tic, int playerIndex) const
{
    return commands.get(tic * getPlayerCount() + playerIndex);
}
