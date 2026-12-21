#ifndef __VSDK_SAMPLED_NOTES__
#define __VSDK_SAMPLED_NOTES__

#include "vsdk/toolkit/media/music/synthesis/MidiNotes.h"

class SampledInstrumentBank;
class SampledSynthesizerVoice;

/**
Plays the messages of the 16 channels of MIDI with the voices of a `SampledSynthesizer` and the instruments of a
`SampledInstrumentBank`: a voice for each note, with the region of its key.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledNotes`.
C++ port note: neither the bank nor the voices are owned; the voices may be given
after it is made, before its first `reset`.
*/
class SampledNotes : public MidiNotes
{
  private:
    const SampledInstrumentBank &bank;
    SampledSynthesizerVoice *voices;

  protected:
    PlayedVoice &getPlayedVoice(int index) const override;

    void startNote(int channel, int key, int velocity) override;

  public:
    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    SampledNotes(const SampledInstrumentBank &inBank, SampledSynthesizerVoice *inVoices, int inVoiceCount);

    SampledNotes(const SampledNotes &) = delete;
    SampledNotes &operator=(const SampledNotes &) = delete;
};

#endif
