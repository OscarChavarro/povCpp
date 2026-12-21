#ifndef __VSDK_DOOM_SOUND_LUMP__
#define __VSDK_DOOM_SOUND_LUMP__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/sound/PcmSound.h"

/**
A sound of a WAD file of the Doom engine seen as its lump, ready to be played
or saved: the name of the lump, its samples and its format in words. A
digitized sound (DS*) has its own samples, and a sound of the PC speaker (DP*)
the square waves of its tones.
*/
class DoomSoundLump
{
  private:
    java::String name;
    PcmSound sound;
    java::String description;

  public:
    DoomSoundLump(const java::String &inName, const PcmSound &inSound, const java::String &inDescription);

    const java::String &getName() const;
    const PcmSound &getSound() const;
    const java::String &getDescription() const;

    /**
    The name and the format, as a player shows them
    */
    java::String describe() const;
};

inline const java::String &DoomSoundLump::getName() const
{
    return name;
}

inline const PcmSound &DoomSoundLump::getSound() const
{
    return sound;
}

/**
The format of the lump: `11025 Hz, 8 bits, mono`, or `PC speaker, 27 tones`
*/
inline const java::String &DoomSoundLump::getDescription() const
{
    return description;
}

#endif
