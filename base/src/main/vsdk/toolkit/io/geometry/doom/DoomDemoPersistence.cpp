#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomDemoPersistence.h"

constexpr int DoomDemoPersistence::END_MARKER;
constexpr int DoomDemoPersistence::LAST_OLD_SKILL;
constexpr int DoomDemoPersistence::FIRST_VERSION;
constexpr int DoomDemoPersistence::HEADER_SIZE;
constexpr int DoomDemoPersistence::OLD_HEADER_SIZE;
constexpr const char *DoomDemoPersistence::DEMO_TYPE;
constexpr const char *DoomDemoPersistence::PLAYERS_TYPE;
constexpr const char *DoomDemoPersistence::COMMANDS_TYPE;
constexpr const char *DoomDemoPersistence::COMMAND_TYPE;

DoomDemo *DoomDemoPersistence::importDemo(PersistenceElement &in, int length)
{
    if (length < 1)
    {
        throw java::IOException("DoomDemoPersistence: the lump is empty");
    }
    PersistenceLabel *label = in.startLabel(DEMO_TYPE, "demo");
    DoomDemo *demo = nullptr;
    try
    {
        demo = importFields(in, length);
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
    return demo;
}

DoomDemo *DoomDemoPersistence::importFields(PersistenceElement &in, int length)
{
    // Before Doom 1.4 the first byte is the skill, and the demo keeps neither its version nor the options
    const int version = readUInt8(in);
    if (version <= LAST_OLD_SKILL)
    {
        const int episode = readUInt8(in);
        const int map = readUInt8(in);
        bool playing[DoomDemo::MAXIMUM_PLAYERS];
        importPlayers(in, playing);
        const int remaining = length - OLD_HEADER_SIZE - DoomDemo::MAXIMUM_PLAYERS;
        const java::ArrayList<DoomTicCommand> commands = importCommands(in, remaining, countOf(playing), false);
        if (!endedAtTheMarker(remaining, static_cast<int>(commands.size()), countOf(playing), false))
        {
            const int endMarker = readUInt8(in);
            checkEndMarker(endMarker);
        }
        skipTheRest(in, restAfterTheEnd(remaining, static_cast<int>(commands.size()), false));
        return new DoomDemo(DoomDemo::NO_VERSION, version, episode, map, 0, false, false, false, 0, playing,
                            commands);
    }
    if (version < FIRST_VERSION || version > DoomDemo::LONG_TICS_VERSION)
    {
        // A demo of another engine (Heretic, Hexen, Boom, ...)
        skip(in, length - 1);
        return nullptr;
    }
    const int skill = readUInt8(in);
    const int episode = readUInt8(in);
    const int map = readUInt8(in);
    const int deathmatch = readUInt8(in);
    const int respawn = readUInt8(in);
    const int fast = readUInt8(in);
    const int noMonsters = readUInt8(in);
    const int consolePlayer = readUInt8(in);
    bool playing[DoomDemo::MAXIMUM_PLAYERS];
    importPlayers(in, playing);
    const bool longTics = version == DoomDemo::LONG_TICS_VERSION;
    const int remaining = length - HEADER_SIZE - DoomDemo::MAXIMUM_PLAYERS;
    const java::ArrayList<DoomTicCommand> commands = importCommands(in, remaining, countOf(playing), longTics);
    if (!endedAtTheMarker(remaining, static_cast<int>(commands.size()), countOf(playing), longTics))
    {
        const int endMarker = readUInt8(in);
        checkEndMarker(endMarker);
    }
    skipTheRest(in, restAfterTheEnd(remaining, static_cast<int>(commands.size()), longTics));
    return new DoomDemo(version, skill, episode, map, deathmatch, respawn != 0, fast != 0, noMonsters != 0,
                        consolePlayer, playing, commands);
}

void DoomDemoPersistence::importPlayers(PersistenceElement &in, bool playing[DoomDemo::MAXIMUM_PLAYERS])
{
    PersistenceLabel *label = in.startLabel(PLAYERS_TYPE, "playersInGame");
    try
    {
        for (int i = 0; i < DoomDemo::MAXIMUM_PLAYERS; i++)
        {
            const int inGame = readUInt8(in);
            playing[i] = inGame != 0;
        }
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
    if (countOf(playing) == 0)
    {
        throw java::IOException("DoomDemoPersistence: nobody plays");
    }
}

int DoomDemoPersistence::countOf(const bool playing[DoomDemo::MAXIMUM_PLAYERS])
{
    int count = 0;
    for (int i = 0; i < DoomDemo::MAXIMUM_PLAYERS; i++)
    {
        count += playing[i] ? 1 : 0;
    }
    return count;
}

int DoomDemoPersistence::commandSize(bool longTics)
{
    return longTics ? 5 : 4;
}

/**
The tics that fit in the remaining bytes before the END_MARKER
*/
int DoomDemoPersistence::ticsOf(int remaining, int players, bool longTics)
{
    return java::Math::max(0, (remaining - 1) / (commandSize(longTics) * players));
}

/**
Whether the commands read ended at a command that starts with the
END_MARKER; else the END_MARKER follows them. Throws java::IOException when
there is no room for it
*/
bool DoomDemoPersistence::endedAtTheMarker(int remaining, int commandCount, int players, bool longTics)
{
    if (commandCount < ticsOf(remaining, players, longTics) * players)
    {
        return true;
    }
    if (commandCount * commandSize(longTics) >= remaining)
    {
        throw java::IOException("DoomDemoPersistence: the lump ends before the end marker");
    }
    return false;
}

void DoomDemoPersistence::skipTheRest(PersistenceElement &in, int count)
{
    if (count > 0)
    {
        skip(in, count);
    }
}

void DoomDemoPersistence::checkEndMarker(int endMarker)
{
    if (endMarker != END_MARKER)
    {
        throw java::IOException("DoomDemoPersistence: no end marker after the commands");
    }
}

/**
The bytes after the END_MARKER
*/
int DoomDemoPersistence::restAfterTheEnd(int remaining, int commandCount, bool longTics)
{
    return java::Math::max(0, remaining - commandCount * commandSize(longTics) - 1);
}

/**
The commands of the remaining bytes, up to a command that starts with the
END_MARKER
*/
java::ArrayList<DoomTicCommand> DoomDemoPersistence::importCommands(PersistenceElement &in, int remaining,
                                                                    int players, bool longTics)
{
    const int tics = ticsOf(remaining, players, longTics);
    java::ArrayList<DoomTicCommand> commands;
    bool ended = false;
    PersistenceLabel *label = in.startLabel(COMMANDS_TYPE, "commands");
    try
    {
        for (int i = 0; i < tics * players && !ended; i++)
        {
            PersistenceLabel *commandLabel = in.startLabel(COMMAND_TYPE, "command");
            try
            {
                const int forwardMove = readInt8(in);
                ended = (forwardMove & 0xFF) == END_MARKER;
                if (!ended)
                {
                    const int sideMove = readInt8(in);
                    const int angleTurn = longTics ? readInt16LE(in) : static_cast<short>(readUInt8(in) << 8);
                    const int buttons = readUInt8(in);
                    commands.add(DoomTicCommand(forwardMove, sideMove, angleTurn, buttons));
                }
            }
            catch (...)
            {
                in.endLabel(commandLabel);
                throw;
            }
            in.endLabel(commandLabel);
        }
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
    if (commands.size() % players != 0)
    {
        throw java::IOException("DoomDemoPersistence: the last tic has not the commands of every player");
    }
    return commands;
}

int DoomDemoPersistence::readInt8(PersistenceElement &in)
{
    int value = 0;
    if (in.readInt8(&value) != PERSISTENCE_OK)
    {
        throw java::IOException("DoomDemoPersistence: can not read the lump");
    }
    return value;
}

int DoomDemoPersistence::readUInt8(PersistenceElement &in)
{
    int value = 0;
    if (in.readUInt8(&value) != PERSISTENCE_OK)
    {
        throw java::IOException("DoomDemoPersistence: can not read the lump");
    }
    return value;
}

int DoomDemoPersistence::readInt16LE(PersistenceElement &in)
{
    int value = 0;
    if (in.readInt16LE(&value) != PERSISTENCE_OK)
    {
        throw java::IOException("DoomDemoPersistence: can not read the lump");
    }
    return value;
}

void DoomDemoPersistence::skip(PersistenceElement &in, int count)
{
    if (in.skip(count) != PERSISTENCE_OK)
    {
        throw java::IOException("DoomDemoPersistence: can not skip the rest of the lump");
    }
}
