#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"

FmOperator::FmOperator()
    : envelope(), waveform(FmWaveform::SINE), frequencyFactor(1.0), level(0.0), levelScaling(0.0), tremolo(false),
      vibrato(false)
{
}

FmOperator::FmOperator(const FmEnvelope &inEnvelope, FmWaveform inWaveform, double inFrequencyFactor, double inLevel,
                       double inLevelScaling, bool inTremolo, bool inVibrato)
    : envelope(inEnvelope), waveform(inWaveform), frequencyFactor(inFrequencyFactor), level(inLevel),
      levelScaling(inLevelScaling), tremolo(inTremolo), vibrato(inVibrato)
{
}
