#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/sound/AudioCompressedPersistence.h"
#include "vsdk/toolkit/media/sound/AudioCompressed.h"

AudioCompressed *AudioCompressedPersistence::importAudio(PersistenceElement &in, int length)
{
    if (length < 0)
    {
        throw java::IOException("AudioCompressedPersistence: negative length");
    }
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < length; i++)
    {
        bytes.add(0);
    }
    PersistenceLabel *label = in.startLabel("vsdk.toolkit.media.sound.AudioCompressed", "audio");
    const int status = length == 0 ? PERSISTENCE_OK : in.readBytes(&bytes.get(0), 0, length);
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("AudioCompressedPersistence: can not read the sound");
    }
    if (AudioCompressed::formatOf(bytes) == AudioCompressed::COMPRESSION_UNKNOWN)
    {
        throw java::IOException("AudioCompressedPersistence: neither Ogg Vorbis nor MP3");
    }
    return new AudioCompressed(bytes);
}
