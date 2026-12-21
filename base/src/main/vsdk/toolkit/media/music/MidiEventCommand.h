#ifndef __VSDK_MIDI_EVENT_COMMAND__
#define __VSDK_MIDI_EVENT_COMMAND__

/**
What a `MidiEvent` is: the command of a message of a channel, which is in the
high four bits of its status byte, or the whole status byte of the other events.

C++ port of Java's `vsdk.toolkit.media.music.MidiEventCommand`.
C++ port note: the Java enum fields and methods are the members of
`MidiEventCommandUtil` (the convention of the C++ port for Java enums).
*/
enum class MidiEventCommand
{
    /// A key is released
    NOTE_OFF,
    /// A key is pressed, or released when its velocity is 0
    NOTE_ON,
    /// A pressed key is pressed harder or softer
    KEY_PRESSURE,
    /// A `MidiEventController` takes a value
    CONTROL_CHANGE,
    /// The channel takes an instrument
    PROGRAM_CHANGE,
    /// All the pressed keys of the channel are pressed harder or softer
    CHANNEL_PRESSURE,
    /// The wheel that bends the pitch moves
    PITCH_BEND,
    /// A message of a maker of instruments, whose data are its bytes
    SYSTEM_EXCLUSIVE,
    /// What follows a system exclusive message
    SYSTEM_EXCLUSIVE_REST,
    /// An event only of files, with its `MidiEventMetaType` and its bytes
    META,
    /// The status bytes that no event of a file has
    UNKNOWN
};

class MidiEventCommandUtil
{
  private:
    MidiEventCommandUtil();

  public:
    /// The number of constants, as the length of Java's `values()`
    static constexpr int COUNT = 11;

    /**
    The status byte, with the channel 0 in the messages of a channel
    */
    static int getStatus(MidiEventCommand command);

    /**
    How many data numbers follow the status of a message of a channel; 0 for the
    other events, whose length is in the file
    */
    static int getNumberCount(MidiEventCommand command);

    /**
    Whether it is a message of a channel
    */
    static bool isOfChannel(MidiEventCommand command);

    /**
    The command of a status byte, whatever its channel is, or UNKNOWN
    */
    static MidiEventCommand ofStatus(int status);
};

#endif
