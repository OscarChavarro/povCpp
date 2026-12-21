#ifndef __VSDK_FM_ENVELOPE_CURVE__
#define __VSDK_FM_ENVELOPE_CURVE__

#include "java/util/ArrayList.txx"

class FmOperator;

/**
How loud an `FmOperator` is in a note whose key is pressed for a while and then released, to draw its envelope

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmEnvelopeCurve`.
*/
class FmEnvelopeCurve
{
  private:
    java::ArrayList<double> losses;

  public:
    /**
    @param frequency the one of the note, in hertz: the high notes have shorter envelopes
    @param pressed the seconds that the key is pressed
    @param released the seconds shown after them
    */
    FmEnvelopeCurve(const FmOperator &data, double frequency, double pressed, double released, int points);

    int getPointCount() const;

    /**
    The decibels under the maximum, up to FmSynthesizerOperator::SILENCE
    @param point from the press of the key, the first one, to the end of the release, the last one
    */
    double getLoss(int point) const;
};

#endif
