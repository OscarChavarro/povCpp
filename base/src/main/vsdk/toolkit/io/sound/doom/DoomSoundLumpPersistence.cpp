#include "vsdk/toolkit/io/sound/DmxPcSpeakerPersistence.h"
#include "vsdk/toolkit/io/sound/DmxSoundPersistence.h"
#include "vsdk/toolkit/io/sound/doom/DoomSoundLumpPersistence.h"
#include "vsdk/toolkit/media/doom/DoomSoundLump.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSound.h"
#include "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.h"

constexpr int DoomSoundLumpPersistence::PC_SPEAKER_SAMPLE_RATE;

DoomSoundLump *DoomSoundLumpPersistence::importSoundLump(PersistenceElement &in, int length,
                                                         const java::String &name)
{
    if (name.startsWith("DP"))
    {
        const PcSpeakerSound *speaker = DmxPcSpeakerPersistence::importSound(in, length);
        if (speaker == nullptr)
        {
            return nullptr;
        }
        const PcmSound *waves = PcSpeakerSoundSynthesizer::toPcmSound(*speaker, PC_SPEAKER_SAMPLE_RATE);
        DoomSoundLump *lump = new DoomSoundLump(
            name, *waves,
            java::String("PC speaker, ") + java::String::valueOf(speaker->getLength()) + " tones");
        delete waves;
        delete speaker;
        return lump;
    }
    const PcmSound *sound = DmxSoundPersistence::importSound(in, length);
    if (sound == nullptr)
    {
        return nullptr;
    }
    DoomSoundLump *lump = new DoomSoundLump(name, *sound, sound->describeFormat());
    delete sound;
    return lump;
}
