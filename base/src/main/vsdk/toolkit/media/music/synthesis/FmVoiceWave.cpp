#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceWave.h"

namespace
{

/// The turns before the ones of the wave, in which the feedback settles
constexpr int TURNS_BEFORE = 4;

} // namespace

FmVoiceWave::FmVoiceWave(const FmVoice &voice, double modulatorLoss, double carrierLoss, int turns, int samplesPerTurn)
{
    const FmOperator &first = voice.getModulator();
    const FmOperator &second = voice.getCarrier();
    const double modulatorGain = FmSynthesizerOperator::gainOf(modulatorLoss);
    const double carrierGain = FmSynthesizerOperator::gainOf(carrierLoss);
    const double feedback = FmSynthesizerVoice::feedbackOf(voice);
    const int before = TURNS_BEFORE * samplesPerTurn;
    double last = 0.0;
    double lastButOne = 0.0;
    for (int i = 0; i < before + turns * samplesPerTurn; i++)
    {
        const double turn = static_cast<double>(i) / samplesPerTurn;
        const double moved =
            modulatorGain * FmSynthesizerOperator::waveOf(first.getWaveform(), turn * first.getFrequencyFactor() +
                                                                                   (last + lastButOne) * feedback);
        lastButOne = last;
        last = moved;
        if (i >= before)
        {
            const double phase = turn * second.getFrequencyFactor();
            const double alone = carrierGain * FmSynthesizerOperator::waveOf(second.getWaveform(), phase);
            modulator.add(moved);
            carrier.add(alone);
            sound.add(voice.isAdditive() ? moved + alone
                                         : carrierGain * FmSynthesizerOperator::waveOf(
                                                             second.getWaveform(),
                                                             phase + moved * FmSynthesizerVoice::MODULATION_DEPTH));
        }
    }
}

FmVoiceWave FmVoiceWave::atTheTop(const FmVoice &voice, int turns, int samplesPerTurn)
{
    return FmVoiceWave(voice, voice.getModulator().getLevel(), voice.getCarrier().getLevel(), turns, samplesPerTurn);
}

int FmVoiceWave::getSampleCount() const
{
    return static_cast<int>(sound.size());
}

double FmVoiceWave::getModulator(int index) const
{
    return modulator.get(index);
}

double FmVoiceWave::getCarrier(int index) const
{
    return carrier.get(index);
}

double FmVoiceWave::getSound(int index) const
{
    return sound.get(index);
}
