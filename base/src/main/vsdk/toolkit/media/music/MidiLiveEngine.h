#ifndef __VSDK_MIDI_LIVE_ENGINE__
#define __VSDK_MIDI_LIVE_ENGINE__

class MidiEvent;

/**
Plays the messages of MIDI when they are given, as the ones of the keyboard of a piano, and keeps the wave of what is
heard. A `MidiEngine` plays a sequence instead.

Its methods are called from the thread of the user and do not wait for the one of the sound.

C++ port of Java's `vsdk.toolkit.media.music.MidiLiveEngine`.
C++ port note: `readWave` takes the count of samples, which is the length of the array in Java.
*/
class MidiLiveEngine
{
  public:
    virtual ~MidiLiveEngine()
    {
    }

    /**
    Gives a message of a channel to the synthesizer now. The first one opens the sound.
    */
    virtual void processEvent(const MidiEvent &event) = 0;

    /**
    Silence, and the sound closed until the next message
    */
    virtual void stop() = 0;

    /**
    Takes the last samples that were made, both sides joined, from -1 to 1 and from the oldest one, silence included
    */
    virtual void readWave(double *samples, int count) = 0;

    /**
    The frames of a second of the wave
    */
    virtual int getSampleRate() const = 0;
};

#endif
