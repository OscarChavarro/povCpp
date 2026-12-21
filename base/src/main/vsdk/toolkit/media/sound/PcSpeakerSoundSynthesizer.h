#ifndef __VSDK_PC_SPEAKER_SOUND_SYNTHESIZER__
#define __VSDK_PC_SPEAKER_SOUND_SYNTHESIZER__

#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"

class PcmSound;

/**
Plays a sound of the PC speaker into a digitized sound, as chocolate-doom
emulates the speaker (PcSoundModule and PcSoundMixer): each tone lasts
1000 / 140 milliseconds, rounded down to 7, and so (7 * sampleRate) / 1000
samples; its frequency is TIMER_FREQUENCY over the divisor of the tone in the
table of DMX, and the tone 0, the ones out of the table and the ones whose
divisor is 0 are silence. The wave is square, of amplitude
SQUARE_WAVE_AMPLITUDE: the sample n of a frequency f is positive when
(n * f * 2) / sampleRate is even and negative when it is odd, n counted from
the last change of the frequency, and 0 in the silence.

The sound given is mono, with signed samples of 16 bits, little endian, as
chocolate-doom mixes them.
*/
class PcSpeakerSoundSynthesizer
{
  public:
    /// The frequency of the clock of the timer of the PC, in hertz
    static constexpr int TIMER_FREQUENCY = 1193181;
    static constexpr int SQUARE_WAVE_AMPLITUDE = 0x2000;
    /// The milliseconds of a tone, rounded down as DMX rounds them
    static constexpr int TONE_MILLISECONDS = 1000 / PcSpeakerSound::TONES_PER_SECOND;
    static constexpr int BITS_PER_SAMPLE = 16;

  private:
    static constexpr int TONE_COUNT = 128;
    /// The divisors of the timer of the tones of DMX
    static const int DIVISORS[TONE_COUNT];

  public:
    /**
    The number of tones of the table of DMX
    */
    static int getToneCount();

    /**
    The frequency of a tone in hertz, rounded down, or 0 for the silence
    */
    static int frequencyOf(int tone);

    /**
    The samples of a tone at a sample rate
    */
    static int samplesPerTone(int sampleRate);

    /**
    The sample of the square wave of a frequency: its sample phaseOffset,
    counted from the last change of the frequency; 0 for the frequency 0
    */
    static int squareWaveAt(long long phaseOffset, int frequency, int sampleRate);

    /**
    The sound at a positive sample rate, owned by the caller: mono, signed
    samples of 16 bits, one run of samplesPerTone(sampleRate) samples for each
    tone
    */
    static PcmSound *toPcmSound(const PcSpeakerSound &sound, int sampleRate);
};

#endif
