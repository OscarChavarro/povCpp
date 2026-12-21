#ifndef __VSDK_PCM_SOUND_PLAYER__
#define __VSDK_PCM_SOUND_PLAYER__

class PcmSound;
class PcmSoundOutput;

/**
A player of a `PcmSound`: it plays, pauses, stops and goes to a position, and
tells its state and its position. It does not depend on any platform: the
sound is heard through a `PcmSoundOutput`, which only plays from a position
to the end.

The end of the sound is found when the state or the position are asked, so
that no thread of the output calls the player: every method is called from
one thread.

The sound and the output are not owned: they must live as long as the player.
*/
class PcmSoundPlayer
{
  public:
    static constexpr int STOPPED = 0;
    static constexpr int PLAYING = 1;
    static constexpr int PAUSED = 2;

  private:
    const PcmSound &sound;
    PcmSoundOutput &output;
    int state;
    /// Where it is when it does not play
    double restPosition;

    double inside(double seconds) const;

    PcmSoundPlayer(const PcmSoundPlayer &other);
    PcmSoundPlayer &operator=(const PcmSoundPlayer &other);

  public:
    PcmSoundPlayer(const PcmSound &inSound, PcmSoundOutput &inOutput);

    const PcmSound &getSound() const;

    /**
    The length of the sound, in seconds
    */
    double getDuration() const;

    /**
    STOPPED, PLAYING or PAUSED; a sound that plays to its end is STOPPED
    */
    int getState();

    /**
    Where the sound is, in seconds from its start: 0 when it is stopped, where
    it was paused when it is paused
    */
    double getPosition();

    /**
    Plays from the position, or from the start when it is stopped or at the
    end. False when the sound is empty or the platform can not play it; the
    state is then kept.
    */
    bool play();

    /**
    Stops playing and keeps the position
    */
    void pause();

    /**
    Stops playing and goes back to the start
    */
    void stop();

    /**
    Goes to a position, in seconds from the start, kept inside the sound; it
    keeps playing when it plays, and a stopped sound is then paused there
    */
    void seek(double seconds);

    /**
    Stops playing and frees the resources of the output
    */
    void dispose();
};

inline const PcmSound &PcmSoundPlayer::getSound() const
{
    return sound;
}

#endif
