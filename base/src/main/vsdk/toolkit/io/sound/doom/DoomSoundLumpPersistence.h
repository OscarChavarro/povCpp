#ifndef __VSDK_DOOM_SOUND_LUMP_PERSISTENCE__
#define __VSDK_DOOM_SOUND_LUMP_PERSISTENCE__

#include "java/lang/String.h"

class DoomSoundLump;
class PersistenceElement;

/**
Reads a sound lump of Doom as samples that can be played, whatever its kind:
a digitized one (DS*) with `DmxSoundPersistence`, and one of the PC speaker
(DP*) with `DmxPcSpeakerPersistence` and the square waves of
`PcSpeakerSoundSynthesizer`
*/
class DoomSoundLumpPersistence
{
  public:
    /// The sample rate of the square waves of the PC speaker
    static constexpr int PC_SPEAKER_SAMPLE_RATE = 44100;

    /**
    The sound of the next length bytes, the ones of the lump of a name, owned
    by the caller, or null when DMX does not play it. Throws java::IOException
    when they can not be read.
    */
    static DoomSoundLump *importSoundLump(PersistenceElement &in, int length, const java::String &name);
};

#endif
