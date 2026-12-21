#ifndef __VSDK_FM_SYNTHESIZER__
#define __VSDK_FM_SYNTHESIZER__

#include "vsdk/toolkit/media/music/MidiSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmNotes.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"

class FmInstrument;
class FmInstrumentBank;
class FmPlayedVoice;
class MidiEvent;

/**
Plays MIDI by FM synthesis, the one of the cards of the games of the nineties
(Adlib, Sound Blaster...), with the instruments of an `FmInstrumentBank`: one or
two voices for each note, each one of a modulator and a carrier, and the
percussion of the channel 10.

It computes the waves of the operators with floating point numbers, with the
times and the depths of the chips of the OPL family. It is not an emulator of a
chip: it does not give its samples one by one, has more voices than it, and
places each channel anywhere between both sides.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmSynthesizer`.
C++ port note: it keeps a copy of the bank.
*/
class FmSynthesizer : public MidiSynthesizer
{
  public:
    /// The notes at once, or half of them for the instruments of two voices
    static constexpr int VOICES = 48;
    /// The samples with the same envelopes
    static constexpr int BLOCK = 32;

  private:
    FmSynthesizerVoice voices[VOICES];
    /// The same voices, as the notes take them
    FmPlayedVoice *playedVoices[VOICES];
    FmNotes notes;
    double leftSide[BLOCK];
    double rightSide[BLOCK];
    double sampleRate;
    double time;

    void renderBlock(short *samples, int firstFrame, int frames);

    static short toSample(double value);

  public:
    explicit FmSynthesizer(const FmInstrumentBank &inBank);

    FmSynthesizer(const FmSynthesizer &) = delete;
    FmSynthesizer &operator=(const FmSynthesizer &) = delete;

    /**
    The frequency of a pitch, in semitones from the key 0
    */
    static double frequencyOf(double pitch);

    /**
    The pitch, in semitones from the key 0, that a voice of an instrument gives
    to a key: the fixed key of the instrument or the one of the note, with the
    offset of the voice, in the octaves that the chips play, and with the detune
    of the second voice
    @param voice 0 for the first voice and 1 for the second one
    */
    static double pitchOf(const FmInstrument &instrument, int voice, int key);

    void reset(int inSampleRate) override;

    void setChannelAudible(int channel, bool inAudible) override;

    void processEvent(const MidiEvent &event) override;

    void render(short *samples, int firstFrame, int frames) override;
};

#endif
