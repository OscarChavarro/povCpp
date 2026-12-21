#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"

/**
The tests of DmxPcSpeakerPersistence, with their helpers.
*/
class DmxPcSpeakerPersistenceTest : public ::testing::Test
{
  protected:
    /**
    A PC speaker lump of a format and a declared number of tones, with tones tones (the tone i is i + 1)
    */
    static java::ArrayList<unsigned char> lumpOf(int format, int declared, int tones);

    static PcSpeakerSound *read(const java::ArrayList<unsigned char> &bytes);
};

java::ArrayList<unsigned char> DmxPcSpeakerPersistenceTest::lumpOf(int format, int declared, int tones)
{
    java::ArrayList<unsigned char> bytes;
    bytes.add(static_cast<unsigned char>(format));
    bytes.add(0);
    bytes.add(static_cast<unsigned char>(declared & 0xFF));
    bytes.add(static_cast<unsigned char>(declared >> 8));
    for (int i = 0; i < tones; i++)
    {
        bytes.add(static_cast<unsigned char>(i + 1));
    }
    return bytes;
}

PcSpeakerSound *DmxPcSpeakerPersistenceTest::read(const java::ArrayList<unsigned char> &bytes)
{
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));
    PcSpeakerSound *sound = DmxPcSpeakerPersistence::importSound(*in, static_cast<int>(bytes.size()));
    delete in;
    return sound;
}

TEST_F(DmxPcSpeakerPersistenceTest, ReadsTheDeclaredTones)
{
    // Arrange: 3 tones declared, 5 in the lump
    const java::ArrayList<unsigned char> bytes = lumpOf(0, 3, 5);

    // Action
    PcSpeakerSound *sound = read(bytes);

    // Assert
    ASSERT_NE(nullptr, sound);
    ASSERT_EQ(3, sound->getLength());
    EXPECT_EQ(1, sound->getTone(0));
    EXPECT_EQ(3, sound->getTone(2));
    delete sound;
}

TEST_F(DmxPcSpeakerPersistenceTest, DoesNotReadWhatDmxDoesNotPlay)
{
    // Arrange: a digitized sound, and more tones declared than the lump has
    const java::ArrayList<unsigned char> digitized = lumpOf(3, 3, 5);
    const java::ArrayList<unsigned char> cut = lumpOf(0, 6, 5);

    // Action
    PcSpeakerSound *fromDigitized = read(digitized);
    PcSpeakerSound *fromCut = read(cut);

    // Assert
    EXPECT_EQ(nullptr, fromDigitized);
    EXPECT_EQ(nullptr, fromCut);
}
