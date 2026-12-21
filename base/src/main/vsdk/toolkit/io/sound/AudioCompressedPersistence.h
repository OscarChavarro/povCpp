#ifndef __VSDK_AUDIO_COMPRESSED_PERSISTENCE__
#define __VSDK_AUDIO_COMPRESSED_PERSISTENCE__

class AudioCompressed;
class PersistenceElement;

/**
Reads the files of compressed sound (`.ogg`, `.mp3`) into memory, as they
are, and tells their format. The skeleton of their readers: the headers of
each format (the pages of Ogg, the frames of MP3) are not read yet
(`doc/audio.md`, section 5).
*/
class AudioCompressedPersistence
{
  public:
    /**
    The sound of the next length bytes, owned by the caller. Throws
    java::IOException when they can not be read or are of no known format.
    */
    static AudioCompressed *importAudio(PersistenceElement &in, int length);
};

#endif
