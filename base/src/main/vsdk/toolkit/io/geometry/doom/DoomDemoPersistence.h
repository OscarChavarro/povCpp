#ifndef __VSDK_DOOM_DEMO_PERSISTENCE__
#define __VSDK_DOOM_DEMO_PERSISTENCE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/physics/doom/DoomDemo.h"

class PersistenceElement;

/**
Reads the demos of the Doom engine (the DEMO* lumps, the .lmp files), as
G_DoPlayDemo and G_ReadDemoTiccmd read them. From Doom 1.4 the header has the
version, the skill, the episode, the map, deathmatch, respawn, fast, no
monsters, the player of the view and whether each of the 4 players plays;
before it, only the skill, the episode, the map and the players. Then each
tic has a command for each player that plays: the move forward and sideways
(signed bytes), the turn (the high byte of 16 bits, or the 16 bits with
DoomDemo::LONG_TICS_VERSION) and the buttons, until the byte END_MARKER.

As the reader reads each byte once, the number of commands follows from the
length of the lump, which in a demo of the engine ends with the END_MARKER: a
command that starts with the END_MARKER ends the demo there. What is out of
the reach of this reader is skipped: the bytes after the END_MARKER, and
every byte after the version of a demo of another engine.

C++ port of Java's `vsdk.toolkit.io.geometry.doom.DoomDemoPersistence`.
C++ port note: the reads of the element give a status, which the private
read helpers turn into the java::IOException that Java throws.
*/
class DoomDemoPersistence
{
  public:
    static constexpr int END_MARKER = 0x80;
    /// The first byte of the demos before Doom 1.4 is the skill, from 0 to this one
    static constexpr int LAST_OLD_SKILL = 4;
    /// The version of Doom 1.4, the first one that the demos keep
    static constexpr int FIRST_VERSION = 104;
    /// The bytes of the header before the players, from Doom 1.4 and before it
    static constexpr int HEADER_SIZE = 9;
    static constexpr int OLD_HEADER_SIZE = 3;

  private:
    static constexpr const char *DEMO_TYPE = "vsdk.toolkit.physics.doom.DoomDemo";
    static constexpr const char *PLAYERS_TYPE = "boolean[]";
    static constexpr const char *COMMANDS_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand[]";
    static constexpr const char *COMMAND_TYPE = "vsdk.toolkit.physics.doom.DoomTicCommand";

    DoomDemoPersistence();

  public:
    /**
    The demo of the next length bytes, owned by the caller, or nullptr when
    its version is not one of the Doom engine (from FIRST_VERSION to
    DoomDemo::LONG_TICS_VERSION, or a demo before Doom 1.4). Throws
    java::IOException when the lump can not be read, nobody plays or it does
    not end with the END_MARKER.
    */
    static DoomDemo *importDemo(PersistenceElement &in, int length);

  private:
    static DoomDemo *importFields(PersistenceElement &in, int length);
    static void importPlayers(PersistenceElement &in, bool playing[DoomDemo::MAXIMUM_PLAYERS]);
    static int countOf(const bool playing[DoomDemo::MAXIMUM_PLAYERS]);
    static int commandSize(bool longTics);
    static int ticsOf(int remaining, int players, bool longTics);
    static bool endedAtTheMarker(int remaining, int commandCount, int players, bool longTics);
    static void skipTheRest(PersistenceElement &in, int count);
    static void checkEndMarker(int endMarker);
    static int restAfterTheEnd(int remaining, int commandCount, bool longTics);
    static java::ArrayList<DoomTicCommand> importCommands(PersistenceElement &in, int remaining, int players,
                                                          bool longTics);
    static int readInt8(PersistenceElement &in);
    static int readUInt8(PersistenceElement &in);
    static int readInt16LE(PersistenceElement &in);
    static void skip(PersistenceElement &in, int count);
};

#endif
