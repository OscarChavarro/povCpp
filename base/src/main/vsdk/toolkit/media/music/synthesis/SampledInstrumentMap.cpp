#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentMap.h"

SampledInstrumentMap::SampledInstrumentMap()
{
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        programFiles[i] = "";
    }
    for (int i = 0; i < GeneralMidi::KEYS; i++)
    {
        percussionFiles[i] = "";
    }
}

const java::String &SampledInstrumentMap::getProgramFile(int program) const
{
    return programFiles[program];
}

void SampledInstrumentMap::setProgramFile(int program, const java::String &file)
{
    programFiles[program] = file;
}

const java::String &SampledInstrumentMap::getPercussionFile(int key) const
{
    return percussionFiles[key];
}

void SampledInstrumentMap::setPercussionFile(int key, const java::String &file)
{
    percussionFiles[key] = file;
}

void SampledInstrumentMap::addOnce(java::ArrayList<java::String> &files, const java::String &file)
{
    if (file.isEmpty())
    {
        return;
    }
    for (long i = 0; i < files.size(); i++)
    {
        if (files.get(i).equals(file))
        {
            return;
        }
    }
    files.add(file);
}

java::ArrayList<java::String> SampledInstrumentMap::getFiles() const
{
    java::ArrayList<java::String> files;
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        addOnce(files, programFiles[i]);
    }
    for (int i = 0; i < GeneralMidi::KEYS; i++)
    {
        addOnce(files, percussionFiles[i]);
    }
    return files;
}

java::ArrayList<java::String> SampledInstrumentMap::getFilesOf(const MidiSequence &sequence) const
{
    java::ArrayList<java::String> files;
    const java::ArrayList<MidiEvent> events = sequence.getEventsInOrder();
    int programs[GeneralMidi::CHANNELS] = {};
    for (long i = 0; i < events.size(); i++)
    {
        const MidiEvent &event = events.get(i);
        if (!event.isOfChannel())
        {
            continue;
        }
        const int channel = event.getChannel();
        if (event.getCommand() == MidiEventCommand::PROGRAM_CHANGE)
        {
            programs[channel] = event.getData(0);
        }
        else if (event.isKeyPress())
        {
            addOnce(files, channel == GeneralMidi::PERCUSSION_CHANNEL ? percussionFiles[event.getData(0)]
                                                                      : programFiles[programs[channel]]);
        }
    }
    return files;
}
