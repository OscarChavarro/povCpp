#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/AudioCompressedPersistence.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"
#include "vsdk/toolkit/media/sound/AudioDecoder.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
A decoder of Ogg Vorbis that always gives two samples
*/
class FakeAudioDecoder : public AudioDecoder
{
  public:
    bool accepts(int compressionFormat) const override
    {
        return compressionFormat == AudioCompressed::COMPRESSION_OGG_VORBIS;
    }

    PcmSound *decode(const AudioCompressed &) override
    {
        return new PcmSound(8000, 1, 8, SoundTestBytes::zeros(2));
    }
};

/**
The format of a compressed sound, and how a decoder is asked for its samples.
*/
TEST(AudioCompressedTest, tellsTheFormatFromTheFirstBytes)
{
    EXPECT_EQ(+AudioCompressed::COMPRESSION_OGG_VORBIS,
              AudioCompressed::formatOf(SoundTestBytes::of({'O', 'g', 'g', 'S', 0, 2})));
    EXPECT_EQ(+AudioCompressed::COMPRESSION_MP3, AudioCompressed::formatOf(SoundTestBytes::of({'I', 'D', '3', 4})));
    EXPECT_EQ(+AudioCompressed::COMPRESSION_MP3, AudioCompressed::formatOf(SoundTestBytes::of({0xFF, 0xFB})));
    EXPECT_EQ(+AudioCompressed::COMPRESSION_UNKNOWN, AudioCompressed::formatOf(SoundTestBytes::of({0xFF, 0xD8})));
    EXPECT_EQ(+AudioCompressed::COMPRESSION_UNKNOWN,
              AudioCompressed::formatOf(SoundTestBytes::of({'R', 'I', 'F', 'F'})));
    EXPECT_EQ(+AudioCompressed::COMPRESSION_UNKNOWN, AudioCompressed::formatOf(SoundTestBytes::zeros(0)));
}

TEST(AudioCompressedTest, isReadWholeAndDecodedByADecoderOfItsFormat)
{
    const java::ArrayList<unsigned char> ogg = SoundTestBytes::of({'O', 'g', 'g', 'S', 0, 2});
    FakeAudioDecoder decoder;
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&ogg.get(0), static_cast<int>(ogg.size()));

    const AudioCompressed *audio = AudioCompressedPersistence::importAudio(*in, static_cast<int>(ogg.size()));
    const PcmSound *sound = audio->decompress(decoder);

    EXPECT_EQ(ogg.size(), audio->getData().size());
    EXPECT_EQ(2, audio->getData().get(5));
    EXPECT_EQ(0, audio->getFrameCount());
    EXPECT_EQ(0.0, audio->getDuration());
    EXPECT_EQ(2, sound->getFrameCount());
    delete sound;
    delete audio;
    delete in;
}

TEST(AudioCompressedTest, isRejectedWhenNobodyKnowsItsFormat)
{
    const java::ArrayList<unsigned char> wave = SoundTestBytes::of({'R', 'I', 'F', 'F'});
    const AudioCompressed mp3(AudioCompressed::COMPRESSION_MP3, 44100, 2, 88200, SoundTestBytes::zeros(4));
    FakeAudioDecoder decoder;
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&wave.get(0), 4);

    EXPECT_EQ(2.0, mp3.getDuration());
    EXPECT_THROW(mp3.decompress(decoder), java::IOException);
    EXPECT_THROW(AudioCompressedPersistence::importAudio(*in, 4), java::IOException);
    EXPECT_THROW(AudioCompressedPersistence::importAudio(*in, 4), java::IOException);
    EXPECT_THROW(AudioCompressedPersistence::importAudio(*in, -1), java::IOException);
    delete in;
}
