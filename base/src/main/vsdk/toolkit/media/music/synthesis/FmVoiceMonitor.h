#ifndef __VSDK_FM_VOICE_MONITOR__
#define __VSDK_FM_VOICE_MONITOR__

#include "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.h"

class FmInstrument;

/**
Follows the envelopes of the two operators of a voice in a note, without its sound, so that a view shows them while a
synthesizer plays the note in another thread

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmVoiceMonitor`.
*/
class FmVoiceMonitor
{
  private:
    FmSynthesizerOperator modulator;
    FmSynthesizerOperator carrier;
    bool additive;
    bool active;
    bool released;
    /// The seconds since the key was pressed, and since it was released
    double pressedSeconds;
    double releasedSeconds;

  public:
    FmVoiceMonitor();

    /**
    @param voice 0 for the first voice and 1 for the second one
    */
    void start(const FmInstrument &instrument, int voice, int key);

    void release();

    void stop();

    /**
    Goes on with the note. A pause of who calls it is not seen as a jump of the note
    */
    void advance(double seconds);

    /**
    Whether the note is heard still
    */
    bool isActive() const;

    bool isReleased() const;

    double getPressedSeconds() const;

    double getReleasedSeconds() const;

    /**
    The decibels of the modulator under the maximum, up to FmSynthesizerOperator::SILENCE
    */
    double getModulatorLoss() const;

    double getCarrierLoss() const;
};

inline bool FmVoiceMonitor::isActive() const
{
    return active;
}

inline bool FmVoiceMonitor::isReleased() const
{
    return released;
}

inline double FmVoiceMonitor::getPressedSeconds() const
{
    return pressedSeconds;
}

inline double FmVoiceMonitor::getReleasedSeconds() const
{
    return releasedSeconds;
}

#endif
