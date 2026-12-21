#ifndef __VSDK_OPL_SYNTHESIZER_VOICE__
#define __VSDK_OPL_SYNTHESIZER_VOICE__

#include "vsdk/toolkit/media/music/synthesis/FmPlayedVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"

class FmOperator;
class OplChip;

/**
A note of `OplSynthesizer`: one of the channels of its chip, which it plays by writing its registers

C++ port of Java's `vsdk.toolkit.media.music.synthesis.OplSynthesizerVoice`.
C++ port note: it keeps a copy of the voice of its instrument.
*/
class OplSynthesizerVoice : public FmPlayedVoice
{
  private:
    OplChip &chip;
    int place;
    FmVoice data;
    double pitch;
    /// The register of the key without the key, and the one of the connection without the sides
    int blockAndFrequency;
    int connection;
    int sides;
    /// The steps of the level that the note loses
    int loss;
    bool heard;

    void writeOperator(const FmOperator &source, bool carrier);

    /**
    The frequency of 10 bits in the lowest octave where it fits, which is the one with more precision
    */
    void writePitch(double bend, int key);

    /**
    The OPL2 has one side, which is always heard: there a note without sides has the last level
    */
    void writeLevels();

    void writeSides();

    void writeToChannel(int first, int value);

    void writeToOperator(int first, bool carrier, int value);

  public:
    /**
    @param inPlace the channel of the chip
    */
    OplSynthesizerVoice(OplChip &inChip, int inPlace);

    void start(const FmVoice &inData, double inPitch, double bend) override;

    void releaseSound() override;

    /**
    It ends in some milliseconds, without a click
    */
    void silence() override;

    bool isActive() const override;

    void setBend(double bend) override;

    void setLoss(double decibels) override;

    void setPlace(int pan, bool audible) override;
};

#endif
