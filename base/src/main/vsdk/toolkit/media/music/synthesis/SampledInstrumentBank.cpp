#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"

SampledInstrumentBank::SampledInstrumentBank(const SampledInstrumentMap &inMap) : map(inMap), programs(), percussions()
{
}

SampledInstrumentBank::~SampledInstrumentBank()
{
    for (long i = 0; i < instruments.size(); i++)
    {
        delete instruments.get(i);
    }
}

bool SampledInstrumentBank::hasFile(const java::String &file) const
{
    for (long i = 0; i < files.size(); i++)
    {
        if (files.get(i).equals(file))
        {
            return true;
        }
    }
    return false;
}

void SampledInstrumentBank::addInstrument(const java::String &file, SampledInstrument *instrument)
{
    files.add(file);
    instruments.add(instrument);
    for (int i = 0; i < GeneralMidi::PROGRAMS; i++)
    {
        if (map.getProgramFile(i).equals(file))
        {
            programs[i] = instrument;
        }
    }
    for (int i = 0; i < GeneralMidi::KEYS; i++)
    {
        if (map.getPercussionFile(i).equals(file))
        {
            percussions[i] = instrument;
        }
    }
}

int SampledInstrumentBank::getInstrumentCount() const
{
    return static_cast<int>(instruments.size());
}

const java::String &SampledInstrumentBank::getFile(int index) const
{
    return files.get(index);
}

const SampledInstrument &SampledInstrumentBank::getInstrument(int index) const
{
    return *instruments.get(index);
}
