#ifndef __VSDK_PC_SPEAKER_SOUND__
#define __VSDK_PC_SPEAKER_SOUND__

#include "java/util/ArrayList.txx"

/**
A sound of the PC speaker, as the DMX sound library of the Doom engine plays it (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): one tone for each 1/140 of a second, 0 for the silence and from 1 to 127
an index in the table of frequencies of DMX.
*/
class PcSpeakerSound
{
  public:
    /// The tones of a second
    static constexpr int TONES_PER_SECOND = 140;

  private:
    java::ArrayList<unsigned char> tones;

  public:
    explicit PcSpeakerSound(const java::ArrayList<unsigned char> &inTones);

    int getLength() const;
    int getTone(int index) const;
    const java::ArrayList<unsigned char> &getTones() const;
};

inline PcSpeakerSound::PcSpeakerSound(const java::ArrayList<unsigned char> &inTones)
    : tones(inTones)
{
}

/**
The number of tones
*/
inline int PcSpeakerSound::getLength() const
{
    return static_cast<int>(tones.size());
}

inline int PcSpeakerSound::getTone(int index) const
{
    return tones.get(index);
}

inline const java::ArrayList<unsigned char> &PcSpeakerSound::getTones() const
{
    return tones;
}

#endif
