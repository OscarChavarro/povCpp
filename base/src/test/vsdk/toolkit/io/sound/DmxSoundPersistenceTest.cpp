#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DmxSoundPersistence, with their helpers.
*/
class DmxSoundPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A DMX lump of a format, a rate and a number of samples (the sample i is i), with extra bytes after them
    */
    static java::ArrayList<unsigned char> lumpOf(int format, int rate, int samples, int declared, int extra);

    static PcmSound *read(const java::ArrayList<unsigned char> &bytes);
};

java::ArrayList<unsigned char> DmxSoundPersistenceTest::lumpOf(int format, int rate, int samples, int declared,
                                                                int extra)
{
    java::ArrayList<unsigned char> bytes;
    bytes.add(static_cast<unsigned char>(format));
    bytes.add(0);
    bytes.add(static_cast<unsigned char>(rate & 0xFF));
    bytes.add(static_cast<unsigned char>(rate >> 8));
    for (int i = 0; i < 4; i++)
    {
        bytes.add(static_cast<unsigned char>((declared >> (8 * i)) & 0xFF));
    }
    for (int i = 0; i < samples + extra; i++)
    {
        bytes.add(static_cast<unsigned char>(i & 0xFF));
    }
    return bytes;
}

PcmSound *DmxSoundPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    PcmSound *sound = DmxSoundPersistence::importSound(*in, static_cast<int>(bytes.size()));
    delete in;
    return sound;
}

TEST_F(DmxSoundPersistenceTest, ReadsTheSamplesBetweenThePaddings)
{
    // Arrange
    const java::ArrayList<unsigned char> bytes = lumpOf(3, 11025, 100, 100, 4);

    // Action
    PcmSound *sound = read(bytes);

    // Assert: the 16 samples at each end are not played, nor the bytes after the samples
    ASSERT_NE(nullptr, sound);
    EXPECT_EQ(11025, sound->getSampleRate());
    EXPECT_EQ(1, sound->getChannels());
    EXPECT_EQ(8, sound->getBitsPerSample());
    ASSERT_EQ(68, sound->getFrameCount());
    EXPECT_EQ(16, sound->getData().get(0));
    EXPECT_EQ(83, sound->getData().get(67));
    delete sound;
}

TEST_F(DmxSoundPersistenceTest, DoesNotReadWhatDmxDoesNotPlay)
{
    // Arrange: another format, more samples than the lump has, too few samples, and the shortest sound played
    const java::ArrayList<unsigned char> speaker = lumpOf(0, 140, 100, 100, 0);
    const java::ArrayList<unsigned char> cut = lumpOf(3, 11025, 100, 101, 0);
    const java::ArrayList<unsigned char> shortest = lumpOf(3, 11025, 48, 48, 0);
    const java::ArrayList<unsigned char> played = lumpOf(3, 11025, 49, 49, 0);

    // Action
    PcmSound *fromSpeaker = read(speaker);
    PcmSound *fromCut = read(cut);
    PcmSound *fromShortest = read(shortest);
    PcmSound *fromPlayed = read(played);

    // Assert
    EXPECT_EQ(nullptr, fromSpeaker);
    EXPECT_EQ(nullptr, fromCut);
    EXPECT_EQ(nullptr, fromShortest);
    ASSERT_NE(nullptr, fromPlayed);
    EXPECT_EQ(17, fromPlayed->getFrameCount());
    delete fromPlayed;
}

TEST_F(DmxSoundPersistenceTest, ReadsTheSoundOfThePistolOfDoom)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &pistol = directory.getLump(directory.findLump("DSPISTOL"));
    in->seek(pistol.getPosition());

    // Action
    PcmSound *sound = DmxSoundPersistence::importSound(*in, pistol.getSize());
    in->close();
    delete in;

    // Assert: the header, then the samples but the paddings
    ASSERT_NE(nullptr, sound);
    EXPECT_EQ(11025, sound->getSampleRate());
    EXPECT_EQ(pistol.getSize() - DmxSoundPersistence::HEADER_SIZE - 2 * DmxSoundPersistence::PADDING,
              sound->getFrameCount());
    delete sound;
}
