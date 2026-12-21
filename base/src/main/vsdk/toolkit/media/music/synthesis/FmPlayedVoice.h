#ifndef __VSDK_FM_PLAYED_VOICE__
#define __VSDK_FM_PLAYED_VOICE__

#include "vsdk/toolkit/media/music/synthesis/PlayedVoice.h"

class FmVoice;

/**
A voice of a synthesizer of FM, which plays one of the voices of the instrument of a note: `FmNotes` gives it the notes.

Its loss of `setLoss` is taken from the operators that are heard, since the level of a modulator is the color of the
sound. The modulator that is heard loses the greater of its level and this loss, not both, as the sound driver of Doom
does.

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmPlayedVoice`.
*/
class FmPlayedVoice : public PlayedVoice
{
  protected:
    FmPlayedVoice();

  public:
    /**
    Starts the note, instead of the one that it had
    @param pitch the semitones from the key 0 to what sounds, with the tuning of the voice and without the bend
    @param bend the semitones of the pitch bend of the channel
    */
    virtual void start(const FmVoice &data, double pitch, double bend) = 0;
};

#endif
