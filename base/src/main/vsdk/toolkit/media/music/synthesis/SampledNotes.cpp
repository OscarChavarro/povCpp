#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledNotes.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledSynthesizerVoice.h"

SampledNotes::SampledNotes(const SampledInstrumentBank &inBank, SampledSynthesizerVoice *inVoices, int inVoiceCount)
    : MidiNotes(inVoiceCount), bank(inBank), voices(inVoices)
{
}

PlayedVoice &SampledNotes::getPlayedVoice(int index) const
{
    return voices[index];
}

void SampledNotes::startNote(int channel, int key, int velocity)
{
    const bool percussion = channel == GeneralMidi::PERCUSSION_CHANNEL;
    const SampledInstrument *instrument = percussion ? bank.getPercussion(key) : bank.getProgram(getProgram(channel));
    if (instrument == nullptr)
    {
        return;
    }
    const SampledRegion &region = instrument->getRegionOfKey(key);
    const int place = takeVoice(channel, key, velocity, false);
    voices[place].start(region, region.pitchOf(key), getBend(channel), percussion);
    settleVoice(place);
}
