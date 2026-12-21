#ifndef __VSDK_SAMPLED_SYNTHESIZER__
#define __VSDK_SAMPLED_SYNTHESIZER__

#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/SampledNotes.h"
#include "vsdk/toolkit/media/music/synthesis/SampledSynthesizerVoice.h"

class MidiEvent;
class SampledInstrumentBank;

/**
Plays MIDI with recorded sounds, the wave table synthesis of the cards that came after the ones of FM (Gravis
UltraSound, Sound Blaster AWE32...), with the instruments of a `SampledInstrumentBank`: each note is the sound of its
key, faster or slower until it has its pitch, with the loop, the envelope, the tremolo and the vibrato of its region.

It is not an emulator of a card: it has neither the memory, the voices nor the rates of one, and it interpolates the
samples with curves.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.SampledSynthesizer`.
C++ port note: the bank is not owned, and must live as long as the synthesizer.
*/
class SampledSynthesizer : public MidiSynthesizer
{
  public:
    /// The notes at once
    static constexpr int VOICES = 64;
    /// The samples between two values of the envelopes
    static constexpr int BLOCK = 32;

  private:
    SampledSynthesizerVoice voices[VOICES];
    SampledNotes notes;
    double leftSide[BLOCK];
    double rightSide[BLOCK];

    void renderBlock(short *samples, int firstFrame, int frames);

    static short toSample(double value);

  public:
    explicit SampledSynthesizer(const SampledInstrumentBank &bank);

    SampledSynthesizer(const SampledSynthesizer &) = delete;
    SampledSynthesizer &operator=(const SampledSynthesizer &) = delete;

    void reset(int sampleRate) override;

    void setChannelAudible(int channel, bool audible) override;

    void processEvent(const MidiEvent &event) override;

    void render(short *samples, int firstFrame, int frames) override;
};

#endif
