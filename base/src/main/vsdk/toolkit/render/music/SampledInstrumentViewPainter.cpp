#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/sampledsynthesis/SampledInstrumentView.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"
#include "vsdk/toolkit/media/music/synthesis/SampledRegion.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/SampledInstrumentViewPainter.h"

namespace
{

/// The decibels from the top to the bottom of the plot of the envelope
constexpr double ENVELOPE_RANGE = 60.0;
constexpr double FULL_SCALE = 32768.0;
/// The turns of the loop in its plot
constexpr double LOOP_TURNS = 2.0;
constexpr double TALL_PLOT = 30.0;
constexpr double NOTE_WIDTH = 34.0;
const ColorRgb RECORDING(0.97, 0.66, 0.36);
const ColorRgb LOOP(0.26, 0.21, 0.16);
const ColorRgb ALONG(0.45, 0.70, 1.0);

} // namespace

SampledInstrumentViewPainter::SampledInstrumentViewPainter()
{
}

void SampledInstrumentViewPainter::paint(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                                         const InputGizmo2DPainter::TextMeasurer &measurer)
{
    paintFrame(out, view, measurer);
    const SampledRegion *shown = view.getRegion();
    if (view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(0).getWidth() <= 0.0)
    {
        return;
    }
    if (shown == nullptr)
    {
        addCenteredText(out, view.getMissingText(), view.getDiagramBox(), DIM_TEXT, FONT_SIZE);
        return;
    }
    const SampledRegion &region = *shown;
    paintRegions(out, view, measurer);
    for (int i = 0; i < SampledInstrumentView::COLUMNS; i++)
    {
        paintColumn(out, view, i, measurer);
    }
    paintRecording(out, view, region, measurer);
    paintEnvelope(out, view, region, measurer);
    paintOscillation(out, view.getTremoloBox(), region.getTremolo(), true, measurer);
    paintOscillation(out, view.getVibratoBox(), region.getVibrato(), false, measurer);
    paintHeard(out, view, region, measurer);
}

bool SampledInstrumentViewPainter::isSelected(const SampledInstrumentView &view, SampledInstrumentSection section)
{
    return view.getSelected().getSection() == section && view.getSelected().getRegion() == view.getRegionIndex();
}

bool SampledInstrumentViewPainter::isPointed(const SampledInstrumentView &view, SampledInstrumentSection section)
{
    return isHovered(view, InstrumentViewPartKind::DIAGRAM,
                     SampledInstrumentPart(section, view.getRegionIndex()).getNumber());
}

ColorRgb SampledInstrumentViewPainter::colorOf(int column)
{
    return column == SampledInstrumentView::RECORDING  ? RECORDING
           : column == SampledInstrumentView::ENVELOPE ? ALONG
                                                       : SOUND;
}

bool SampledInstrumentViewPainter::isDrawn(const PianoRollBox &box)
{
    return box.getHeight() >= SMALLEST_PLOT && box.getWidth() >= SMALLEST_PLOT;
}

void SampledInstrumentViewPainter::paintRegions(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                                                const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const SampledInstrument &instrument = *view.getInstrument();
    const PianoRollBox place = view.getRegionsBox();
    fill(out, place, PANEL);
    for (int i = 0; i < instrument.getRegionCount(); i++)
    {
        const PianoRollBox box = view.getRegionBox(i);
        const bool shown = i == view.getRegionIndex();
        const bool pointed = isHovered(view, InstrumentViewPartKind::DIAGRAM,
                                       SampledInstrumentPart(SampledInstrumentSection::REGION, i).getNumber());
        fill(out, box,
             shown     ? mix(PANEL, RECORDING, 0.65)
             : pointed ? HOVERED_BUTTON
                       : BUTTON);
        frame(out, box, 1.0, shown && isSelected(view, SampledInstrumentSection::REGION) ? WHITE : BACKGROUND);
        if (box.getWidth() >= NOTE_WIDTH)
        {
            const double root = java::Math::floor(instrument.getRegion(i).getRootPitch() + 0.5);
            addText(out, GeneralMidi::getNoteName(static_cast<int>(java::Math::max(0.0, root))), box.getX() + 5.0,
                    box.getY() + 0.5 * box.getHeight(), box.getWidth() - 8.0, shown ? WHITE : DIM_TEXT,
                    SMALL_FONT_SIZE, measurer);
        }
    }
    fillArea(out, view.getPitchX(view.getShownKey()), place.getY(), 2.0, place.getHeight(),
             view.isMonitorActive() ? SOUND : DIM_TEXT);
}

void SampledInstrumentViewPainter::paintColumn(Gizmo2DDrawList &out, const SampledInstrumentView &view, int column,
                                               const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getColumnBox(column);
    fill(out, box, PANEL);
    addText(out, SampledInstrumentView::getColumnTitle(column), box.getX() + SampledInstrumentView::GAP,
            box.getY() + 0.5 * SampledInstrumentView::TITLE_HEIGHT, box.getWidth() - 2.0 * SampledInstrumentView::GAP,
            colorOf(column), FONT_SIZE, measurer);
    frame(out, box, 1.0, mix(PANEL, colorOf(column), 0.5));
    for (int i = 0; i < SampledInstrumentView::LINES; i++)
    {
        const SampledInstrumentSection section = SampledInstrumentView::getLineSection(column, i);
        const bool ofRegion = section == SampledInstrumentSection::REGION;
        paintField(out, view.getLineBox(column, i), SampledInstrumentView::getLineTitle(column, i),
                   view.getLineText(column, i), !ofRegion && isSelected(view, section),
                   !ofRegion && isPointed(view, section), measurer);
    }
}

void SampledInstrumentViewPainter::paintPlotName(Gizmo2DDrawList &out, const PianoRollBox &box, double left,
                                                 const java::String &name,
                                                 const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (box.getHeight() >= TALL_PLOT)
    {
        addText(out, name, left + 4.0, box.getY() + 8.0, box.getRight() - left - 6.0, DIM_TEXT, SMALL_FONT_SIZE,
                measurer);
    }
}

void SampledInstrumentViewPainter::paintRecording(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                                                  const SampledRegion &region,
                                                  const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox whole = view.getSamplesBox();
    if (!isDrawn(whole))
    {
        return;
    }
    const double frames = static_cast<double>(region.getSamples().size());
    const double loopLeft = whole.getX() + whole.getWidth() * region.getLoopStart() / frames;
    fill(out, whole, BACKGROUND);
    if (region.hasLoop())
    {
        fillArea(out, loopLeft, whole.getY(),
                 whole.getX() + whole.getWidth() * region.getLoopEnd() / frames - loopLeft, whole.getHeight(), LOOP);
    }
    paintSamples(out, whole, region, 0.0, frames, 1.0, RECORDING);
    const SampledVoiceMonitor &monitor = view.getMonitor();
    if (monitor.isActive())
    {
        const double x =
            whole.getX() + whole.getWidth() * region.getPlayedFrame(static_cast<int>(monitor.getPosition())) / frames;
        fillArea(out, java::Math::min(x, whole.getRight() - 1.0), whole.getY(), 1.0, whole.getHeight(), WHITE);
    }
    const PianoRollBox part = view.getLoopBox();
    fill(out, part, region.hasLoop() ? LOOP : BACKGROUND);
    paintSamples(out, part, region, region.hasLoop() ? region.getLoopStart() : 0.0,
                 region.hasLoop() ? LOOP_TURNS * region.getLoopLength()
                                  : SampledInstrumentView::START_SECONDS * region.getSampleRate(),
                 1.0, RECORDING);
    paintPlotName(out, part, part.getX(), region.hasLoop() ? "the loop, twice" : "the start", measurer);
}

void SampledInstrumentViewPainter::paintSamples(Gizmo2DDrawList &out, const PianoRollBox &box,
                                                const SampledRegion &region, double firstFrame, double frames,
                                                double loudness, const ColorRgb &color)
{
    const double middle = box.getY() + 0.5 * box.getHeight();
    const double scale = (0.5 * box.getHeight() - 1.0) * loudness / FULL_SCALE;
    fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
    const int columns = static_cast<int>(java::Math::floor(box.getWidth()));
    double lastX = 0.0;
    double lastY = 0.0;
    for (int i = 0; i < columns; i++)
    {
        const int from = static_cast<int>(firstFrame + frames * i / columns);
        const int to = java::Math::max(from + 1, static_cast<int>(firstFrame + frames * (i + 1) / columns));
        int lowest = region.getPlayedSample(from);
        int highest = lowest;
        for (int frame = from + 1; frame < to; frame++)
        {
            const int sample = region.getPlayedSample(frame);
            lowest = java::Math::min(lowest, sample);
            highest = java::Math::max(highest, sample);
        }
        const double x = box.getX() + i;
        if (frames > 2.0 * columns)
        {
            fillArea(out, x, middle - highest * scale, 1.0, java::Math::max(1.0, (highest - lowest) * scale), color);
            continue;
        }
        const double y = middle - highest * scale;
        if (i > 0)
        {
            out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
        }
        lastX = x;
        lastY = y;
    }
}

double SampledInstrumentViewPainter::heightOf(const PianoRollBox &box, double loss)
{
    return box.getY() + 2.0 + (box.getHeight() - 4.0) * java::Math::min(1.0, loss / ENVELOPE_RANGE);
}

void SampledInstrumentViewPainter::paintEnvelope(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                                                 const SampledRegion &region,
                                                 const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getEnvelopeBox();
    if (!isDrawn(box))
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const double pressed = SampledInstrumentView::PRESSED_SECONDS;
    const double seconds = pressed + SampledInstrumentView::RELEASED_SECONDS;
    const double release = box.getX() + box.getWidth() * pressed / seconds;
    fillArea(out, release, box.getY(), 1.0, box.getHeight(), PANEL_LINE);
    const int points = java::Math::max(2, static_cast<int>(java::Math::floor(box.getWidth())));
    const SampledEnvelopeCurve curve(region.getEnvelope(), pressed, SampledInstrumentView::RELEASED_SECONDS,
                                     SampledVoiceMonitor::endsWithKey(region, view.isPercussion()), points);
    for (int i = 1; i < points; i++)
    {
        out.addOverlayLine(box.getX() + i - 1.0, heightOf(box, curve.getLoss(i - 1)), box.getX() + i,
                           heightOf(box, curve.getLoss(i)), ALONG, 1.5);
    }
    paintPlotName(out, box, release, "released", measurer);
    const SampledVoiceMonitor &monitor = view.getMonitor();
    if (monitor.isActive())
    {
        const double moment = monitor.isReleased()
                                  ? java::Math::min(seconds, pressed + monitor.getReleasedSeconds())
                                  : java::Math::min(pressed, monitor.getPressedSeconds());
        const double x = box.getX() + box.getWidth() * moment / seconds;
        fillArea(out, x, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
        fillArea(out, java::Math::min(x, box.getRight() - 3.0) - 3.0, heightOf(box, monitor.getLoss()) - 3.0, 6.0,
                 6.0, WHITE);
    }
}

void SampledInstrumentViewPainter::paintOscillation(Gizmo2DDrawList &out, const PianoRollBox &box,
                                                    const SampledOscillation &oscillation, bool tremolo,
                                                    const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (!isDrawn(box))
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const double middle = box.getY() + 0.5 * box.getHeight();
    fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
    const int points = java::Math::max(2, static_cast<int>(java::Math::floor(box.getWidth())));
    double lastY = middle;
    for (int i = 0; !oscillation.isStill() && i < points; i++)
    {
        const double value = oscillation.valueAt(SampledInstrumentView::OSCILLATION_SECONDS * i / (points - 1));
        const double y = middle - value * (0.35 * box.getHeight());
        if (i > 0)
        {
            out.addOverlayLine(box.getX() + i - 1.0, lastY, box.getX() + i, y, ALONG, 1.5);
        }
        lastY = y;
    }
    paintPlotName(out, box, box.getX(),
                  java::String(oscillation.isStill() ? "no " : "") + (tremolo ? "tremolo" : "vibrato"), measurer);
}

void SampledInstrumentViewPainter::paintHeard(Gizmo2DDrawList &out, const SampledInstrumentView &view,
                                              const SampledRegion &region,
                                              const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getHeardBox();
    if (!isDrawn(box))
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const SampledVoiceMonitor &monitor = view.getMonitor();
    const double loudness = monitor.isActive() ? java::Math::pow(10.0, -monitor.getLoss() / 20.0) : 1.0;
    paintSamples(out, box, region, monitor.isActive() ? monitor.getPosition() : region.getLoopStart(),
                 SampledInstrumentView::HEARD_SECONDS * SampledVoiceMonitor::speedOf(region, view.getShownKey()),
                 loudness, view.isMonitorActive() ? SOUND : mix(PANEL, SOUND, 0.6));
    paintPlotName(out, box, box.getX(),
                  java::String::valueOf(java::Math::round(1000.0 * SampledInstrumentView::HEARD_SECONDS)) + " ms",
                  measurer);
}
