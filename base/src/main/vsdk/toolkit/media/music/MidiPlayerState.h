#ifndef __VSDK_MIDI_PLAYER_STATE__
#define __VSDK_MIDI_PLAYER_STATE__

/**
What a `MidiPlayer` does

C++ port of Java's `vsdk.toolkit.media.music.MidiPlayerState`.
*/
enum class MidiPlayerState
{
    STOPPED,
    PLAYING,
    PAUSED
};

#endif
