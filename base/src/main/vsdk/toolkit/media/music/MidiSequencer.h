#ifndef __VSDK_MIDI_SEQUENCER__
#define __VSDK_MIDI_SEQUENCER__

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEngine.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class MidiSequence;
class MidiSynthesizer;
class SoundDevice;

/**
The `MidiEngine` of a `MidiSynthesizer` and a `SoundDevice`, which it opens
while it plays: it is the source of its samples, and gives each event to the
synthesizer at its frame. The notes that started before the position from which
it plays are not heard.

It can loop: the sequence starts again at its last event, in the same samples,
and the notes that were released fade over its start.

The thread of the device calls `fill`, so the music does not wait for what the
thread of the player does.

C++ port of Java's `vsdk.toolkit.media.music.MidiSequencer`.
C++ port note: the synthesizer and the device are not owned.
*/
class MidiSequencer : public MidiEngine, public SoundSource
{
  public:
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr int STEREO = 2;
    /// The periods of a second: how often the device asks for samples
    static constexpr int PERIODS_PER_SECOND = 50;
    /// The periods given to the device that are not heard yet
    static constexpr int PERIODS_AHEAD = 2;

  private:
    MidiSynthesizer &synthesizer;
    SoundDevice &device;
    java::ArrayList<MidiEvent> events;
    /// The second of each event
    java::ArrayList<double> times;
    int volumes[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    bool audible[GeneralMidi::CHANNELS];
    bool playing;
    bool looping;
    /// The first event that was not given to the synthesizer
    int nextEvent;
    /// Where the samples given to the device start, in seconds (before 0 when the sequence started again in them), and
    /// their frames
    double start;
    long framesGiven;
    /// When the device asked for the last ones, in nanoseconds
    long long lastFillTime;
    java::ReentrantLock mutable mutex;

    /**
    The samples given without the ones that wait in the device, and what passed
    since they were given, so that the position does not go from period to period
    */
    double getHeardPosition() const;

    void changeMixerValue(int channel, MidiEventController controller, int value, int defaultValue);

    /**
    The value that the events given before left in a controller
    */
    int findValue(int channel, MidiEventController controller, int defaultValue) const;

    void goTo(double seconds);

    /**
    The synthesizer as the events before the position leave it
    */
    void prepare();

    void giveMixerValue(int channel, MidiEventController controller, int value);

    /**
    Gives an event to the synthesizer, but a volume or a pan of a channel that
    has its own
    */
    void give(const MidiEvent &event);

    /**
    The first event is in a frame of the samples given, and the channels have the
    values of General MIDI. The synthesizer is not reset, which would cut the notes
    that fade.
    */
    void startAgain(long frame, int rate);

    double frameOf(int event, int rate) const;

  public:
    /**
    The device is of this sequencer, which opens it and closes it
    */
    MidiSequencer(const MidiSequence &sequence, MidiSynthesizer &inSynthesizer, SoundDevice &inDevice);

    bool play(double second) override;

    /**
    The synthesizer is silenced too: the one of another program goes on with its
    notes when nobody asks for samples
    */
    void stop() override;

    bool isPlaying() const override;

    double getPosition() const override;

    void setVolume(int channel, int volume) override;

    void setPan(int channel, int pan) override;

    void setAudible(int channel, bool inAudible) override;

    /**
    Whether the sequence starts again when it ends, without a silence between
    */
    void setLooping(bool inLooping);

    /**
    The next frames: the ones up to each event, and the event
    */
    void fill(short *samples, int frames) override;

    /**
    The channels change while they are heard
    */
    bool isLive() const override;
};

inline bool MidiSequencer::isLive() const
{
    return true;
}

#endif
