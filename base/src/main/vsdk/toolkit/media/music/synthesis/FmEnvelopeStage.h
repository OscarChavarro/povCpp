#ifndef __VSDK_FM_ENVELOPE_STAGE__
#define __VSDK_FM_ENVELOPE_STAGE__

/**
Where the sound of an operator is in its `FmEnvelope`

C++ port of Java's `vsdk.toolkit.media.music.synthesis.FmEnvelopeStage`.
*/
enum class FmEnvelopeStage
{
    ATTACK,
    DECAY,
    SUSTAIN,
    RELEASE,
    /// It is not heard
    OFF
};

#endif
