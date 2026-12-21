#ifndef __VSDK_FM_NOTES__
#define __VSDK_FM_NOTES__

#include "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/MidiNotes.h"

class FmInstrument;
class FmPlayedVoice;

/**
Plays the messages of the 16 channels of MIDI with the voices of a synthesizer of FM and the instruments of an
`FmInstrumentBank`: one or two voices for each note, and the percussion of the channel 10.

How a voice sounds is of each synthesizer.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmNotes`.
C++ port note: it keeps a copy of the bank, and the voices are not owned: they
may be given after it is made, before its first `reset`.
*/
class FmNotes : public MidiNotes
{
  private:
    FmInstrumentBank bank;
    FmPlayedVoice *const *voices;

    void startVoice(const FmInstrument &instrument, int index, int channel, int key, int velocity);

  protected:
    PlayedVoice &getPlayedVoice(int index) const override;

    void startNote(int channel, int key, int velocity) override;

  public:
    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    FmNotes(const FmInstrumentBank &inBank, FmPlayedVoice *const *inVoices, int inVoiceCount);

    FmNotes(const FmNotes &) = delete;
    FmNotes &operator=(const FmNotes &) = delete;
};

#endif
