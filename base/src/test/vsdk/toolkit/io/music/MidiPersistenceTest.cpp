#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

/**
The tests of MidiPersistence, with their helpers.
*/
class MidiPersistenceTest : public ::testing::Test
{
  protected:
    static java::ArrayList<unsigned char> bytesOf(const unsigned char *data, int length);

    static MidiSequence *read(const java::ArrayList<unsigned char> &bytes);
};

java::ArrayList<unsigned char> MidiPersistenceTest::bytesOf(const unsigned char *data, int length)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < length; i++)
    {
        bytes.add(data[i]);
    }
    return bytes;
}

MidiSequence *MidiPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    MidiSequence *sequence = nullptr;
    try
    {
        sequence = MidiPersistence::importMidi(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &)
    {
        delete in;
        throw;
    }
    delete in;
    return sequence;
}

TEST_F(MidiPersistenceTest, WritesAndReadsTheTracks)
{
    // Arrange
    java::ArrayList<MidiTrack> tracks;
    MidiTrack first;
    first.addEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, 2, 0x3C, 0x64));
    first.addEvent(MidiEvent::ofMeta(300, MidiEventMetaType::END_OF_TRACK, java::ArrayList<int>()));
    MidiTrack second;
    second.addEvent(MidiEvent::ofMeta(0, MidiEventMetaType::END_OF_TRACK, java::ArrayList<int>()));
    tracks.add(first);
    tracks.add(second);
    const MidiSequence sequence(MidiSequence::SIMULTANEOUS_TRACKS, 96, tracks);
    java::ByteArrayOutputStream bytes;
    FilePersistenceElement *out = new FilePersistenceElement(&bytes);

    // Action
    MidiPersistence::exportMidi(sequence, *out);
    delete out;
    const java::ArrayList<unsigned char> written = bytesOf(bytes.toByteArray(), bytes.size());
    MidiSequence *read_ = read(written);

    // Assert: the header and two chunks, and the same sequence back
    ASSERT_EQ(14 + 8 + 9 + 8 + 4, static_cast<int>(written.size()));
    EXPECT_EQ('M', written.get(0));
    EXPECT_EQ('d', written.get(3));
    EXPECT_EQ(1, written.get(9));
    EXPECT_EQ(2, written.get(11));
    EXPECT_EQ(96, written.get(13));
    ASSERT_NE(nullptr, read_);
    EXPECT_EQ(MidiSequence::SIMULTANEOUS_TRACKS, read_->getFormat());
    EXPECT_EQ(96, read_->getDivision());
    ASSERT_EQ(2, read_->getTrackCount());
    ASSERT_EQ(2, read_->getTrack(0).getEventCount());
    EXPECT_EQ(2, read_->getTrack(0).getEvent(0).getChannel());
    EXPECT_EQ(0x64, read_->getTrack(0).getEvent(0).getData(1));
    EXPECT_EQ(300, read_->getTrack(0).getLastTick());
    EXPECT_EQ(1, read_->getTrack(1).getEventCount());
    delete read_;
}

TEST_F(MidiPersistenceTest, SkipsALongerHeaderAndTheChunksOfOtherTypes)
{
    // Arrange: a header of 8 bytes, a chunk of another type, and a track
    const unsigned char data[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 8, 0, 0, 0, 1, 0, 70, 0xAA, 0xBB,
                                   'X', 'Y', 'Z', 'W', 0, 0, 0, 2, 1, 2,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 4, 0x00, 0xFF, 0x2F, 0x00 };

    // Action
    MidiSequence *sequence = read(bytesOf(data, sizeof(data)));

    // Assert
    ASSERT_NE(nullptr, sequence);
    EXPECT_EQ(MidiSequence::ONE_TRACK, sequence->getFormat());
    EXPECT_EQ(70, sequence->getDivision());
    ASSERT_EQ(1, sequence->getTrackCount());
    EXPECT_TRUE(sequence->getTrack(0).getEvent(0).getCommand() == MidiEventCommand::META);
    delete sequence;
}

TEST_F(MidiPersistenceTest, ReadsTheRunningStatusTheMetaEventsAndTheExclusiveOnes)
{
    // Arrange: a name, a tempo, an exclusive message, two notes with one status, a program and the end
    const unsigned char data[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96,
                                   'M', 'T', 'r', 'k', 0, 0, 0, 34,
                                   0, 0xFF, 0x03, 2, 'H', 'i', 0, 0xFF, 0x51, 3, 0x07, 0xA1, 0x20,
                                   0, 0xF0, 2, 0x43, 0xF7, 0, 0x91, 60, 100, 0x60, 60, 0,
                                   0, 0xC1, 30, 0, 0xFF, 0x2F, 0, 9, 9 };

    // Action
    MidiSequence *sequence = read(bytesOf(data, sizeof(data)));

    // Assert
    ASSERT_NE(nullptr, sequence);
    const MidiTrack &track = sequence->getTrack(0);
    ASSERT_EQ(7, track.getEventCount());
    EXPECT_STREQ("Hi", track.getName().c_str());
    EXPECT_EQ(500000, track.getEvent(1).getTempo());
    EXPECT_TRUE(track.getEvent(2).getCommand() == MidiEventCommand::SYSTEM_EXCLUSIVE);
    EXPECT_EQ(2, track.getEvent(2).getDataCount());
    EXPECT_TRUE(track.getEvent(3).isKeyPress());
    EXPECT_TRUE(track.getEvent(4).isKeyRelease());
    EXPECT_EQ(96, track.getEvent(4).getTick());
    EXPECT_EQ(1, track.getEvent(5).getDataCount());
    EXPECT_STREQ("channel 2: program 30 Distortion Guitar", track.getEvent(5).describe().c_str());
    delete sequence;
}

TEST_F(MidiPersistenceTest, RejectsWhatIsNotAMidiFileAndATrackPastTheEnd)
{
    // Arrange
    const unsigned char mus[] = { 'M', 'U', 'S', 0x1A, 0, 0, 16, 0, 1, 0, 0, 0, 0, 0, 0x60, 0 };
    const unsigned char cut[] = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 70,
                                  'M', 'T', 'r', 'k', 0, 0, 0, 9, 0x00, 0xFF, 0x2F, 0x00 };

    // Action and assert
    EXPECT_THROW(read(bytesOf(mus, sizeof(mus))), java::IOException);
    EXPECT_THROW(read(bytesOf(cut, sizeof(cut))), java::IOException);
}
