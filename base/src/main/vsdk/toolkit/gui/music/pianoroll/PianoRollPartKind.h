#ifndef __VSDK_PIANO_ROLL_PART_KIND__
#define __VSDK_PIANO_ROLL_PART_KIND__

/**
The kinds of the parts of a `PianoRoll` that the pointer touches (`PianoRollPart`)

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollPartKind`.
*/
enum class PianoRollPartKind
{
    NONE,
    SHOW_ALL,
    SHOW_NONE,
    TRACK,
    VERTICAL_LAYOUT,
    VOLUME,
    PAN,
    VOLUME_VALUE,
    PAN_VALUE,
    MUTE,
    SOLO,
    MIXER_SCROLL,
    MIXER,
    PLAY,
    STOP,
    TIME_ZOOM_OUT,
    TIME_ZOOM_IN,
    KEY_ZOOM_OUT,
    KEY_ZOOM_IN,
    FIT,
    FOLLOW,
    OUTPUT,
    RULER,
    KEYS,
    NOTES,
    NOTE,
    MARKERS,
    MARKER,
    TIME_SCROLL,
    KEY_SCROLL
};

#endif
