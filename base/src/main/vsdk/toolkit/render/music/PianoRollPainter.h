#ifndef __VSDK_PIANO_ROLL_PAINTER__
#define __VSDK_PIANO_ROLL_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPartKind.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class ColorRgb;
class Gizmo2DDrawList;
class PianoRoll;
class PianoRollNote;

/**
Draws a `PianoRoll` in a `Gizmo2DDrawList`, in pixels from the upper left
corner of the surface, for any backend that draws those lists: the notes in
the color of their track, paler the softer they are and darker when the track
is not heard, what is heard under a white line (no line in the vertical layout,
where it is what touches the piano), and over them the bars, the mixer, the
piano, the ruler and the scroll bars.

C++ port of Java's `vsdk.toolkit.render.music.PianoRollPainter`.
*/
class PianoRollPainter
{
  private:
    PianoRollPainter();

    /**
    The places between the piano, the other events and the scroll bars, with the
    name of these events
    */
    static void paintCorners(Gizmo2DDrawList &out, const PianoRoll &roll,
                             const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The name of the key under the pointer, in a box beside it that stays inside
    the surface
    */
    static void paintPointerText(Gizmo2DDrawList &out, const PianoRoll &roll,
                                 const InputGizmo2DPainter::TextMeasurer &measurer);

    //= Drawing ================================================================
    static void fill(Gizmo2DDrawList &out, const PianoRollBox &box, const ColorRgb &color);

    static void fillArea(Gizmo2DDrawList &out, double x, double y, double width, double height, const ColorRgb &color);

    /**
    A text from its left side, centered on a height
    */
    static void addText(Gizmo2DDrawList &out, const java::String &text, double left, double middle,
                        const ColorRgb &color, int fontSize, const InputGizmo2DPainter::TextMeasurer &measurer);

    static void addCenteredText(Gizmo2DDrawList &out, const java::String &text, const PianoRollBox &box,
                                const ColorRgb &color, int fontSize);

    /**
    A text without its last letters, when it is wider than a place
    */
    static java::String cut(const java::String &text, double width, int fontSize,
                            const InputGizmo2DPainter::TextMeasurer &measurer);

    static ColorRgb mix(const ColorRgb &first, const ColorRgb &second, double part);

    static bool isHovered(const PianoRoll &roll, PianoRollPartKind kind, int track);

    static void paintButton(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind,
                            const java::String &text, bool active);

    //= The roll ===============================================================
    static void paintRows(Gizmo2DDrawList &out, const PianoRoll &roll);

    static double getLastSecond(const PianoRoll &roll);

    static double getRulerStep(const PianoRoll &roll);

    static bool isHeard(const PianoRoll &roll, const PianoRollNote &note);

    static void paintNotes(Gizmo2DDrawList &out, const PianoRoll &roll);

    /**
    The rectangle of a note without the line of the background that tells it apart
    from the next one that touches it, and from the ones of the keys beside it
    */
    static PianoRollBox getNoteBody(const PianoRoll &roll, const PianoRollBox &whole);

    static void paintPosition(Gizmo2DDrawList &out, const PianoRoll &roll);

    static void paintMarkers(Gizmo2DDrawList &out, const PianoRoll &roll);

    static void paintRuler(Gizmo2DDrawList &out, const PianoRoll &roll);

    /**
    The ruler at the left of the notes that fall
    */
    static void paintUprightRuler(Gizmo2DDrawList &out, const PianoRoll &roll,
                                  const InputGizmo2DPainter::TextMeasurer &measurer);

    static java::String getRulerText(double second, double step);

    /**
    The piano, with the name of each C, and the names that the percussion gives to
    the keys; the keys that are heard have the color of their track
    */
    static void paintKeys(Gizmo2DDrawList &out, const PianoRoll &roll,
                          const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The piano under the notes that fall, with the name of each C; the keys that are
    heard have the color of their track, and the one under the pointer is lighter
    or darker
    */
    static void paintPiano(Gizmo2DDrawList &out, const PianoRoll &roll);

    static void paintPianoKey(Gizmo2DDrawList &out, const PianoRoll &roll, int key, const PianoRollBox &area);

    static int findTrackHeard(const PianoRoll &roll, int key);

    static void paintScrollBar(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind);

    /**
    The buttons that play and zoom, the time, and what is under the pointer
    */
    static void paintRollBar(Gizmo2DDrawList &out, const PianoRoll &roll,
                             const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintPlaySign(Gizmo2DDrawList &out, const PianoRoll &roll);

    //= The tracks =============================================================
    static void paintTrackBar(Gizmo2DDrawList &out, const PianoRoll &roll,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The check box of the vertical layout, after its name when there is place for it
    */
    static void paintLayoutCheck(Gizmo2DDrawList &out, const PianoRoll &roll, const PianoRollBox &box,
                                 const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintMixer(Gizmo2DDrawList &out, const PianoRoll &roll,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintStrip(Gizmo2DDrawList &out, const PianoRoll &roll, int index, const PianoRollBox &strip,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintSwitch(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind, int track,
                            const java::String &text, const ColorRgb *active);

    /**
    A slider filled from its neutral value, and its value: in the color of the
    active things when the user set it, and it does not follow the music
    */
    static void paintSlider(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind, int index, int value,
                            int neutral, const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    How far a pan is from the center: `C`, `L 20`, `R 63`
    */
    static java::String getPanText(int pan);

  public:
    /**
    @param measurer measures the texts as the backend draws them
    */
    static void paint(Gizmo2DDrawList &out, const PianoRoll &roll, const InputGizmo2DPainter::TextMeasurer &measurer);
};

#endif
