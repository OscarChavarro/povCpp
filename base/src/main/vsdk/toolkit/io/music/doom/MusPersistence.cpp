#include "java/io/IOException.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/music/doom/MusHeader.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusScore.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

constexpr int MusPersistence::HEADER_SIZE;
constexpr int MusPersistence::CHANNELS;
constexpr int MusPersistence::DIVISION;
constexpr int MusPersistence::MUS_PERCUSSION;
constexpr int MusPersistence::LAST_OF_ITS_TIME;
constexpr int MusPersistence::KIND_MASK;
constexpr int MusPersistence::CHANNEL_MASK;
constexpr int MusPersistence::RELEASE_KEY;
constexpr int MusPersistence::PRESS_KEY;
constexpr int MusPersistence::PITCH_WHEEL;
constexpr int MusPersistence::SYSTEM_EVENT;
constexpr int MusPersistence::CHANGE_CONTROLLER;
constexpr int MusPersistence::SCORE_END;
constexpr int MusPersistence::MORE;
constexpr int MusPersistence::PROGRAM_CONTROLLER;
constexpr int MusPersistence::LAST_VALUE_CONTROLLER;
constexpr int MusPersistence::FIRST_SYSTEM_CONTROLLER;
constexpr int MusPersistence::LAST_SYSTEM_CONTROLLER;
constexpr int MusPersistence::CONTROLLERS[];
constexpr int MusPersistence::WHEEL_STEP;
constexpr const char *MusPersistence::HEADER_TYPE;
constexpr const char *MusPersistence::INSTRUMENTS_TYPE;
constexpr const char *MusPersistence::TRACK_TYPE;
constexpr const char *MusPersistence::EVENT_TYPE;

MusPersistence::Conversion::Conversion(int inRemaining)
    : remaining(inRemaining), tick(0), delay(0), ended(false), valid(true)
{
    for (int i = 0; i < CHANNELS; i++)
    {
        midiChannels[i] = -1;
    }
}

bool MusPersistence::Conversion::take(int bytes)
{
    if (remaining < bytes)
    {
        valid = false;
        return false;
    }
    remaining -= bytes;
    return true;
}

int MusPersistence::Conversion::allocateMidiChannel() const
{
    int highest = -1;
    for (int i = 0; i < CHANNELS; i++)
    {
        highest = java::Math::max(highest, midiChannels[i]);
    }
    const int channel = highest + 1;
    return channel == GeneralMidi::PERCUSSION_CHANNEL ? channel + 1 : channel;
}

int MusPersistence::Conversion::getMidiChannel(int musChannel)
{
    if (musChannel == MUS_PERCUSSION)
    {
        return GeneralMidi::PERCUSSION_CHANNEL;
    }
    if (midiChannels[musChannel] < 0)
    {
        midiChannels[musChannel] = allocateMidiChannel();
        track.addEvent(
            MidiEvent::ofController(tick, midiChannels[musChannel], MidiEventController::ALL_NOTES_OFF, 0));
    }
    return midiChannels[musChannel];
}

void MusPersistence::Conversion::addEvent(const MidiEvent &event)
{
    eventIndexes.add(track.getEventCount());
    track.addEvent(event);
}

void MusPersistence::Conversion::addMessage(MidiEventCommand command, int channel, int first, int second)
{
    addEvent(MidiEvent::ofChannel(tick, command, channel, first, second));
}

void MusPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("MusPersistence: can not read the lump");
    }
}

int MusPersistence::readUInt8(PersistenceElement &in)
{
    int value = 0;
    check(in.readUInt8(&value));
    return value;
}

int MusPersistence::readUInt16LE(PersistenceElement &in)
{
    int value = 0;
    check(in.readUInt16LE(&value));
    return value;
}

MusPersistence::MusPersistence()
{
    for (int i = 0; i < CHANNELS; i++)
    {
        velocities[i] = GeneralMidi::LAST_VALUE;
    }
}

MidiSequence *MusPersistence::importMus(PersistenceElement &in, int length)
{
    const MusScore *score = importScore(in, length);
    MidiSequence *sequence = score == nullptr ? nullptr : new MidiSequence(score->getSequence());
    delete score;
    return sequence;
}

MusScore *MusPersistence::importScore(PersistenceElement &in, int length)
{
    if (length < 0)
    {
        throw java::IOException("MusPersistence: negative length");
    }
    if (length < HEADER_SIZE)
    {
        skipTheRest(in, length);
        return nullptr;
    }
    const MusHeader header = importHeader(in, length);
    const int read = HEADER_SIZE + 2 * header.getInstrumentCount();
    if (header.getScoreStart() < read || header.getScoreStart() >= length)
    {
        skipTheRest(in, length - read);
        return nullptr;
    }
    skipTheRest(in, header.getScoreStart() - read);
    Conversion conversion(length - header.getScoreStart());
    importTrack(in, conversion);
    skipTheRest(in, conversion.remaining);
    if (!conversion.valid)
    {
        return nullptr;
    }
    java::ArrayList<MidiTrack> tracks;
    tracks.add(conversion.track);
    return new MusScore(header, MidiSequence(MidiSequence::ONE_TRACK, DIVISION, tracks), conversion.eventIndexes);
}

MusHeader MusPersistence::importHeader(PersistenceElement &in, int length)
{
    PersistenceLabel *label = in.startLabel(HEADER_TYPE, "header");
    try
    {
        java::String id;
        check(in.readFixedSizeAsciiString(4, &id));
        const int scoreLength = readUInt16LE(in);
        const int scoreStart = readUInt16LE(in);
        const int primaryChannels = readUInt16LE(in);
        const int secondaryChannels = readUInt16LE(in);
        const int instrumentCount = readUInt16LE(in);
        // Two bytes that are not used
        readUInt16LE(in);
        const java::ArrayList<int> instruments = importInstruments(
            in, java::Math::min(instrumentCount, (java::Math::min(scoreStart, length) - HEADER_SIZE) / 2));
        in.endLabel(label);
        label = nullptr;
        return MusHeader(scoreLength, scoreStart, primaryChannels, secondaryChannels, instruments);
    }
    catch (...)
    {
        if (label != nullptr)
        {
            in.endLabel(label);
        }
        throw;
    }
}

java::ArrayList<int> MusPersistence::importInstruments(PersistenceElement &in, int count)
{
    java::ArrayList<int> instruments;
    if (count <= 0)
    {
        return instruments;
    }
    PersistenceLabel *label = in.startLabel(INSTRUMENTS_TYPE, "instruments");
    try
    {
        for (int i = 0; i < count; i++)
        {
            const int instrument = readUInt16LE(in);
            instruments.add(instrument);
        }
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
    return instruments;
}

void MusPersistence::importTrack(PersistenceElement &in, Conversion &conversion)
{
    PersistenceLabel *trackLabel = in.startLabel(TRACK_TYPE, "track");
    try
    {
        while (conversion.valid && !conversion.ended)
        {
            importEvent(in, conversion);
        }
    }
    catch (...)
    {
        in.endLabel(trackLabel);
        throw;
    }
    in.endLabel(trackLabel);
}

void MusPersistence::describe(PersistenceLabel *label, const Conversion &conversion)
{
    if (label == &PersistenceLabel::NONE)
    {
        return;
    }
    const MidiTrack &track = conversion.track;
    java::String text = track.getEvent(track.getEventCount() - 1).describe();
    if (conversion.delay > 0)
    {
        text = text + ", then " + java::String::valueOf(static_cast<long>(conversion.delay)) + " ticks";
    }
    label->setText(text);
}

void MusPersistence::importEvent(PersistenceElement &in, Conversion &conversion)
{
    PersistenceLabel *label = in.startLabel(EVENT_TYPE, "event");
    try
    {
        importEventFields(in, label, conversion);
    }
    catch (...)
    {
        in.endLabel(label);
        throw;
    }
    in.endLabel(label);
}

void MusPersistence::importEventFields(PersistenceElement &in, PersistenceLabel *label, Conversion &conversion)
{
    conversion.delay = 0;
    if (!conversion.take(1))
    {
        return;
    }
    const int descriptor = readUInt8(in);
    const int channel = conversion.getMidiChannel(descriptor & CHANNEL_MASK);
    const int kind = descriptor & KIND_MASK;
    if (kind == SCORE_END)
    {
        conversion.addEvent(
            MidiEvent::ofMeta(conversion.tick, MidiEventMetaType::END_OF_TRACK, java::ArrayList<int>()));
        conversion.ended = true;
    }
    else if (kind > CHANGE_CONTROLLER)
    {
        conversion.valid = false;
        return;
    }
    else if (!conversion.take(kind == CHANGE_CONTROLLER ? 2 : 1))
    {
        return;
    }
    switch (kind)
    {
    case RELEASE_KEY:
    {
        const int key = readUInt8(in);
        conversion.addMessage(MidiEventCommand::NOTE_OFF, channel, key & GeneralMidi::LAST_VALUE, 0);
        break;
    }
    case PRESS_KEY:
    {
        const int key = readUInt8(in);
        if ((key & MORE) != 0)
        {
            if (!conversion.take(1))
            {
                return;
            }
            const int velocity = readUInt8(in);
            velocities[channel] = velocity & GeneralMidi::LAST_VALUE;
        }
        conversion.addMessage(MidiEventCommand::NOTE_ON, channel, key & GeneralMidi::LAST_VALUE,
                              velocities[channel]);
        break;
    }
    case PITCH_WHEEL:
    {
        const int wheel = readUInt8(in);
        conversion.addMessage(MidiEventCommand::PITCH_BEND, channel, (wheel * WHEEL_STEP) & GeneralMidi::LAST_VALUE,
                              (wheel * WHEEL_STEP) >> 7);
        break;
    }
    case SYSTEM_EVENT:
    {
        const int controller = readUInt8(in);
        addSystemMessage(conversion, channel, controller);
        break;
    }
    case CHANGE_CONTROLLER:
    {
        const int controller = readUInt8(in);
        const int value = readUInt8(in);
        addControllerMessage(conversion, channel, controller, value);
        break;
    }
    default:
        // The end of the score has no data
        break;
    }
    if (conversion.valid && !conversion.ended && (descriptor & LAST_OF_ITS_TIME) != 0)
    {
        // The ticks up to the next events, 7 bits in each byte from the high ones
        if (!conversion.take(1))
        {
            return;
        }
        const int delay = readUInt8(in);
        conversion.delay = delay & GeneralMidi::LAST_VALUE;
        bool more = (delay & MORE) != 0;
        while (more)
        {
            if (!conversion.take(1))
            {
                return;
            }
            const int delayLowBits = readUInt8(in);
            conversion.delay = static_cast<int>(static_cast<unsigned int>(conversion.delay) << 7) |
                               (delayLowBits & GeneralMidi::LAST_VALUE);
            more = (delayLowBits & MORE) != 0;
        }
        conversion.tick += conversion.delay;
    }
    if (conversion.valid)
    {
        describe(label, conversion);
    }
}

void MusPersistence::addSystemMessage(Conversion &conversion, int channel, int controller)
{
    if (controller < FIRST_SYSTEM_CONTROLLER || controller > LAST_SYSTEM_CONTROLLER)
    {
        conversion.valid = false;
        return;
    }
    conversion.addMessage(MidiEventCommand::CONTROL_CHANGE, channel, CONTROLLERS[controller], 0);
}

void MusPersistence::addControllerMessage(Conversion &conversion, int channel, int controller, int value)
{
    if (controller > LAST_VALUE_CONTROLLER)
    {
        conversion.valid = false;
        return;
    }
    if (controller == PROGRAM_CONTROLLER)
    {
        conversion.addMessage(MidiEventCommand::PROGRAM_CHANGE, channel, value & GeneralMidi::LAST_VALUE, 0);
    }
    else
    {
        // The values of MUS have 8 bits, but the ones of MIDI have 7
        conversion.addMessage(MidiEventCommand::CONTROL_CHANGE, channel, CONTROLLERS[controller],
                              java::Math::min(value, GeneralMidi::LAST_VALUE));
    }
}

void MusPersistence::skipTheRest(PersistenceElement &in, int count)
{
    if (count > 0)
    {
        check(in.skip(count));
    }
}
