#ifndef __VSDK_FM_OPERATOR__
#define __VSDK_FM_OPERATOR__

#include "vsdk/toolkit/media/music/synthesis/FmEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/FmWaveform.h"

/**
An operator of an `FmVoice`: a wave of a frequency that depends on the one of
the note, under an envelope

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmOperator`.
*/
class FmOperator
{
  private:
    FmEnvelope envelope;
    FmWaveform waveform;
    double frequencyFactor;
    double level;
    double levelScaling;
    bool tremolo;
    bool vibrato;

  public:
    // Only used by ArrayList
    FmOperator();

    /**
    @param inFrequencyFactor the times of the frequency of the note
    @param inLevel in decibels under the maximum
    @param inLevelScaling the decibels lost in each octave, so that the high notes are softer
    @param inTremolo whether its level trembles
    @param inVibrato whether its pitch does
    */
    FmOperator(const FmEnvelope &inEnvelope, FmWaveform inWaveform, double inFrequencyFactor, double inLevel,
               double inLevelScaling, bool inTremolo, bool inVibrato);

    const FmEnvelope &getEnvelope() const;

    FmWaveform getWaveform() const;

    double getFrequencyFactor() const;

    double getLevel() const;

    double getLevelScaling() const;

    bool hasTremolo() const;

    bool hasVibrato() const;
};

inline const FmEnvelope &FmOperator::getEnvelope() const
{
    return envelope;
}

inline FmWaveform FmOperator::getWaveform() const
{
    return waveform;
}

inline double FmOperator::getFrequencyFactor() const
{
    return frequencyFactor;
}

inline double FmOperator::getLevel() const
{
    return level;
}

inline double FmOperator::getLevelScaling() const
{
    return levelScaling;
}

inline bool FmOperator::hasTremolo() const
{
    return tremolo;
}

inline bool FmOperator::hasVibrato() const
{
    return vibrato;
}

#endif
