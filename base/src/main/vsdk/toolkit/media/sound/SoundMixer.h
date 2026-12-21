#ifndef __VSDK_SOUND_MIXER__
#define __VSDK_SOUND_MIXER__

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

class PcmSound;
class SoundDevice;

/**
The mixer of the sounds of a game: what a `SoundDevice` plays when several
sounds are heard at once. It mixes in stereo, with the arithmetic of
SDL_mixer 2.0.4 (mix_channels in mixer.c): the music first, then each playing
channel through its panning, added with saturation, and then the effects in
the order in which they were added.

- The music and the effects are sources of signed samples of 16 bits in
  stereo, at the sample rate of the mixer, whatever the device has.
- A channel plays a `PcmSound` of 16 bits, mono or stereo, one frame for each
  frame of the device: a sound of another format is converted before with
  `PcmSoundConverter`. The sounds are not owned, and must live until their
  channel stops.
- A mono device hears the mean of both sides; one with more than two channels
  has the two sides in the first ones.

The thread of the device calls `fill`; the other methods may be called from
any thread.
*/
class SoundMixer : public SoundSource
{
  public:
    static constexpr int CHANNELS = 16;
    /// The channels of the music, of the effects and of what is mixed
    static constexpr int STEREO = 2;
    /// The panning that leaves a side as it is
    static constexpr int FULL_PANNING = 255;
    /// The volume that leaves the samples as they are
    static constexpr int MAX_VOLUME = 128;

  private:
    /**
    A sound that plays. The panning is a floating point factor that is
    truncated, as in SDL_mixer (_Eff_position_s16lsb in effect_position.c), and
    is not applied when both sides are at FULL_PANNING.
    */
    class Channel
    {
      private:
        /// The sound, or null when the channel is free
        const PcmSound *sound;
        int nextFrame;
        int left;
        int right;

      public:
        Channel();
        void play(const PcmSound *inSound);

        /**
        Stops the sound and forgets the panning
        */
        void halt();
        bool isPlaying() const;
        void setPanning(int inLeft, int inRight);

        /**
        Adds the next frames of the sound to stereo samples, and halts after
        the last one
        */
        void addTo(short *samples, int frames);
    };

    SoundDevice *device;
    mutable java::ReentrantLock mutex;
    /// The calls to open that were not closed
    int openCount;
    Channel channels[CHANNELS];
    SoundSource *music;
    java::ArrayList<SoundSource *> effects;
    /// The stereo samples of an effect, and the ones of a device that is not stereo
    java::ArrayList<short> effectSamples;
    java::ArrayList<short> mixedSamples;

    static short saturate(int value);
    static short *roomFor(java::ArrayList<short> &buffer, int frames);

    void mixStereo(short *samples, int frames);
    static void spread(const short *stereo, short *samples, int frames, int deviceChannels);

    SoundMixer(const SoundMixer &other);
    SoundMixer &operator=(const SoundMixer &other);

  public:
    /**
    The mixer of a device, closed, which it owns
    */
    explicit SoundMixer(SoundDevice *inDevice);
    ~SoundMixer() override;

    /**
    Opens the device the first time, near a sample rate and in periods of some
    frames; the next calls only count. False when the device does not open.
    */
    bool open(int sampleRate, int framesPerPeriod);

    /**
    Each open needs a close. The last one closes the device and forgets the
    channels, the music and the effects.
    */
    void close();
    bool isOpen() const;

    /**
    The sample rate of the device, 0 when it is closed
    */
    int getSampleRate() const;

    /**
    The frames of a period of the device, 0 when it is closed
    */
    int getFramesPerPeriod() const;

    /**
    Plays a sound from its start in a channel, instead of the one that it had.
    Throws java::IllegalArgumentException when it has not 16 bits, or one or
    two channels.
    */
    void playChannel(int channel, const PcmSound &sound);
    void haltChannel(int channel);
    bool isPlaying(int channel) const;

    /**
    How much of a channel is heard at each side, from 0 (nothing) to
    FULL_PANNING
    */
    void setPanning(int channel, int left, int right);

    /**
    The music, which is not owned, or null
    */
    void setMusic(SoundSource *inMusic);

    /**
    A source heard over the channels, which is not owned
    */
    void addEffect(SoundSource *effect);
    void removeEffect(SoundSource *effect);

    /**
    Keeps the device from mixing until `unlock`, to change a source that it
    plays
    */
    void lock();
    void unlock();

    void fill(short *samples, int frames) override;

    /**
    The sounds of a game start while they are heard
    */
    bool isLive() const override;

    /**
    The frames of a period of at most some milliseconds: the greatest power of
    two that fits, at least 1
    */
    static int framesOfPeriod(int sampleRate, int milliseconds);

    /**
    Multiplies samples by volume / MAX_VOLUME
    */
    static void scale(short *samples, int count, int volume);

    /**
    Writes the silence
    */
    static void silence(short *samples, int count);
};

#endif
