#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"

constexpr int DmxPcSpeakerPersistence::PC_SPEAKER;
constexpr int DmxPcSpeakerPersistence::HEADER_SIZE;

PcSpeakerSound *DmxPcSpeakerPersistence::importSound(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DmxPcSpeakerPersistence", "vsdk.toolkit.media.sound.PcSpeakerSound",
                             "sound");
    if (lump.size() < HEADER_SIZE || lump.readUnsignedByte(0) != PC_SPEAKER || lump.readUnsignedByte(1) != 0)
    {
        return nullptr;
    }
    const int count = lump.readUnsignedByte(2) | (lump.readUnsignedByte(3) << 8);
    if (count > lump.size() - HEADER_SIZE)
    {
        return nullptr;
    }
    java::ArrayList<unsigned char> tones;
    for (int i = 0; i < count; i++)
    {
        tones.add(static_cast<unsigned char>(lump.readUnsignedByte(HEADER_SIZE + i)));
    }
    return new PcSpeakerSound(tones);
}
