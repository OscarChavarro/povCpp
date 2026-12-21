#ifndef __VSDK_INSTRUMENT_VIEW_PAINTER__
#define __VSDK_INSTRUMENT_VIEW_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Gizmo2DDrawList;
class InstrumentView;
class PianoRollBox;

/**
Draws what every `InstrumentView` has, all but its diagram, in a `Gizmo2DDrawList`, in pixels from the upper left corner
of the surface, for any backend that draws those lists: the list of the instruments, the bars, the wave of what is
heard, in green, and the piano. The painter of each kind of synthesis extends this one to draw its diagram with the same
colors.

C++ port of Java's `vsdk.toolkit.render.music.InstrumentViewPainter`.
*/
class InstrumentViewPainter
{
  protected:
    static constexpr int FONT_SIZE = 12;
    static constexpr int SMALL_FONT_SIZE = 10;
    /// The sample of what is heard that reaches the side of its plot
    static constexpr double FULL_SAMPLE = 0.5;
    static constexpr double SMALLEST_PLOT = 12.0;
    static const ColorRgb BACKGROUND;
    static const ColorRgb PANEL;
    static const ColorRgb PANEL_LINE;
    static const ColorRgb BUTTON;
    static const ColorRgb HOVERED_BUTTON;
    static const ColorRgb EMPTY_BUTTON;
    static const ColorRgb ACTIVE;
    static const ColorRgb TEXT;
    static const ColorRgb DIM_TEXT;
    static const ColorRgb FAINT_TEXT;
    static const ColorRgb DARK_TEXT;
    static const ColorRgb WHITE;
    static const ColorRgb WHITE_KEY;
    static const ColorRgb BLACK_KEY;
    static const ColorRgb SOUND;

  private:
    static void paintButton(Gizmo2DDrawList &out, const InstrumentView &view, InstrumentViewPartKind kind,
                            const java::String &text, bool active);

    //= The instruments ========================================================
    static void paintInstrumentBar(Gizmo2DDrawList &out, const InstrumentView &view,
                                   const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintList(Gizmo2DDrawList &out, const InstrumentView &view,
                          const InputGizmo2DPainter::TextMeasurer &measurer);

    //= The piano ==============================================================
    static void paintPianoBar(Gizmo2DDrawList &out, const InstrumentView &view,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The wave of what is heard, between two crossings of zero that keep it still
    */
    static void paintSound(Gizmo2DDrawList &out, const InstrumentView &view);

    static void paintPiano(Gizmo2DDrawList &out, const InstrumentView &view);

    static void paintKey(Gizmo2DDrawList &out, const InstrumentView &view, int key, const PianoRollBox &box);

  protected:
    InstrumentViewPainter();

    /**
    @param measurer measures the texts as the backend draws them
    */
    static void paintFrame(Gizmo2DDrawList &out, const InstrumentView &view,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

    //= Drawing ================================================================
    static void fill(Gizmo2DDrawList &out, const PianoRollBox &box, const ColorRgb &color);

    static void fillArea(Gizmo2DDrawList &out, double x, double y, double width, double height, const ColorRgb &color);

    static void frame(Gizmo2DDrawList &out, const PianoRollBox &box, double width, const ColorRgb &color);

    /**
    A text from its left side, centered on a height, without its last letters when it is wider than its place
    */
    static void addText(Gizmo2DDrawList &out, const java::String &text, double left, double middle, double width,
                        const ColorRgb &color, int fontSize, const InputGizmo2DPainter::TextMeasurer &measurer);

    static void addCenteredText(Gizmo2DDrawList &out, const java::String &text, const PianoRollBox &box,
                                const ColorRgb &color, int fontSize);

    static ColorRgb mix(const ColorRgb &first, const ColorRgb &second, double part);

    static bool isHovered(const InstrumentView &view, InstrumentViewPartKind kind, int index);

    /**
    A line of the diagram: a name and what it is
    */
    static void paintField(Gizmo2DDrawList &out, const PianoRollBox &box, const java::String &name,
                           const java::String &text, bool selected, bool pointed,
                           const InputGizmo2DPainter::TextMeasurer &measurer);
};

#endif
