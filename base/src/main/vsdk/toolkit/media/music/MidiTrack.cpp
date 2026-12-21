#include "vsdk/toolkit/media/music/MidiEventMetaType.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

MidiTrack::MidiTrack() : events()
{
}

void MidiTrack::addEvent(const MidiEvent &event)
{
    events.add(event);
}

int MidiTrack::getEventCount() const
{
    return static_cast<int>(events.size());
}

const MidiEvent &MidiTrack::getEvent(int index) const
{
    return events.get(index);
}

int MidiTrack::getLastTick() const
{
    return events.isEmpty() ? 0 : events.get(static_cast<int>(events.size()) - 1).getTick();
}

java::String MidiTrack::getName() const
{
    for (int i = 0; i < static_cast<int>(events.size()); i++)
    {
        if (events.get(i).getMetaType() == MidiEventMetaType::TRACK_NAME)
        {
            return events.get(i).getText();
        }
    }
    return "";
}
