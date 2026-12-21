#ifndef __VSDK_MIDI_PORT_SYNTHESIZER__
#define __VSDK_MIDI_PORT_SYNTHESIZER__

#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiSynthesizer.h"

class MidiEvent;
class MidiOutputPort;

/**
The synthesizer at the other side of a `MidiOutputPort`, as a `MidiSynthesizer`:
it has the instruments and the loudspeaker, so this one gives silence, and what
it sends are the messages, each one with the time of its frame. The device of
its `MidiPlayer` only has to ask for the frames at their pace.

The values of the channels before the first note are sent once, and not one by
one: going to a position does not send all the messages before it.

A channel that is not audible has the volume 0 in the port.

C++ port of Java's `vsdk.toolkit.media.music.MidiPortSynthesizer`.
C++ port note: the port is not owned.
*/
class MidiPortSynthesizer : public MidiSynthesizer
{
  private:
    MidiOutputPort &port;
    int programs[GeneralMidi::CHANNELS];
    int bends[GeneralMidi::CHANNELS];
    /// The values of the controllers of each channel, one channel after the other
    int controllers[GeneralMidi::CHANNELS * (GeneralMidi::LAST_VALUE + 1)];
    bool audible[GeneralMidi::CHANNELS];
    /// Whether the port received something in the channel after it was silenced
    bool used[GeneralMidi::CHANNELS];
    /// Whether the port does not have the values of the channel yet
    bool pending[GeneralMidi::CHANNELS];
    double sampleRate;
    /// The time of the port for the frame 0, known when the first ones are asked for
    double origin;
    bool started;
    long frames;

    void forgetValues();

    static int indexOf(int channel, int controller);

    /**
    The time of the port for the next frame. The frames that are asked for late
    move the next ones, which keep their distances.
    */
    double timeOfTheNextFrame();

    void sendController(int channel, int controller, int value);

    void sendMessage(MidiEventCommand command, int channel, int first, int second);

    void sendVolume(int channel);

    void sendBend(int channel);

    /**
    Sends the values of a channel that the port does not have
    */
    void sendPendingValues(int channel);

    void changeController(int channel, const MidiEvent &event);

  public:
    explicit MidiPortSynthesizer(MidiOutputPort &inPort);

    void reset(int inSampleRate) override;

    void processEvent(const MidiEvent &event) override;

    void setChannelAudible(int channel, bool inAudible) override;

    /**
    Silence: what is heard comes from the port
    */
    void render(short *samples, int firstFrame, int inFrames) override;
};

#endif
