#ifndef __VSDK_PLAYED_VOICE__
#define __VSDK_PLAYED_VOICE__

/**
A voice of a synthesizer, which plays a note, or a part of it: `MidiNotes` gives it the notes and the changes of their
channel.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.PlayedVoice`.
*/
class PlayedVoice
{
  private:
    bool released;
    int channel;
    int key;
    int velocity;
    /// The order in which the notes started
    int order;
    /// Whether it plays the second voice of its instrument
    bool second;

  protected:
    PlayedVoice();

  public:
    virtual ~PlayedVoice();

    /**
    Gives it a note, which the synthesizer starts then
    */
    void take(int inChannel, int inKey, int inVelocity, int inOrder, bool inSecond);

    /**
    The key of the note is released: it ends with its envelopes
    */
    void release();

    /**
    What `release` does to the sound
    */
    virtual void releaseSound() = 0;

    /**
    Ends the note at once
    */
    virtual void silence() = 0;

    /**
    Whether the note is heard yet, or may be
    */
    virtual bool isActive() const = 0;

    /**
    @param bend the semitones of the pitch bend of the channel
    */
    virtual void setBend(double bend) = 0;

    /**
    The decibels that the velocity and the channel take from the note
    */
    virtual void setLoss(double decibels) = 0;

    /**
    @param pan from 0 (left) to 127 (right)
    @param audible whether the channel is heard: the note goes on in any case
    */
    virtual void setPlace(int pan, bool audible) = 0;

    bool isReleased() const;

    int getChannel() const;

    int getKey() const;

    int getVelocity() const;

    int getOrder() const;

    bool isSecond() const;
};

inline bool PlayedVoice::isReleased() const
{
    return released;
}

inline int PlayedVoice::getChannel() const
{
    return channel;
}

inline int PlayedVoice::getKey() const
{
    return key;
}

inline int PlayedVoice::getVelocity() const
{
    return velocity;
}

inline int PlayedVoice::getOrder() const
{
    return order;
}

inline bool PlayedVoice::isSecond() const
{
    return second;
}

#endif
