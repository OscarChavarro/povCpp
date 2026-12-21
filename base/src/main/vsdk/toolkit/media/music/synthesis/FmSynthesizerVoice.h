#ifndef __VSDK_FM_SYNTHESIZER_VOICE__
#define __VSDK_FM_SYNTHESIZER_VOICE__

#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

class FmVoice;

/**
A note of `FmSynthesizer`, played with one of the voices of its instrument

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmSynthesizerVoice`.
*/
class FmSynthesizerVoice : public FmPlayedVoice
{
  public:
    /// The turns that a modulator at its maximum moves the phase of its carrier
    static constexpr double MODULATION_DEPTH = 4.0;

  private:
    FmSynthesizerOperator modulator;
    FmSynthesizerOperator carrier;
    bool active;
    double sampleRate;
    int pan;
    bool audible;
    /// The semitones from the key to what sounds, without the bend
    double pitch;
    double feedback;
    /// Whether both operators are heard
    bool added;
    double modulatorLevel;
    double carrierLevel;
    double last;
    double lastButOne;

  public:
    FmSynthesizerVoice();

    /**
    The part of the sum of the last two samples of the modulator that moves its
    own phase, in turns: all of it with the strongest feedback
    */
    static double feedbackOf(const FmVoice &data);

    void setSampleRate(double inSampleRate);

    void start(const FmVoice &data, double inPitch, double bend) override;

    void setLoss(double decibels) override;

    void setBend(double bend) override;

    void releaseSound() override;

    void silence() override;

    void setPlace(int inPan, bool inAudible) override;

    bool isActive() const override;

    int getPan() const;

    bool isAudible() const;

    /**
    Adds a block of samples of the note to the ones of both sides
    */
    void addTo(double *leftSide, double *rightSide, int samples, double left, double right, double tremolo,
               double vibrato);
};

inline bool FmSynthesizerVoice::isActive() const
{
    return active;
}

inline int FmSynthesizerVoice::getPan() const
{
    return pan;
}

inline bool FmSynthesizerVoice::isAudible() const
{
    return audible;
}

#endif
