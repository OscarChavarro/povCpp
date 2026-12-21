#include "vsdk/toolkit/media/music/MidiEventMetaType.h"

namespace
{

struct MidiEventMetaTypeFields
{
    MidiEventMetaType value;
    int number;
};

const MidiEventMetaTypeFields FIELDS[MidiEventMetaTypeUtil::COUNT] = {
    {MidiEventMetaType::TRACK_NAME, 0x03}, {MidiEventMetaType::END_OF_TRACK, 0x2F}, {MidiEventMetaType::TEMPO, 0x51},
    {MidiEventMetaType::OTHER, -1},        {MidiEventMetaType::NONE, -1},
};

} // namespace

constexpr int MidiEventMetaTypeUtil::COUNT;

int MidiEventMetaTypeUtil::getNumber(MidiEventMetaType type)
{
    return FIELDS[static_cast<int>(type)].number;
}

MidiEventMetaType MidiEventMetaTypeUtil::ofNumber(int number)
{
    for (int i = 0; i < COUNT; i++)
    {
        if (FIELDS[i].number == number)
        {
            return FIELDS[i].value;
        }
    }
    return MidiEventMetaType::OTHER;
}
