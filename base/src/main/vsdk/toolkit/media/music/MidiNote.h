#ifndef __VSDK_MIDI_NOTE__
#define __VSDK_MIDI_NOTE__

#include "java/util/ArrayList.txx"

class MidiEvent;
class MidiTrack;

/**
A note of a `MidiTrack`: a key of a channel from the event that presses it to
the one that releases it, presses it again or silences its channel, or to the
end of the track

C++ port of Java's `vsdk.toolkit.media.music.MidiNote`.
*/
class MidiNote
{
  private:
    int channel;
    int key;
    int velocity;
    int startTick;
    int endTick;
    int eventIndex;

    static void release(int *pressedBy, int at, java::ArrayList<int> &endTicks, int tick);

    static bool silencesItsChannel(const MidiEvent &event);

  public:
    // Only used by ArrayList
    MidiNote();

    MidiNote(int inChannel, int inKey, int inVelocity, int inStartTick, int inEndTick, int inEventIndex);

    /**
    The notes of a track, in the order in which they start
    */
    static java::ArrayList<MidiNote> notesOf(const MidiTrack &track);

    int getChannel() const;

    int getKey() const;

    int getVelocity() const;

    int getStartTick() const;

    int getEndTick() const;

    /**
    The index in its track of the event that presses the key
    */
    int getEventIndex() const;
};

inline int MidiNote::getChannel() const
{
    return channel;
}

inline int MidiNote::getKey() const
{
    return key;
}

inline int MidiNote::getVelocity() const
{
    return velocity;
}

inline int MidiNote::getStartTick() const
{
    return startTick;
}

inline int MidiNote::getEndTick() const
{
    return endTick;
}

inline int MidiNote::getEventIndex() const
{
    return eventIndex;
}

#endif
