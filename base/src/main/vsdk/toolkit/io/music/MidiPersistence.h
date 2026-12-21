#ifndef __VSDK_MIDI_PERSISTENCE__
#define __VSDK_MIDI_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

class MidiEvent;
class MidiSequence;
class MidiTrack;
class PersistenceElement;

/**
Reads and writes Standard MIDI Files: the MThd chunk (its length, format,
number of tracks and division, big endian) and the MTrk chunks, with their
events. The reader skips the chunks of other types, the bytes of a longer
header and what follows the end of a track, and takes the events that do not
repeat the status of the one before (running status); the writer always
writes it. Each event is read inside a label named event, whose text says
what it is.

C++ port of Java's `vsdk.toolkit.io.music.MidiPersistence`.
*/
class MidiPersistence
{
  public:
    static constexpr int HEADER_SIZE = 6;
    static constexpr int CHUNK_HEADER_SIZE = 8;

  private:
    static constexpr int CHUNK_TYPE_SIZE = 4;
    static constexpr int STATUS_BIT = 0x80;
    static constexpr const char *SEQUENCE_TYPE = "vsdk.toolkit.media.music.MidiSequence";
    static constexpr const char *TRACK_TYPE = "vsdk.toolkit.media.music.MidiTrack";
    static constexpr const char *EVENT_TYPE = "vsdk.toolkit.media.music.MidiEvent";

    /**
    The reading of the bytes of one MTrk chunk
    */
    class Chunk
    {
      public:
        PersistenceElement &source;
        long long remaining;
        int tick;
        /// The status of the last message of a channel, or 0
        int runningStatus;

        Chunk(PersistenceElement &inElement, long long size);

        int readByte();
    };

    MidiPersistence();

    /**
    Throws java::IOException when the status of an operation of the element is a failure, as the Java element does
    */
    static void check(int status);
    static int readUInt16BE(PersistenceElement &in);
    static long long readUInt32BE(PersistenceElement &in);
    static java::String readChunkType(PersistenceElement &in);
    static void skip(PersistenceElement &in, long long count);

    static MidiSequence *importChunks(PersistenceElement &in, int length);
    static MidiTrack importTrack(PersistenceElement &in, long long size);
    static void importEvents(Chunk &chunk, MidiTrack &track);
    static MidiEvent importEvent(Chunk &chunk);

    /**
    A number of variable length: 7 bits in each byte, from the high ones, the last one without its high bit
    */
    static int importNumber(Chunk &chunk);
    static java::ArrayList<int> importBytes(Chunk &chunk);

    static java::ArrayList<unsigned char> headerOf(const MidiSequence &sequence);
    static void putShort(java::ArrayList<unsigned char> &bytes, int value);
    static void writeChunk(PersistenceElement &out, const char *type, const java::ArrayList<unsigned char> &bytes);
    static java::ArrayList<unsigned char> bytesOf(const MidiTrack &track);
    static void putNumber(java::ArrayList<unsigned char> &bytes, int number);

  public:
    /**
    The music of a file of length bytes, owned by the caller. Throws java::IOException when it is not a Standard
    MIDI File, when a chunk goes past its end, or when it can not be read.
    */
    static MidiSequence *importMidi(PersistenceElement &in, int length);

    /**
    Writes the header and one MTrk chunk for each track. Throws java::IOException when it can not write.
    */
    static void exportMidi(const MidiSequence &sequence, PersistenceElement &out);
};

#endif
