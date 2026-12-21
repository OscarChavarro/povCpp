#include <gtest/gtest.h>

#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

static DoomSoundLump *read(const java::ArrayList<unsigned char> &bytes, const char *name)
{
    const int length = static_cast<int>(bytes.size());
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), length);
    DoomSoundLump *lump = DoomSoundLumpPersistence::importSoundLump(*in, length, name);
    delete in;
    return lump;
}

/**
The sound lumps of Doom of both kinds, as samples with the words of a player.
*/
TEST(DoomSoundLumpPersistenceTest, readsADigitizedSoundWithItsOwnSamples)
{
    java::ArrayList<unsigned char> bytes = SoundTestBytes::of({3, 0, 0x11, 0x2B, 100, 0, 0, 0});
    for (int i = 0; i < 100; i++)
    {
        bytes.add(0);
    }

    const DoomSoundLump *lump = read(bytes, "DSPISTOL");

    ASSERT_NE(nullptr, lump);
    EXPECT_STREQ("DSPISTOL", lump->getName().c_str());
    EXPECT_STREQ("11025 Hz, 8 bits, mono", lump->getDescription().c_str());
    EXPECT_STREQ("DSPISTOL  11025 Hz, 8 bits, mono", lump->describe().c_str());
    EXPECT_EQ(68, lump->getSound().getFrameCount());
    delete lump;
}

TEST(DoomSoundLumpPersistenceTest, readsASoundOfThePcSpeakerAsSquareWaves)
{
    const DoomSoundLump *lump = read(SoundTestBytes::of({0, 0, 2, 0, 1, 1}), "DPPISTOL");

    ASSERT_NE(nullptr, lump);
    EXPECT_STREQ("PC speaker, 2 tones", lump->getDescription().c_str());
    EXPECT_EQ(+DoomSoundLumpPersistence::PC_SPEAKER_SAMPLE_RATE, lump->getSound().getSampleRate());
    EXPECT_EQ(2 * 308, lump->getSound().getFrameCount());
    delete lump;
}

TEST(DoomSoundLumpPersistenceTest, givesNothingForALumpThatDmxDoesNotPlay)
{
    EXPECT_EQ(nullptr, read(SoundTestBytes::of({0, 0, 2, 0, 1, 1}), "DSPISTOL"));
    EXPECT_EQ(nullptr, read(SoundTestBytes::of({3, 0, 2, 0, 1, 1}), "DPPISTOL"));
}
