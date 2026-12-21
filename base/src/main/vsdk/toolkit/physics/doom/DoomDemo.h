#ifndef __VSDK_DOOM_DEMO__
#define __VSDK_DOOM_DEMO__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/physics/doom/DoomTicCommand.h"

/**
A demo of the Doom engine (the DEMO* lumps, the .lmp files): the version of
the engine that recorded it, the game that it starts (the skill, the episode,
the map and the options), the players in the game, and the commands of each
tic, one for each player in the game in the order of the players.

C++ port of Java's `vsdk.toolkit.physics.doom.DoomDemo`. C++ port note: it
is a value, copied where Java shares the reference.
*/
class DoomDemo
{
  public:
    static constexpr int MAXIMUM_PLAYERS = 4;
    /// The version of the demos recorded before Doom 1.4, which keep neither their version nor the options
    static constexpr int NO_VERSION = -1;
    /// The version of the demos with turns of 16 bits ("Doom 1.91", the -longtics of Chocolate Doom)
    static constexpr int LONG_TICS_VERSION = 111;

  private:
    int version;
    int skill;
    int episode;
    int map;
    int deathmatch;
    bool respawn;
    bool fast;
    bool noMonsters;
    int consolePlayer;
    bool playing[MAXIMUM_PLAYERS];
    java::ArrayList<DoomTicCommand> commands;

  public:
    /**
    The options are 0 when the version is NO_VERSION. inPlaying has
    MAXIMUM_PLAYERS elements; inCommands has the commands of each tic, one
    for each player that plays
    */
    DoomDemo(int inVersion, int inSkill, int inEpisode, int inMap, int inDeathmatch, bool inRespawn, bool inFast,
             bool inNoMonsters, int inConsolePlayer, const bool inPlaying[MAXIMUM_PLAYERS],
             const java::ArrayList<DoomTicCommand> &inCommands);

    int getVersion() const;
    int getSkill() const;
    int getEpisode() const;
    int getMap() const;
    java::String getMapName(bool withEpisodes) const;
    int getDeathmatch() const;
    bool isRespawn() const;
    bool isFast() const;
    bool isNoMonsters() const;
    int getConsolePlayer() const;
    bool isPlaying(int player) const;
    int getPlayerCount() const;
    int getPlayerIndex(int player) const;
    int getTicCount() const;
    const DoomTicCommand &getCommand(int tic, int playerIndex) const;
};

#endif
