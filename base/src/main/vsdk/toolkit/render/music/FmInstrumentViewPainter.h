#ifndef __VSDK_FM_INSTRUMENT_VIEW_PAINTER__
#define __VSDK_FM_INSTRUMENT_VIEW_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/InstrumentViewPainter.h"

class FmInstrumentView;
class FmOperator;
class FmVoiceWave;
class Gizmo2DDrawList;
class PianoRollBox;

/**
Draws an `FmInstrumentView`. What is of the modulator is orange, what is of the carrier is blue, and what is heard is
green; the part selected has a white frame, and a voice that the instrument does not play is pale.

C++ port of Java's `vsdk.toolkit.render.music.FmInstrumentViewPainter`.
*/
class FmInstrumentViewPainter : public InstrumentViewPainter
{
  private:
    FmInstrumentViewPainter();

    static void paintArrow(Gizmo2DDrawList &out, double x0, double x1, double y, const ColorRgb &color);

    //= The diagram ============================================================
    static void paintDiagram(Gizmo2DDrawList &out, const FmInstrumentView &view,
                             const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The color of a section, paler when its voice is not played
    */
    static ColorRgb colorOf(const FmInstrumentView &view, FmInstrumentSection section);

    /**
    What the modulator does: it moves its own phase, over it, and either the one of the carrier, by the arrow between
    them, or nothing more, and then it goes under the carrier to the sound
    */
    static void paintConnections(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                 const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintFeedback(Gizmo2DDrawList &out, const FmInstrumentView &view, const PianoRollBox &modulator,
                              const ColorRgb &color, const InputGizmo2DPainter::TextMeasurer &measurer);

    static bool isSelected(const FmInstrumentView &view, FmInstrumentSection section);

    static bool isPointed(const FmInstrumentView &view, FmInstrumentSection section);

    /**
    The box of a column with its title, framed in white when it is selected and no register of it is
    */
    static void paintColumn(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentSection section,
                            const java::String &title, const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintOperator(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentSection section,
                              const FmOperator &data, const FmVoiceWave &wave,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintVoice(Gizmo2DDrawList &out, const FmInstrumentView &view, const FmVoiceWave &wave,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    @param section MODULATOR, CARRIER or VOICE, for the sound
    @param limit the sample that reaches the side of the plot
    */
    static void paintWave(Gizmo2DDrawList &out, const PianoRollBox &box, const FmVoiceWave &wave,
                          FmInstrumentSection section, double limit, const ColorRgb &color);

    /**
    The loudness of an operator in a note of a second, in decibels, and the moment of the note that plays
    */
    static void paintEnvelope(Gizmo2DDrawList &out, const FmInstrumentView &view, FmInstrumentSection section,
                              const FmOperator &data, const ColorRgb &color,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    static double heightOf(const PianoRollBox &box, double loss);

  public:
    /**
    @param measurer measures the texts as the backend draws them
    */
    static void paint(Gizmo2DDrawList &out, const FmInstrumentView &view,
                      const InputGizmo2DPainter::TextMeasurer &measurer);
};

#endif
