#include "java/io/IOException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/sound/WavPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

constexpr int WavPersistence::PCM;
constexpr int WavPersistence::FORMAT_SIZE;
constexpr int WavPersistence::RIFF_HEADER_SIZE;
constexpr int WavPersistence::CHUNK_HEADER_SIZE;

void WavPersistence::check(int status)
{
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("WavPersistence: can not read or write the sound");
    }
}

void WavPersistence::writeTag(PersistenceElement &out, const char *tag)
{
    check(out.writeBytes(reinterpret_cast<const unsigned char *>(tag), 0, 4));
}

void WavPersistence::exportWav(PersistenceElement &out, const PcmSound &sound)
{
    const java::ArrayList<unsigned char> &data = sound.getData();
    const int size = static_cast<int>(data.size());
    const int padding = size % 2;
    const int blockAlign = sound.getChannels() * ((sound.getBitsPerSample() + 7) / 8);
    writeTag(out, "RIFF");
    check(out.writeInt32LE(4 + CHUNK_HEADER_SIZE + FORMAT_SIZE + CHUNK_HEADER_SIZE + size + padding));
    writeTag(out, "WAVE");
    writeTag(out, "fmt ");
    check(out.writeInt32LE(FORMAT_SIZE));
    check(out.writeInt16LE(PCM));
    check(out.writeInt16LE(sound.getChannels()));
    check(out.writeInt32LE(sound.getSampleRate()));
    check(out.writeInt32LE(sound.getSampleRate() * blockAlign));
    check(out.writeInt16LE(blockAlign));
    check(out.writeInt16LE(sound.getBitsPerSample()));
    writeTag(out, "data");
    check(out.writeInt32LE(size));
    if (size > 0)
    {
        check(out.writeBytes(&data.get(0), 0, size));
    }
    if (padding > 0)
    {
        check(out.writeInt8(0));
    }
}

PcmSound *WavPersistence::importWav(PersistenceElement &in, int length)
{
    if (length < RIFF_HEADER_SIZE)
    {
        throw java::IOException("WavPersistence: no RIFF header");
    }
    PersistenceLabel *label = in.startLabel("vsdk.toolkit.media.sound.PcmSound", "wave");
    PcmSound *sound = importFields(in, length);
    in.endLabel(label);
    return sound;
}

PcmSound *WavPersistence::importFields(PersistenceElement &in, int length)
{
    java::String riff;
    java::String wave;
    unsigned int riffSize = 0;
    check(in.readFixedSizeAsciiString(4, &riff));
    check(in.readUInt32LE(&riffSize));
    check(in.readFixedSizeAsciiString(4, &wave));
    if (!riff.equals("RIFF") || !wave.equals("WAVE"))
    {
        throw java::IOException("WavPersistence: not a RIFF file of form WAVE");
    }
    long long end = CHUNK_HEADER_SIZE + static_cast<long long>(riffSize);
    end = end < length ? end : length;
    end = end > RIFF_HEADER_SIZE ? end : RIFF_HEADER_SIZE;
    long long remaining = end - RIFF_HEADER_SIZE;
    WavFormat format = {0, 0, 0, 0, 0, 0};
    java::ArrayList<unsigned char> samples;
    bool hasFormat = false;
    bool hasSamples = false;
    while (remaining >= CHUNK_HEADER_SIZE)
    {
        PersistenceLabel *chunkLabel = in.startLabel("riffChunk", "chunk");
        java::String chunkId;
        unsigned int chunkSize = 0;
        check(in.readFixedSizeAsciiString(4, &chunkId));
        check(in.readUInt32LE(&chunkSize));
        remaining -= CHUNK_HEADER_SIZE;
        if (chunkSize > remaining)
        {
            throw java::IOException(java::String("WavPersistence: the chunk ") + chunkId + " goes past the end");
        }
        if (chunkId.equals("fmt "))
        {
            format = importFormat(in, chunkSize);
            hasFormat = true;
        }
        else if (chunkId.equals("data"))
        {
            importSamples(in, static_cast<int>(chunkSize), samples);
            hasSamples = true;
        }
        else
        {
            skipTheRest(in, chunkSize);
        }
        remaining -= chunkSize;
        if (chunkSize % 2 != 0 && remaining > 0)
        {
            skipTheRest(in, 1);
            remaining--;
        }
        in.endLabel(chunkLabel);
    }
    skipTheRest(in, length - (end - remaining));
    if (!hasFormat || !hasSamples)
    {
        throw java::IOException("WavPersistence: no fmt or no data chunk");
    }
    if (format.code != PCM)
    {
        return nullptr;
    }
    return new PcmSound(format.sampleRate, format.channels, format.bitsPerSample, samples);
}

WavPersistence::WavFormat WavPersistence::importFormat(PersistenceElement &in, long long chunkSize)
{
    if (chunkSize < FORMAT_SIZE)
    {
        throw java::IOException("WavPersistence: a fmt chunk too short");
    }
    WavFormat format = {0, 0, 0, 0, 0, 0};
    unsigned int sampleRate = 0;
    unsigned int byteRate = 0;
    check(in.readUInt16LE(&format.code));
    check(in.readUInt16LE(&format.channels));
    check(in.readUInt32LE(&sampleRate));
    check(in.readUInt32LE(&byteRate));
    check(in.readUInt16LE(&format.blockAlign));
    check(in.readUInt16LE(&format.bitsPerSample));
    skipTheRest(in, chunkSize - FORMAT_SIZE);
    format.sampleRate = static_cast<int>(sampleRate);
    format.byteRate = static_cast<int>(byteRate);
    return format;
}

void WavPersistence::importSamples(PersistenceElement &in, int count, java::ArrayList<unsigned char> &samples)
{
    samples.clear();
    for (int i = 0; i < count; i++)
    {
        samples.add(0);
    }
    PersistenceLabel *label = in.startLabel("byte[]", "samples");
    if (count > 0)
    {
        check(in.readBytes(&samples.get(0), 0, count));
    }
    in.endLabel(label);
}

void WavPersistence::skipTheRest(PersistenceElement &in, long long count)
{
    if (count > 0)
    {
        check(in.skip(static_cast<long>(count)));
    }
}
