#ifndef __VSDK_SAMPLED_INSTRUMENT_VIEW_PAINTER__
#define __VSDK_SAMPLED_INSTRUMENT_VIEW_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/InstrumentViewPainter.h"

class Gizmo2DDrawList;
class PianoRollBox;
class SampledInstrumentView;
class SampledOscillation;
class SampledRegion;

/**
Draws a `SampledInstrumentView`. What was recorded is orange, with its loop over a lighter place, how it changes along
the note is blue, and what is heard is green; the part selected has a white frame.

C++ port of Java's `vsdk.toolkit.render.music.SampledInstrumentViewPainter`.
*/
class SampledInstrumentViewPainter : public InstrumentViewPainter
{
  private:
    SampledInstrumentViewPainter();

    static bool isSelected(const SampledInstrumentView &view, SampledInstrumentSection section);

    static bool isPointed(const SampledInstrumentView &view, SampledInstrumentSection section);

    static ColorRgb colorOf(int column);

    static bool isDrawn(const PianoRollBox &box);

    /**
    The regions over their keys, with the one shown in orange, and the key shown as a line
    */
    static void paintRegions(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                             const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    The box of a column, its title and its lines
    */
    static void paintColumn(Gizmo2DDrawList &out, const SampledInstrumentView &view, int column,
                            const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintPlotName(Gizmo2DDrawList &out, const PianoRollBox &box, double left, const java::String &name,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    //= The recording ==========================================================
    static void paintRecording(Gizmo2DDrawList &out, const SampledInstrumentView &view, const SampledRegion &region,
                               const InputGizmo2DPainter::TextMeasurer &measurer);

    /**
    Some frames of a region as they are played: a line when they have room, and else what each pixel goes through
    @param loudness the part of it that is heard
    */
    static void paintSamples(Gizmo2DDrawList &out, const PianoRollBox &box, const SampledRegion &region,
                             double firstFrame, double frames, double loudness, const ColorRgb &color);

    //= Along the note =========================================================
    static double heightOf(const PianoRollBox &box, double loss);

    static void paintEnvelope(Gizmo2DDrawList &out, const SampledInstrumentView &view, const SampledRegion &region,
                              const InputGizmo2DPainter::TextMeasurer &measurer);

    static void paintOscillation(Gizmo2DDrawList &out, const PianoRollBox &box, const SampledOscillation &oscillation,
                                 bool tremolo, const InputGizmo2DPainter::TextMeasurer &measurer);

    //= The sound ==============================================================
    /**
    Some milliseconds of the note of the key shown, at its pitch: from the moment that is heard, at its loudness, or
    from the loop when no note plays
    */
    static void paintHeard(Gizmo2DDrawList &out, const SampledInstrumentView &view, const SampledRegion &region,
                           const InputGizmo2DPainter::TextMeasurer &measurer);

  public:
    /**
    @param measurer measures the texts as the backend draws them
    */
    static void paint(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                      const InputGizmo2DPainter::TextMeasurer &measurer);
};

#endif
