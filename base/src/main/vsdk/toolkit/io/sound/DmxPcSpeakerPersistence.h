#ifndef __VSDK_DMX_PC_SPEAKER_PERSISTENCE__
#define __VSDK_DMX_PC_SPEAKER_PERSISTENCE__

class PersistenceElement;
class PcSpeakerSound;

/**
Reads the sounds of the PC speaker of the DMX sound library of the Doom engine (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): the format (0, 16 bits), the number of tones (16 bits) and a tone in
each byte
*/
class DmxPcSpeakerPersistence
{
  public:
    static constexpr int PC_SPEAKER = 0;
    static constexpr int HEADER_SIZE = 4;

    /**
    The sound of a lump, owned by the caller, or null when DMX does not play it: another format, or more tones than
    the lump has. Throws java::IOException when the lump can not be read.
    */
    static PcSpeakerSound *importSound(PersistenceElement &in, int length);
};

#endif
