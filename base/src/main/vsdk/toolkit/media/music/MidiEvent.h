#ifndef __VSDK_MIDI_EVENT__
#define __VSDK_MIDI_EVENT__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiEventController.h"
#include "vsdk/toolkit/media/music/MidiEventMetaType.h"

/**
One event of a MIDI track (Standard MIDI Files 1.0), at a tick counted from
the start of the track. It is one of:
- a message of a channel: its status has the command in the high four bits
  (`MidiEventCommand`) and the channel, from 0 to 15, in the low
  ones, and it has one or two data numbers, from 0 to 127;
- a system exclusive message (`SYSTEM_EXCLUSIVE`, or `SYSTEM_EXCLUSIVE_REST`
  for what follows it), whose data are its bytes;
- a meta event (`META`), only of files, with its type and its bytes: the
  tempo, the name of a track, its end...

It does not change once it is made. `GeneralMidi` gives the names of what its
numbers mean.

C++ port of Java's `vsdk.toolkit.media.music.MidiEvent`.
*/
class MidiEvent
{
  private:
    int tick;
    MidiEventCommand command;
    int channel;
    int metaNumber;
    java::ArrayList<int> data;

    MidiEvent(int inTick, MidiEventCommand inCommand, int inChannel, int inMetaNumber,
              const java::ArrayList<int> &inData);

    java::String describeMessage() const;

    java::String describeController() const;

  public:
    // Only used by ArrayList
    MidiEvent();

    /**
    A message of a channel with two data numbers; the second one is ignored
    for the commands that have only one
    */
    static MidiEvent ofChannel(int tick, MidiEventCommand command, int channel, int first, int second);

    /**
    A CONTROL_CHANGE
    */
    static MidiEvent ofController(int tick, int channel, MidiEventController controller, int value);

    static MidiEvent ofMeta(int tick, MidiEventMetaType type, const java::ArrayList<int> &bytes);

    /**
    A meta event with the number of its type in a file, which may be OTHER
    */
    static MidiEvent ofMetaNumber(int tick, int number, const java::ArrayList<int> &bytes);

    /**
    command is SYSTEM_EXCLUSIVE or SYSTEM_EXCLUSIVE_REST
    */
    static MidiEvent ofSystemExclusive(int tick, MidiEventCommand command, const java::ArrayList<int> &bytes);

    int getTick() const;

    /**
    The status byte, as the files have it
    */
    int getStatus() const;

    bool isOfChannel() const;

    MidiEventCommand getCommand() const;

    /**
    The channel, from 0 to 15, of a message of a channel; -1 for the others
    */
    int getChannel() const;

    /**
    The type of a meta event, or NONE
    */
    MidiEventMetaType getMetaType() const;

    /**
    The number of the type of a meta event in a file, or -1
    */
    int getMetaNumber() const;

    /**
    The controller that a CONTROL_CHANGE changes, or NONE
    */
    MidiEventController getController() const;

    int getDataCount() const;

    /**
    A data number, from 0: the key and the velocity of a note, the number and
    the value of a controller, the program...
    */
    int getData(int index) const;

    /**
    Whether a key is pressed: a NOTE_ON with the velocity 0 releases it
    */
    bool isKeyPress() const;

    bool isKeyRelease() const;

    /**
    The position of the wheel of a PITCH_BEND, from 0 to 16383
    */
    int getBend() const;

    /**
    The microseconds of a quarter note of a TEMPO
    */
    int getTempo() const;

    /**
    The bytes of a meta event as a text
    */
    java::String getText() const;

    /**
    What the event does, in words: `channel 2: note on E2, velocity 120`. The
    channel is counted from 1, as the lists of General MIDI do.
    */
    java::String describe() const;
};

inline int MidiEvent::getTick() const
{
    return tick;
}

inline MidiEventCommand MidiEvent::getCommand() const
{
    return command;
}

inline int MidiEvent::getChannel() const
{
    return channel;
}

inline int MidiEvent::getMetaNumber() const
{
    return metaNumber;
}

#endif
