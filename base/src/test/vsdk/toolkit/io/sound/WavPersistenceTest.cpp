#include <gtest/gtest.h>

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/media/sound/SoundTestBytes.h"

/**
The tests of WavPersistence, with their helpers.
*/
class WavPersistenceTest : public ::testing::Test
{
  protected:
    static java::ArrayList<unsigned char> bytesOf(java::ByteArrayOutputStream &stream);
    static java::ArrayList<unsigned char> exportSound(const PcmSound &sound);
    static void writeTag(FilePersistenceElement &out, const char *tag, int length = 4);

    /**
    A wave file with a format, a `fmt ` chunk of 18 bytes, a `LIST` chunk of 3 bytes and its padding, a `data`
    chunk of two bytes, and 4 bytes after the RIFF file
    */
    static java::ArrayList<unsigned char> waveWithOtherChunks(int format);

    /**
    The sound of the first length bytes of a file, and where the reader ends
    */
    static PcmSound *read(const java::ArrayList<unsigned char> &file, int length, long *position);
    static void expectTheSame(const PcmSound &expected);
};

java::ArrayList<unsigned char> WavPersistenceTest::bytesOf(java::ByteArrayOutputStream &stream)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < stream.size(); i++)
    {
        bytes.add(stream.toByteArray()[i]);
    }
    return bytes;
}

java::ArrayList<unsigned char> WavPersistenceTest::exportSound(const PcmSound &sound)
{
    java::ByteArrayOutputStream stream;
    FilePersistenceElement out(&stream);
    WavPersistence::exportWav(out, sound);
    return bytesOf(stream);
}

void WavPersistenceTest::writeTag(FilePersistenceElement &out, const char *tag, int length)
{
    out.writeBytes(reinterpret_cast<const unsigned char *>(tag), 0, length);
}

java::ArrayList<unsigned char> WavPersistenceTest::waveWithOtherChunks(int format)
{
    java::ByteArrayOutputStream stream;
    FilePersistenceElement out(&stream);
    writeTag(out, "RIFF");
    out.writeInt32LE(4 + 8 + 18 + 8 + 4 + 8 + 2);
    writeTag(out, "WAVE");
    writeTag(out, "fmt ");
    out.writeInt32LE(18);
    out.writeInt16LE(format);
    out.writeInt16LE(1);
    out.writeInt32LE(8000);
    out.writeInt32LE(8000);
    out.writeInt16LE(1);
    out.writeInt16LE(8);
    out.writeInt16LE(0);
    writeTag(out, "LIST");
    out.writeInt32LE(3);
    writeTag(out, "abc", 3);
    out.writeInt8(0);
    writeTag(out, "data");
    out.writeInt32LE(2);
    out.writeInt8(0x10);
    out.writeInt8(0xF0);
    writeTag(out, "junk");
    return bytesOf(stream);
}

PcmSound *WavPersistenceTest::read(const java::ArrayList<unsigned char> &file, int length, long *position)
{
    FilePersistenceElement *element = FilePersistenceElement::ofBytes(&file.get(0), length);
    PcmSound *sound = nullptr;
    try
    {
        sound = WavPersistence::importWav(*element, length);
    }
    catch (const java::IOException &)
    {
        delete element;
        throw;
    }
    element->position(position);
    delete element;
    return sound;
}

void WavPersistenceTest::expectTheSame(const PcmSound &expected)
{
    const java::ArrayList<unsigned char> file = exportSound(expected);
    long position = 0;
    const PcmSound *sound = read(file, static_cast<int>(file.size()), &position);
    ASSERT_NE(nullptr, sound);
    EXPECT_EQ(expected.getSampleRate(), sound->getSampleRate());
    EXPECT_EQ(expected.getChannels(), sound->getChannels());
    EXPECT_EQ(expected.getBitsPerSample(), sound->getBitsPerSample());
    ASSERT_EQ(expected.getData().size(), sound->getData().size());
    for (long i = 0; i < expected.getData().size(); i++)
    {
        EXPECT_EQ(expected.getData().get(i), sound->getData().get(i));
    }
    EXPECT_EQ(file.size(), position);
    delete sound;
}

TEST_F(WavPersistenceTest, WritesTheHeaderAndTheSamples)
{
    // Arrange: two frames of stereo samples of 16 bits
    const PcmSound sound = SoundTestBytes::soundOf(44100, 2, 16, {1, 2, 3, 4, 0xFD, 0xFE, 0xFF, 0x80});

    // Action
    const java::ArrayList<unsigned char> bytes = exportSound(sound);

    // Assert: the RIFF header, the fmt chunk (44100 * 4 bytes per second) and the data chunk
    const java::ArrayList<unsigned char> expected = SoundTestBytes::of(
        {'R', 'I', 'F', 'F', 44, 0, 0, 0, 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ', 16, 0, 0, 0, 1, 0, 2, 0, 0x44, 0xAC,
         0, 0, 0x10, 0xB1, 0x02, 0, 4, 0, 16, 0, 'd', 'a', 't', 'a', 8, 0, 0, 0, 1, 2, 3, 4, 0xFD, 0xFE, 0xFF, 0x80});
    ASSERT_EQ(expected.size(), bytes.size());
    for (long i = 0; i < expected.size(); i++)
    {
        EXPECT_EQ(expected.get(i), bytes.get(i)) << "byte " << i;
    }
}

TEST_F(WavPersistenceTest, PadsTheDataOfAnOddSize)
{
    // Arrange: three samples of 8 bits
    const PcmSound sound = SoundTestBytes::soundOf(11025, 1, 8, {128, 255, 0});

    // Action
    const java::ArrayList<unsigned char> bytes = exportSound(sound);

    // Assert: the data chunk keeps its size, and the RIFF file counts the padding
    ASSERT_EQ(44 + 4, bytes.size());
    EXPECT_EQ(36 + 4, bytes.get(4));
    EXPECT_EQ(11025 & 0xFF, bytes.get(28));
    EXPECT_EQ(1, bytes.get(32));
    EXPECT_EQ(8, bytes.get(34));
    EXPECT_EQ(3, bytes.get(40));
    EXPECT_EQ(0, bytes.get(47));
}

TEST_F(WavPersistenceTest, ReadsBackWhatItWrites)
{
    // A stereo sound of 16 bits, a mono one of 8 bits with an odd size, and an empty one
    expectTheSame(SoundTestBytes::soundOf(44100, 2, 16, {1, 2, 3, 4, 0xFD, 0xFE, 0xFF, 0x80}));
    expectTheSame(SoundTestBytes::soundOf(11025, 1, 8, {128, 255, 0}));
    expectTheSame(SoundTestBytes::soundOf(11025, 1, 8, {}));
}

TEST_F(WavPersistenceTest, SkipsTheChunksItDoesNotKnow)
{
    // Arrange
    const java::ArrayList<unsigned char> file = waveWithOtherChunks(WavPersistence::PCM);

    // Action
    long position = 0;
    const PcmSound *sound = read(file, static_cast<int>(file.size()), &position);

    // Assert: the samples of the data chunk, and every byte read
    ASSERT_NE(nullptr, sound);
    EXPECT_EQ(8000, sound->getSampleRate());
    EXPECT_EQ(2, sound->getFrameCount());
    EXPECT_EQ(0x10, sound->getData().get(0));
    EXPECT_EQ(0xF0, sound->getData().get(1));
    EXPECT_EQ(file.size(), position);
    delete sound;
}

TEST_F(WavPersistenceTest, DoesNotReadWhatIsNotAWaveOfPcm)
{
    // Arrange: samples of floating point, a file of another form, a cut file and a file without samples
    const java::ArrayList<unsigned char> floating = waveWithOtherChunks(3);
    java::ArrayList<unsigned char> other = waveWithOtherChunks(WavPersistence::PCM);
    other.get(8) = 'A';
    const java::ArrayList<unsigned char> cut = exportSound(SoundTestBytes::soundOf(11025, 1, 8, {1, 2, 3, 4}));
    java::ArrayList<unsigned char> empty = waveWithOtherChunks(WavPersistence::PCM);
    empty.get(50) = 'D';
    long position = 0;

    // Action and assert
    EXPECT_EQ(nullptr, read(floating, static_cast<int>(floating.size()), &position));
    EXPECT_THROW(read(other, static_cast<int>(other.size()), &position), java::IOException);
    EXPECT_THROW(read(cut, static_cast<int>(cut.size()) - 1, &position), java::IOException);
    EXPECT_THROW(read(empty, static_cast<int>(empty.size()), &position), java::IOException);
    EXPECT_THROW(read(empty, 4, &position), java::IOException);
}
