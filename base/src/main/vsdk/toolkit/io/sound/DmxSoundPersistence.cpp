#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

constexpr int DmxSoundPersistence::DIGITIZED;
constexpr int DmxSoundPersistence::HEADER_SIZE;
constexpr int DmxSoundPersistence::PADDING;
constexpr int DmxSoundPersistence::SHORTEST;

PcmSound *DmxSoundPersistence::importSound(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DmxSoundPersistence", "vsdk.toolkit.media.sound.PcmSound", "sound");
    if (lump.size() < HEADER_SIZE || lump.readUnsignedByte(0) != DIGITIZED || lump.readUnsignedByte(1) != 0)
    {
        return nullptr;
    }
    const int sampleRate = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
    unsigned int samples = 0;
    for (int i = 7; i >= 4; i--)
    {
        samples = (samples << 8) | static_cast<unsigned int>(lump.readUnsignedByte(i));
    }
    if (samples > static_cast<unsigned int>(lump.size() - HEADER_SIZE) || samples <= SHORTEST)
    {
        return nullptr;
    }
    java::ArrayList<unsigned char> data;
    const int last = HEADER_SIZE + static_cast<int>(samples) - PADDING;
    for (int i = HEADER_SIZE + PADDING; i < last; i++)
    {
        data.add(static_cast<unsigned char>(lump.readUnsignedByte(i)));
    }
    return new PcmSound(sampleRate, 1, 8, data);
}
