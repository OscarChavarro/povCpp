#ifndef __VSDK_DMX_SOUND_PERSISTENCE__
#define __VSDK_DMX_SOUND_PERSISTENCE__

class PersistenceElement;
class PcmSound;

/**
Reads the digitized sounds of the DMX sound library of the Doom engine (the
DS* lumps of Doom, the sound lumps of Heretic, Hexen and Strife, and the
voices of Strife): the format (3), the sample rate (16 bits), the number of
samples (32 bits), and 8-bit unsigned mono samples. DMX does not play the 16
samples at each end, so the sound has the ones between them.
*/
class DmxSoundPersistence
{
  public:
    static constexpr int DIGITIZED = 3;
    static constexpr int HEADER_SIZE = 8;
    // The samples skipped at each end
    static constexpr int PADDING = 16;
    // DMX does not play a sound with this number of samples or less
    static constexpr int SHORTEST = 48;

    /**
    The sound of a lump, owned by the caller, or null when DMX does not play it: another format, more samples
    than the lump has, or SHORTEST samples or less. Throws java::IOException when the lump can not be read.
    */
    static PcmSound *importSound(PersistenceElement &in, int length);
};

#endif
