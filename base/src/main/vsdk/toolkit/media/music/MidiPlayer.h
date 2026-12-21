#ifndef __VSDK_MIDI_PLAYER__
#define __VSDK_MIDI_PLAYER__

#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"

class MidiEngine;
class MidiOutput;

/**
Plays a `MidiSequence` in a `MidiOutput`: it pauses, stops and goes to any
position. The sound is made by the `MidiEngine` of the output, in a thread of
its own.

Each channel has a mixer over the sequence: a volume and a pan, the ones that
the sequence gives (`OF_THE_SEQUENCE`) until others are set, and whether it is
heard.

Its methods are of one thread.

C++ port of Java's `vsdk.toolkit.media.music.MidiPlayer`.
C++ port note: the player owns the engine that the output gives; the output is
not owned, and what it is made of must live as long as the player uses it.
*/
class MidiPlayer
{
  public:
    /// The seconds after the last event, while the last notes fade
    static constexpr double TAIL = 1.0;
    /// The volume and the pan of a channel that follows the events
    static constexpr int OF_THE_SEQUENCE = -1;

  private:
    MidiSequence sequence;
    double duration;
    int volumes[GeneralMidi::CHANNELS];
    int pans[GeneralMidi::CHANNELS];
    bool audible[GeneralMidi::CHANNELS];
    MidiEngine *engine;
    MidiPlayerState state;
    /// The second where it plays from when it does not play
    double start;

    MidiPlayer(const MidiPlayer &other);
    MidiPlayer &operator=(const MidiPlayer &other);

  public:
    MidiPlayer(const MidiSequence &inSequence, MidiOutput &output);
    ~MidiPlayer();

    /**
    Changes where the music is heard, and goes on there from the same position
    */
    void setOutput(MidiOutput &output);

    /**
    The seconds of the sequence, from 0 to its last event
    */
    double getDuration() const;

    MidiPlayerState getState() const;

    /**
    The second that is heard now
    */
    double getPosition() const;

    /**
    Plays from the position, or from the start when it is the end. False when
    nothing plays it.
    */
    bool play();

    void pause();

    /**
    Stops at the start
    */
    void stop();

    /**
    Goes to a second of the sequence, and goes on from there when it plays
    */
    void seek(double seconds);

    /**
    Stops when the sequence ended, or the engine did: to be called while it
    plays, once in a frame of what shows it
    */
    void update();

    void dispose();

    /**
    The volume set to a channel, from 0 to 127, or OF_THE_SEQUENCE
    */
    int getVolume(int channel) const;

    void setVolume(int channel, int volume);

    /**
    The pan set to a channel, from 0 (left) to 127 (right), or
    OF_THE_SEQUENCE
    */
    int getPan(int channel) const;

    void setPan(int channel, int pan);

    void setAudible(int channel, bool inAudible);

    bool isAudible(int channel) const;
};

inline double MidiPlayer::getDuration() const
{
    return duration;
}

inline MidiPlayerState MidiPlayer::getState() const
{
    return state;
}

#endif
