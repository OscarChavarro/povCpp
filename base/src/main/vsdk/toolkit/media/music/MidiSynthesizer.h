#ifndef __VSDK_MIDI_SYNTHESIZER__
#define __VSDK_MIDI_SYNTHESIZER__

class MidiEvent;

/**
What gives sound to the messages of the 16 channels of MIDI: a synthesizer
with its instruments. A `MidiPlayer` gives it the messages of a sequence at
their time, and asks for the samples between them.

C++ port of Java's `vsdk.toolkit.media.music.MidiSynthesizer`.
*/
class MidiSynthesizer
{
  public:
    virtual ~MidiSynthesizer()
    {
    }

    /**
    Silence, with the values of General MIDI in every channel: the program 0,
    the default volume, the centered pan... The channels that are not audible
    stay so.
    @param sampleRate the frames of a second of the next samples
    */
    virtual void reset(int sampleRate) = 0;

    /**
    Takes a message of a channel; the other events do nothing
    */
    virtual void processEvent(const MidiEvent &event) = 0;

    /**
    Whether a channel is heard: its notes play in any case, so that they are
    heard as soon as it is audible again
    */
    virtual void setChannelAudible(int channel, bool audible) = 0;

    /**
    Writes the next frames, with two samples each one, at the left and at the
    right
    @param firstFrame the first frame of samples to write
    */
    virtual void render(short *samples, int firstFrame, int frames) = 0;
};

#endif
