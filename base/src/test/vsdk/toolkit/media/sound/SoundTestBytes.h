#ifndef __VSDK_SOUND_TEST_BYTES__
#define __VSDK_SOUND_TEST_BYTES__

#include <initializer_list>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/sound/PcmSound.h"

/**
The bytes of the sounds of the tests.
*/
class SoundTestBytes
{
  public:
    static java::ArrayList<unsigned char> of(std::initializer_list<int> values);
    static java::ArrayList<unsigned char> zeros(int count);
    static PcmSound soundOf(int rate, int channels, int bits, std::initializer_list<int> values);
};

inline java::ArrayList<unsigned char> SoundTestBytes::of(std::initializer_list<int> values)
{
    java::ArrayList<unsigned char> bytes;
    for (int value : values)
    {
        bytes.add(static_cast<unsigned char>(value));
    }
    return bytes;
}

inline java::ArrayList<unsigned char> SoundTestBytes::zeros(int count)
{
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < count; i++)
    {
        bytes.add(0);
    }
    return bytes;
}

inline PcmSound SoundTestBytes::soundOf(int rate, int channels, int bits, std::initializer_list<int> values)
{
    return PcmSound(rate, channels, bits, of(values));
}

#endif
