#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/MonitoredPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/music/MidiPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusHeader.h"
#include "vsdk/toolkit/io/music/doom/MusPersistence.h"
#include "vsdk/toolkit/io/music/doom/MusScore.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiSequence.h"
#include "vsdk/toolkit/media/music/MidiTrack.h"

namespace
{

/// The texts of the labels of a reader, with their names
class LabelTexts : public PersistenceEventSink
{
  public:
    java::ArrayList<java::String> texts;

    void accept(const PersistenceEvent &event) override
    {
        if (event.operation == PERSISTENCE_OP_LABEL_END && event.hasValue)
        {
            texts.add(event.labelName + ": " + event.value);
        }
    }
};

} // namespace

/**
The tests of MusPersistence, with their helpers.
*/
class MusPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A MUS lump: the header (the score starts at 16) and the events
    */
    static java::ArrayList<unsigned char> musOf(const unsigned char *events, int length);

    static MidiSequence *read(MusPersistence &reader, const java::ArrayList<unsigned char> &bytes);

    static void expectTrack(const MidiSequence &sequence, const unsigned char *expected, int length);
};

java::ArrayList<unsigned char> MusPersistenceTest::musOf(const unsigned char *events, int length)
{
    const unsigned char header[] = { 'M', 'U', 'S', 0x1A, static_cast<unsigned char>(length), 0, 16, 0, 1, 0, 0, 0,
                                     0, 0, 0, 0 };
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < static_cast<int>(sizeof(header)); i++)
    {
        bytes.add(header[i]);
    }
    for (int i = 0; i < length; i++)
    {
        bytes.add(events[i]);
    }
    return bytes;
}

MidiSequence *MusPersistenceTest::read(MusPersistence &reader, const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    MidiSequence *sequence = reader.importMus(*in, static_cast<int>(bytes.size()));
    delete in;
    return sequence;
}

void MusPersistenceTest::expectTrack(const MidiSequence &sequence, const unsigned char *expected, int length)
{
    // The track as the bytes of its chunk in a MIDI file: after the header and the one of the chunk
    const int start = 22;
    java::ByteArrayOutputStream bytes;
    ASSERT_EQ(1, sequence.getTrackCount());
    FilePersistenceElement *out = new FilePersistenceElement(&bytes);
    MidiPersistence::exportMidi(sequence, *out);
    delete out;
    ASSERT_EQ(start + length, bytes.size());
    const unsigned char *file = bytes.toByteArray();
    for (int i = 0; i < length; i++)
    {
        EXPECT_EQ(expected[i], file[start + i]) << "byte " << i;
    }
}

TEST_F(MusPersistenceTest, ConvertsTheEventsAndTheDelays)
{
    // Arrange: a key pressed with a velocity, the key released and 128 ticks, and the end of the score
    const unsigned char events[] = { 0x10, 0x80 | 60, 100, 0x80, 60, 0x81, 0x00, 0x60 };
    MusPersistence reader;

    // Action
    MidiSequence *sequence = read(reader, musOf(events, sizeof(events)));

    // Assert: all the notes off at the first use of the channel, then the events, the delay and the end
    ASSERT_NE(nullptr, sequence);
    EXPECT_EQ(MidiSequence::ONE_TRACK, sequence->getFormat());
    EXPECT_EQ(MusPersistence::DIVISION, sequence->getDivision());
    const unsigned char expected[] = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0x90, 60, 100, 0x00, 0x80, 60, 0x00,
                                       0x81, 0x00, 0xFF, 0x2F, 0x00 };
    expectTrack(*sequence, expected, sizeof(expected));
    delete sequence;
}

TEST_F(MusPersistenceTest, KeepsTheVelocitiesFromOneScoreToTheNext)
{
    // Arrange: a score that gives a velocity, and one that does not
    const unsigned char loud[] = { 0x10, 0x80 | 60, 100, 0x60 };
    const unsigned char plain[] = { 0x10, 62, 0x60 };
    MusPersistence reader;
    MusPersistence fresh;

    // Action
    MidiSequence *first = read(reader, musOf(loud, sizeof(loud)));
    MidiSequence *second = read(reader, musOf(plain, sizeof(plain)));
    MidiSequence *alone = read(fresh, musOf(plain, sizeof(plain)));

    // Assert: the second score has the velocity of the first; a new reader starts at 127
    ASSERT_NE(nullptr, first);
    ASSERT_NE(nullptr, second);
    ASSERT_NE(nullptr, alone);
    EXPECT_EQ(100, second->getTrack(0).getEvent(1).getData(1));
    EXPECT_EQ(127, alone->getTrack(0).getEvent(1).getData(1));
    delete first;
    delete second;
    delete alone;
}

TEST_F(MusPersistenceTest, RejectsAScoreWithoutItsEndOrWithAnUnknownEvent)
{
    // Arrange
    const unsigned char unfinished[] = { 0x10, 60 };
    const unsigned char unknown[] = { 0x50, 0x60 };
    MusPersistence reader;

    // Action and assert
    EXPECT_EQ(nullptr, read(reader, musOf(unfinished, sizeof(unfinished))));
    EXPECT_EQ(nullptr, read(reader, musOf(unknown, sizeof(unknown))));
}

TEST_F(MusPersistenceTest, RejectsACutHeaderAndAScoreThatStartsAtTheEnd)
{
    // Arrange
    const unsigned char events[] = { 0x90, 60, 0x05, 0x60 };
    const java::ArrayList<unsigned char> whole = musOf(events, sizeof(events));
    java::ArrayList<unsigned char> cut;
    for (int i = 0; i < 10; i++)
    {
        cut.add(whole.get(i));
    }
    java::ArrayList<unsigned char> late = whole;
    late.set(6, static_cast<unsigned char>(whole.size()));
    MusPersistence reader;

    // Action
    MidiSequence *fromWhole = read(reader, whole);

    // Assert: the whole score is read, with the delay of 5 before the end
    ASSERT_NE(nullptr, fromWhole);
    const unsigned char expected[] = { 0x00, 0xB0, 0x7B, 0x00, 0x00, 0x90, 60, 127, 0x05, 0xFF, 0x2F, 0x00 };
    expectTrack(*fromWhole, expected, sizeof(expected));
    delete fromWhole;
    EXPECT_EQ(nullptr, read(reader, cut));
    EXPECT_EQ(nullptr, read(reader, late));
}

TEST_F(MusPersistenceTest, ReadsTheHeaderAndFindsTheEventsOfTheLump)
{
    // Arrange: two instruments, and two keys of two channels with a program before
    const unsigned char data[] = { 'M', 'U', 'S', 0x1A, 11, 0, 20, 0, 2, 0, 1, 0, 2, 0, 0, 0, 30, 0, 135, 0,
                                   0x40, 0, 30, 0x10, 40, 0x9F, 35, 0x05, 0x81, 40, 0x03, 0x60 };
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(data, static_cast<int>(sizeof(data)));
    MusPersistence reader;

    // Action
    MusScore *score = reader.importScore(*in, static_cast<int>(sizeof(data)));
    delete in;

    // Assert: the conversion adds an event at the first use of the channels 0 and 1
    ASSERT_NE(nullptr, score);
    EXPECT_EQ(11, score->getHeader().getScoreLength());
    EXPECT_EQ(20, score->getHeader().getScoreStart());
    EXPECT_EQ(2, score->getHeader().getPrimaryChannels());
    EXPECT_EQ(1, score->getHeader().getSecondaryChannels());
    EXPECT_EQ(2, score->getHeader().getInstrumentCount());
    EXPECT_EQ(135, score->getHeader().getInstrument(1));
    const MidiTrack &track = score->getSequence().getTrack(0);
    EXPECT_EQ(5, score->getEventCount());
    EXPECT_EQ(7, track.getEventCount());
    EXPECT_EQ(1, score->getMidiEventOf(0));
    EXPECT_TRUE(track.getEvent(1).getCommand() == MidiEventCommand::PROGRAM_CHANGE);
    EXPECT_EQ(3, score->getMidiEventOf(2));
    EXPECT_EQ(9, track.getEvent(3).getChannel());
    EXPECT_EQ(5, score->getMidiEventOf(3));
    EXPECT_EQ(5, track.getEvent(5).getTick());
    EXPECT_EQ(8, track.getEvent(6).getTick());
    EXPECT_EQ(4, score->findEventOf(6));
    EXPECT_EQ(-1, score->findEventOf(0));
    EXPECT_EQ(-1, score->findEventOf(4));
    delete score;
}

TEST_F(MusPersistenceTest, LabelsEachEventWithWhatItIs)
{
    // Arrange
    const unsigned char events[] = { 0x90, 0x80 | 52, 100, 0x81, 0x00, 0x60 };
    const java::ArrayList<unsigned char> bytes = musOf(events, sizeof(events));
    LabelTexts labels;
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    MonitoredPersistenceElement *monitor = new MonitoredPersistenceElement(in, &labels);
    MusPersistence reader;

    // Action
    MidiSequence *sequence = reader.importMus(*monitor, static_cast<int>(bytes.size()));
    delete sequence;
    delete monitor;
    delete in;

    // Assert
    ASSERT_EQ(2, labels.texts.size());
    EXPECT_STREQ("event: channel 1: note on E3, velocity 100, then 128 ticks", labels.texts.get(0).c_str());
    EXPECT_STREQ("event: end of track", labels.texts.get(1).c_str());
}

TEST_F(MusPersistenceTest, ConvertsTheMusicOfDoom)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    MusPersistence reader;
    int converted = 0;
    int music = 0;

    // Action: every lump of music (D_*)
    for (int i = 0; i < directory.getLumpCount(); i++)
    {
        const WadLump &lump = directory.getLump(i);
        if (!lump.getName().startsWith("D_"))
        {
            continue;
        }
        music++;
        in->seek(lump.getPosition());
        MidiSequence *sequence = reader.importMus(*in, lump.getSize());
        if (sequence != nullptr && sequence->getTrackCount() == 1 && sequence->getTrack(0).getEventCount() > 1)
        {
            converted++;
        }
        delete sequence;
    }
    in->close();
    delete in;

    // Assert
    EXPECT_GT(music, 0);
    EXPECT_EQ(music, converted);
}
