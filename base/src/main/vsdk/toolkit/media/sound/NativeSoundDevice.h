#ifndef __VSDK_NATIVE_SOUND_DEVICE__
#define __VSDK_NATIVE_SOUND_DEVICE__

class SoundDevice;

/**
The sound card of the platform of the program. `base` only declares it: each
audio library defines `create` with its own device, as `vitral_alsa` on Linux
and `vitral_coreaudio` on macOS, and the program links one of them (the CMake
target `vitral_audio` is the one of the platform), so that its code names none.
*/
class NativeSoundDevice
{
  public:
    /**
    A new device, closed, owned by the caller
    */
    static SoundDevice *create();
};

#endif
