#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiTempoMap.h"

MidiEvent::MidiEvent() : tick(0), command(MidiEventCommand::UNKNOWN), channel(-1), metaNumber(-1), data()
{
}

MidiEvent::MidiEvent(int inTick, MidiEventCommand inCommand, int inChannel, int inMetaNumber,
                     const java::ArrayList<int> &inData)
    : tick(inTick), command(inCommand), channel(inChannel), metaNumber(inMetaNumber), data(inData)
{
}

MidiEvent MidiEvent::ofChannel(int tick, MidiEventCommand command, int channel, int first, int second)
{
    java::ArrayList<int> numbers;
    numbers.add(first);
    if (MidiEventCommandUtil::getNumberCount(command) > 1)
    {
        numbers.add(second);
    }
    return MidiEvent(tick, command, channel, -1, numbers);
}

MidiEvent MidiEvent::ofController(int tick, int channel, MidiEventController controller, int value)
{
    return ofChannel(tick, MidiEventCommand::CONTROL_CHANGE, channel, MidiEventControllerUtil::getNumber(controller),
                     value);
}

MidiEvent MidiEvent::ofMeta(int tick, MidiEventMetaType type, const java::ArrayList<int> &bytes)
{
    return ofMetaNumber(tick, MidiEventMetaTypeUtil::getNumber(type), bytes);
}

MidiEvent MidiEvent::ofMetaNumber(int tick, int number, const java::ArrayList<int> &bytes)
{
    return MidiEvent(tick, MidiEventCommand::META, -1, number, bytes);
}

MidiEvent MidiEvent::ofSystemExclusive(int tick, MidiEventCommand command, const java::ArrayList<int> &bytes)
{
    return MidiEvent(tick, command, -1, -1, bytes);
}

int MidiEvent::getStatus() const
{
    return isOfChannel() ? MidiEventCommandUtil::getStatus(command) | channel
                         : MidiEventCommandUtil::getStatus(command);
}

bool MidiEvent::isOfChannel() const
{
    return MidiEventCommandUtil::isOfChannel(command);
}

MidiEventMetaType MidiEvent::getMetaType() const
{
    return command == MidiEventCommand::META ? MidiEventMetaTypeUtil::ofNumber(metaNumber) : MidiEventMetaType::NONE;
}

MidiEventController MidiEvent::getController() const
{
    return command == MidiEventCommand::CONTROL_CHANGE ? MidiEventControllerUtil::ofNumber(data.get(0))
                                                       : MidiEventController::NONE;
}

int MidiEvent::getDataCount() const
{
    return static_cast<int>(data.size());
}

int MidiEvent::getData(int index) const
{
    return data.get(index);
}

bool MidiEvent::isKeyPress() const
{
    return command == MidiEventCommand::NOTE_ON && data.get(1) > 0;
}

bool MidiEvent::isKeyRelease() const
{
    return command == MidiEventCommand::NOTE_OFF || (command == MidiEventCommand::NOTE_ON && data.get(1) == 0);
}

int MidiEvent::getBend() const
{
    return data.get(0) | (data.get(1) << 7);
}

int MidiEvent::getTempo() const
{
    return static_cast<int>(data.size()) < 3 ? MidiTempoMap::DEFAULT_TEMPO
                                             : (data.get(0) << 16) | (data.get(1) << 8) | data.get(2);
}

java::String MidiEvent::getText() const
{
    java::StringBuilder text;
    for (int i = 0; i < static_cast<int>(data.size()); i++)
    {
        text.append(static_cast<char>(data.get(i)));
    }
    return text.toString();
}

java::String MidiEvent::describe() const
{
    if (isOfChannel())
    {
        return java::String("channel ") + java::String::valueOf(channel + 1) + ": " + describeMessage();
    }
    if (command != MidiEventCommand::META)
    {
        return java::String("system exclusive, ") + java::String::valueOf(static_cast<int>(data.size())) + " bytes";
    }
    switch (getMetaType())
    {
    case MidiEventMetaType::TRACK_NAME:
        return "track name " + getText();
    case MidiEventMetaType::END_OF_TRACK:
        return "end of track";
    case MidiEventMetaType::TEMPO:
        return java::String("tempo ") + java::String::valueOf(getTempo()) + " microseconds per quarter note";
    default:
        return java::String("meta event ") + java::String::valueOf(metaNumber) + ", " +
               java::String::valueOf(static_cast<int>(data.size())) + " bytes";
    }
}

java::String MidiEvent::describeMessage() const
{
    switch (command)
    {
    case MidiEventCommand::NOTE_OFF:
        return "note off " + GeneralMidi::getKeyName(channel, data.get(0));
    case MidiEventCommand::NOTE_ON:
        return "note on " + GeneralMidi::getKeyName(channel, data.get(0)) + ", velocity " +
               java::String::valueOf(data.get(1));
    case MidiEventCommand::KEY_PRESSURE:
        return "key pressure " + GeneralMidi::getKeyName(channel, data.get(0)) + ", " +
               java::String::valueOf(data.get(1));
    case MidiEventCommand::CONTROL_CHANGE:
        return describeController() + " " + java::String::valueOf(data.get(1));
    case MidiEventCommand::PROGRAM_CHANGE:
        return java::String("program ") + java::String::valueOf(data.get(0)) + " " +
               GeneralMidi::getProgramName(data.get(0));
    case MidiEventCommand::CHANNEL_PRESSURE:
        return java::String("channel pressure ") + java::String::valueOf(data.get(0));
    default:
        return java::String("pitch bend ") + java::String::valueOf(getBend() - GeneralMidi::CENTERED_BEND);
    }
}

java::String MidiEvent::describeController() const
{
    const MidiEventController controller = getController();
    return controller == MidiEventController::OTHER
               ? MidiEventControllerUtil::getLabel(controller) + " " + java::String::valueOf(data.get(0))
               : MidiEventControllerUtil::getLabel(controller);
}
