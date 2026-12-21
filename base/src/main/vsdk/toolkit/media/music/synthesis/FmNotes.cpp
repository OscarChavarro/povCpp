#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/FmNotes.h"
#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"

FmNotes::FmNotes(const FmInstrumentBank &inBank, FmPlayedVoice *const *inVoices, int inVoiceCount)
    : MidiNotes(inVoiceCount), bank(inBank), voices(inVoices)
{
}

PlayedVoice &FmNotes::getPlayedVoice(int index) const
{
    return *voices[index];
}

void FmNotes::startNote(int channel, int key, int velocity)
{
    const bool percussion = channel == GeneralMidi::PERCUSSION_CHANNEL;
    if (percussion && !bank.hasPercussion(key))
    {
        return;
    }
    const FmInstrument &instrument = percussion ? bank.getPercussion(key) : bank.getProgram(getProgram(channel));
    startVoice(instrument, 0, channel, key, velocity);
    if (instrument.isDoubleVoice())
    {
        startVoice(instrument, 1, channel, key, velocity);
    }
}

void FmNotes::startVoice(const FmInstrument &instrument, int index, int channel, int key, int velocity)
{
    const int place = takeVoice(channel, key, velocity, index > 0);
    if (place == NO_VOICE)
    {
        return;
    }
    voices[place]->start(instrument.getVoice(index), FmSynthesizer::pitchOf(instrument, index, key), getBend(channel));
    settleVoice(place);
}
