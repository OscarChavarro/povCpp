#ifndef __VSDK_MIDI_ENGINE__
#define __VSDK_MIDI_ENGINE__

/**
What makes the sound of one `MidiSequence` for a `MidiPlayer`, in a thread of
its own: the player has the state that the user changes, and the engine only
plays from a position, or is silent.

Its methods are called from the thread of the player and do not wait for the
one of the sound.

C++ port of Java's `vsdk.toolkit.media.music.MidiEngine`.
*/
class MidiEngine
{
  public:
    virtual ~MidiEngine()
    {
    }

    /**
    Plays from a second of the sequence, with the programs, the controllers and
    the bends that the events before it left. When it plays already, it goes
    there. False when nothing can play it.
    */
    virtual bool play(double second) = 0;

    /**
    Silence
    */
    virtual void stop() = 0;

    /**
    Whether it plays; what plays it may end by itself
    */
    virtual bool isPlaying() const = 0;

    /**
    The second that is heard now, which goes on after the last event
    */
    virtual double getPosition() const = 0;

    /**
    The volume of a channel, from 0 to 127, or `MidiPlayer.OF_THE_SEQUENCE`
    */
    virtual void setVolume(int channel, int volume) = 0;

    /**
    The pan of a channel, from 0 (left) to 127 (right), or
    `MidiPlayer.OF_THE_SEQUENCE`
    */
    virtual void setPan(int channel, int pan) = 0;

    virtual void setAudible(int channel, bool audible) = 0;
};

#endif
