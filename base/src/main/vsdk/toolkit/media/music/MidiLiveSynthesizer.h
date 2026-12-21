#ifndef __VSDK_MIDI_LIVE_SYNTHESIZER__
#define __VSDK_MIDI_LIVE_SYNTHESIZER__

#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/music/MidiLiveEngine.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class MidiEvent;
class MidiSynthesizer;
class SoundDevice;

/**
The `MidiLiveEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens with the first message and asks it for
the samples in its thread

C++ port of Java's `vsdk.toolkit.media.music.MidiLiveSynthesizer`.
C++ port note: the synthesizer and the device are not owned.
*/
class MidiLiveSynthesizer : public MidiLiveEngine, public SoundSource
{
  public:
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr int STEREO = 2;
    /// The periods of a second: the shorter they are, the sooner a note is heard
    static constexpr int PERIODS_PER_SECOND = 100;
    /// The frames of the wave that are kept
    static constexpr int WAVE_FRAMES = 8192;

  private:
    MidiSynthesizer &synthesizer;
    SoundDevice &device;
    /// The last samples, around `nextFrame`, where the next one goes
    double wave[WAVE_FRAMES];
    int nextFrame;
    int sampleRate;
    bool playing;
    java::ReentrantLock mutex;

    void give(const MidiEvent &event);

    void open();

    void changeRate(int rate);

  public:
    /**
    The device is of this engine, which opens it and closes it
    */
    MidiLiveSynthesizer(MidiSynthesizer &inSynthesizer, SoundDevice &inDevice);

    void processEvent(const MidiEvent &event) override;

    void stop() override;

    void fill(short *samples, int frames) override;

    bool isLive() const override;

    void readWave(double *samples, int count) override;

    int getSampleRate() const override;
};

inline bool MidiLiveSynthesizer::isLive() const
{
    return true;
}

inline int MidiLiveSynthesizer::getSampleRate() const
{
    return sampleRate;
}

#endif
