#include "vsdk/toolkit/media/music/MidiEventCommand.h"

namespace
{

struct MidiEventCommandFields
{
    MidiEventCommand value;
    int status;
    int numberCount;
};

const MidiEventCommandFields FIELDS[MidiEventCommandUtil::COUNT] = {
    {MidiEventCommand::NOTE_OFF, 0x80, 2},
    {MidiEventCommand::NOTE_ON, 0x90, 2},
    {MidiEventCommand::KEY_PRESSURE, 0xA0, 2},
    {MidiEventCommand::CONTROL_CHANGE, 0xB0, 2},
    {MidiEventCommand::PROGRAM_CHANGE, 0xC0, 1},
    {MidiEventCommand::CHANNEL_PRESSURE, 0xD0, 1},
    {MidiEventCommand::PITCH_BEND, 0xE0, 2},
    {MidiEventCommand::SYSTEM_EXCLUSIVE, 0xF0, 0},
    {MidiEventCommand::SYSTEM_EXCLUSIVE_REST, 0xF7, 0},
    {MidiEventCommand::META, 0xFF, 0},
    {MidiEventCommand::UNKNOWN, 0, 0},
};

constexpr int COMMAND_BITS = 0xF0;

} // namespace

constexpr int MidiEventCommandUtil::COUNT;

int MidiEventCommandUtil::getStatus(MidiEventCommand command)
{
    return FIELDS[static_cast<int>(command)].status;
}

int MidiEventCommandUtil::getNumberCount(MidiEventCommand command)
{
    return FIELDS[static_cast<int>(command)].numberCount;
}

bool MidiEventCommandUtil::isOfChannel(MidiEventCommand command)
{
    return FIELDS[static_cast<int>(command)].numberCount > 0;
}

MidiEventCommand MidiEventCommandUtil::ofStatus(int status)
{
    const int wanted = status < getStatus(MidiEventCommand::SYSTEM_EXCLUSIVE) ? status & COMMAND_BITS : status;
    for (int i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].status == wanted)
        {
            return FIELDS[i].value;
        }
    }
    return MidiEventCommand::UNKNOWN;
}
