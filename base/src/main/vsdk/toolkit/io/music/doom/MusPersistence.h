#ifndef __VSDK_MUS_PERSISTENCE__
#define __VSDK_MUS_PERSISTENCE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

class MidiEvent;
class MidiSequence;
class MusHeader;
class MusScore;
class PersistenceElement;
class PersistenceLabel;

/**
Reads the music lumps of the WAD files of the Doom engine (D_*, in the MUS
format of the DMX sound library), and gives them as MIDI: whatever uses the
music knows only the events of `MidiSequence`.

A lump has a header (`MusHeader`) and a score: events of 16 channels, the last
one for the percussion. Each event is a descriptor byte (whether it is the
last one at its time, its kind and its channel), its data, and after the last
one of a time the ticks to the next ones, 140 in a second. Each event is read
inside a label named event whose text is the MIDI event that it becomes.

The events are converted as the mus2mid of Chocolate Doom does: 70 ticks per
quarter note, the MUS channels on the first free MIDI channels (but the
percussion on channel 9), an "all notes off" at the first use of a channel,
and the controller values over 127 made 127. As that converter, a reader keeps
the last velocity of each MIDI channel from one score to the next: the
velocities of a score that does not give them are the ones of the scores read
before.

C++ port of Java's `vsdk.toolkit.io.music.doom.MusPersistence`.
*/
class MusPersistence
{
  public:
    static constexpr int HEADER_SIZE = 16;
    static constexpr int CHANNELS = 16;
    static constexpr int DIVISION = 70;
    static constexpr int MUS_PERCUSSION = 15;

  private:
    // The parts of the descriptor of an event
    static constexpr int LAST_OF_ITS_TIME = 0x80;
    static constexpr int KIND_MASK = 0x70;
    static constexpr int CHANNEL_MASK = 0x0F;
    // The kinds of events of MUS
    static constexpr int RELEASE_KEY = 0x00;
    static constexpr int PRESS_KEY = 0x10;
    static constexpr int PITCH_WHEEL = 0x20;
    static constexpr int SYSTEM_EVENT = 0x30;
    static constexpr int CHANGE_CONTROLLER = 0x40;
    static constexpr int SCORE_END = 0x60;
    /// The bit of a key that says that its velocity follows, and of a delay that has more bytes
    static constexpr int MORE = 0x80;
    // The controllers of MUS: the first one is the program, the next ones have a value, and the last ones do not
    static constexpr int PROGRAM_CONTROLLER = 0;
    static constexpr int LAST_VALUE_CONTROLLER = 9;
    static constexpr int FIRST_SYSTEM_CONTROLLER = 10;
    static constexpr int LAST_SYSTEM_CONTROLLER = 14;
    // The MIDI controllers of the MUS ones
    static constexpr int CONTROLLERS[] = {0x00, 0x20, 0x01, 0x07, 0x0A, 0x0B, 0x5B, 0x5D,
                                          0x40, 0x43, 0x78, 0x7B, 0x7E, 0x7F, 0x79};
    /// The wheel of MIDI moves 64 for each step of the one of MUS
    static constexpr int WHEEL_STEP = 64;

    static constexpr const char *HEADER_TYPE = "vsdk.toolkit.io.music.doom.MusHeader";
    static constexpr const char *INSTRUMENTS_TYPE = "int[]";
    static constexpr const char *TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";
    static constexpr const char *EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

    /// The last velocity of each MIDI channel
    int velocities[CHANNELS];

    /**
    The conversion of one score: the bytes that remain in its lump, its MIDI
    channels, and the track made
    */
    class Conversion
    {
      private:
        int midiChannels[CHANNELS];

        /**
        The channel after the highest one given, but the percussion one
        */
        int allocateMidiChannel() const;

      public:
        int remaining;
        MidiTrack track;
        java::ArrayList<int> eventIndexes;
        int tick;
        /// The ticks after the last event read
        int delay;
        bool ended;
        bool valid;

        explicit Conversion(int inRemaining);

        /**
        Whether the lump has the next bytes of the score, which are then taken; without them it is not valid
        */
        bool take(int bytes);

        /**
        The first time that a channel is used, all its notes go off (the "D_DDTBLU disease")
        */
        int getMidiChannel(int musChannel);

        /**
        The event of the lump read now becomes an event of the track
        */
        void addEvent(const MidiEvent &event);

        /**
        Adds a message of a channel
        */
        void addMessage(MidiEventCommand command, int channel, int first, int second);
    };

    /**
    Throws java::IOException when the status of an operation of the element is a failure, as the Java element does
    */
    static void check(int status);
    static int readUInt8(PersistenceElement &in);
    static int readUInt16LE(PersistenceElement &in);

    static MusHeader importHeader(PersistenceElement &in, int length);
    static java::ArrayList<int> importInstruments(PersistenceElement &in, int count);

    /**
    The events of the score, up to its end or to one that is not valid
    */
    void importTrack(PersistenceElement &in, Conversion &conversion);

    /**
    The label of an event says what the event is and what time goes after it; an element that ignores the labels needs
    no text
    */
    static void describe(PersistenceLabel *label, const Conversion &conversion);

    /**
    The next event, with the delay after it when it is the last one of its time
    */
    void importEvent(PersistenceElement &in, Conversion &conversion);

    /**
    What is inside the label of the event
    */
    void importEventFields(PersistenceElement &in, PersistenceLabel *label, Conversion &conversion);

    static void addSystemMessage(Conversion &conversion, int channel, int controller);
    static void addControllerMessage(Conversion &conversion, int channel, int controller, int value);
    static void skipTheRest(PersistenceElement &in, int count);

  public:
    MusPersistence();

    /**
    The music of a lump, owned by the caller, or null when it is not valid MUS data. Throws java::IOException
    when the lump can not be read.
    */
    MidiSequence *importMus(PersistenceElement &in, int length);

    /**
    The music of a lump with its header, owned by the caller, or null when it is not valid MUS data:
    the bytes after what was read of it are then skipped. Throws java::IOException when
    the lump can not be read.
    */
    MusScore *importScore(PersistenceElement &in, int length);
};

#endif
