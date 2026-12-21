#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceWave.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/FmInstrumentViewPainter.h"

namespace
{

/// The periods of the note in the plots of the waves, and the samples of each one
constexpr int TURNS = 2;
constexpr int SAMPLES_PER_TURN = 256;
/// The decibels from the top to the bottom of the plot of an envelope
constexpr double ENVELOPE_RANGE = 60.0;
constexpr double ARROW_HEAD = 5.0;
const ColorRgb MODULATOR(0.97, 0.66, 0.36);
const ColorRgb CARRIER(0.45, 0.70, 1.0);

} // namespace

FmInstrumentViewPainter::FmInstrumentViewPainter()
{
}

void FmInstrumentViewPainter::paint(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                    const InputGizmo2DPainter::TextMeasurer &measurer)
{
    paintFrame(out, view, measurer);
    paintDiagram(out, view, measurer);
}

void FmInstrumentViewPainter::paintArrow(Gizmo2DDrawList &out, double x0, double x1, double y, const ColorRgb &color)
{
    const double x[3] = {x1 - 2.0 * ARROW_HEAD, x1, x1 - 2.0 * ARROW_HEAD};
    const double heights[3] = {y - ARROW_HEAD, y, y + ARROW_HEAD};
    out.addOverlayLine(x0, y, x1 - ARROW_HEAD, y, color, 2.0);
    out.addOverlayPolygon(x, heights, 3, color);
}

void FmInstrumentViewPainter::paintDiagram(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                           const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(FmInstrumentSection::VOICE).getWidth() <= 0.0)
    {
        return;
    }
    const FmVoice &voice = view.getVoice();
    const FmVoiceMonitor &monitor = view.getMonitor();
    const FmVoiceWave wave = monitor.isActive() ? FmVoiceWave(voice, monitor.getModulatorLoss(),
                                                              monitor.getCarrierLoss(), TURNS, SAMPLES_PER_TURN)
                                                : FmVoiceWave::atTheTop(voice, TURNS, SAMPLES_PER_TURN);
    paintConnections(out, view, measurer);
    paintOperator(out, view, FmInstrumentSection::MODULATOR, voice.getModulator(), wave, measurer);
    paintOperator(out, view, FmInstrumentSection::CARRIER, voice.getCarrier(), wave, measurer);
    paintVoice(out, view, wave, measurer);
}

ColorRgb FmInstrumentViewPainter::colorOf(const FmInstrumentView &view, FmInstrumentSection section)
{
    const ColorRgb color = section == FmInstrumentSection::CARRIER ? CARRIER
                           : section == FmInstrumentSection::VOICE || section == FmInstrumentSection::KEY_OFFSET
                               ? SOUND
                               : MODULATOR;
    return view.isVoicePlayed() ? color : mix(color, PANEL, 0.55);
}

void FmInstrumentViewPainter::paintConnections(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                               const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox modulator = view.getColumnBox(FmInstrumentSection::MODULATOR);
    const PianoRollBox carrier = view.getColumnBox(FmInstrumentSection::CARRIER);
    const PianoRollBox sound = view.getColumnBox(FmInstrumentSection::VOICE);
    const PianoRollBox plot = view.getWaveBox(FmInstrumentSection::CARRIER);
    const double y = plot.getY() + 0.5 * plot.getHeight();
    const ColorRgb color = colorOf(view, FmInstrumentSection::MODULATOR);
    paintArrow(out, carrier.getRight(), sound.getX(), y, colorOf(view, FmInstrumentSection::CARRIER));
    if (view.getVoice().isAdditive())
    {
        const double low = modulator.getBottom() + 9.0;
        const double to = sound.getX() + 0.5 * sound.getWidth();
        const double from = modulator.getX() + 0.5 * modulator.getWidth();
        out.addOverlayLine(from, modulator.getBottom(), from, low, color, 2.0);
        out.addOverlayLine(from, low, to, low, color, 2.0);
        out.addOverlayLine(to, low, to, sound.getBottom() + ARROW_HEAD, color, 2.0);
        const double xs[3] = {to - ARROW_HEAD, to, to + ARROW_HEAD};
        const double ys[3] = {sound.getBottom() + 2.0 * ARROW_HEAD, sound.getBottom(),
                              sound.getBottom() + 2.0 * ARROW_HEAD};
        out.addOverlayPolygon(xs, ys, 3, color);
    }
    else
    {
        paintArrow(out, modulator.getRight(), carrier.getX(), y, color);
        addCenteredText(out, "phase",
                        PianoRollBox(modulator.getRight(), y - 18.0, carrier.getX() - modulator.getRight(), 12.0),
                        color, SMALL_FONT_SIZE);
    }
    paintFeedback(out, view, modulator, color, measurer);
}

void FmInstrumentViewPainter::paintFeedback(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            const PianoRollBox &modulator, const ColorRgb &color,
                                            const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getFeedbackBox();
    const int feedback = view.getVoice().getFeedback();
    const double y = box.getY() + 0.5 * box.getHeight();
    const java::String shortText =
        feedback == 0 ? java::String("no feedback") : java::String("feedback ") + java::String::valueOf(feedback);
    const java::String longText =
        feedback == 0 ? shortText
                      : shortText + " of " + java::String::valueOf(static_cast<int>(FmVoice::LAST_FEEDBACK));
    const bool fits = measurer.getTextWidth(longText, FONT_SIZE) < modulator.getWidth() - 40.0;
    const java::String text = fits ? longText : shortText;
    const double textWidth = measurer.getTextWidth(text, FONT_SIZE);
    const double left = modulator.getX() + 0.5 * (modulator.getWidth() - textWidth);
    if (feedback > 0)
    {
        const double front = modulator.getX() + 12.0;
        const double back = modulator.getRight() - 12.0;
        out.addOverlayLine(back, modulator.getY(), back, y, color, 2.0);
        out.addOverlayLine(back, y, java::Math::min(back, left + textWidth + 4.0), y, color, 2.0);
        out.addOverlayLine(java::Math::max(front, left - 4.0), y, front, y, color, 2.0);
        out.addOverlayLine(front, y, front, modulator.getY() - ARROW_HEAD, color, 2.0);
        const double xs[3] = {front - ARROW_HEAD, front, front + ARROW_HEAD};
        const double ys[3] = {modulator.getY() - 2.0 * ARROW_HEAD, modulator.getY(),
                              modulator.getY() - 2.0 * ARROW_HEAD};
        out.addOverlayPolygon(xs, ys, 3, color);
    }
    addText(out, text, left, y, textWidth,
            isSelected(view, FmInstrumentSection::FEEDBACK) ? WHITE
            : feedback == 0                                 ? DIM_TEXT
                                                            : color,
            FONT_SIZE, measurer);
    if (isSelected(view, FmInstrumentSection::FEEDBACK) || isPointed(view, FmInstrumentSection::FEEDBACK))
    {
        frame(out, PianoRollBox(left - 5.0, box.getY(), textWidth + 10.0, box.getHeight()), 1.0,
              isSelected(view, FmInstrumentSection::FEEDBACK) ? WHITE : DIM_TEXT);
    }
}

bool FmInstrumentViewPainter::isSelected(const FmInstrumentView &view, FmInstrumentSection section)
{
    return view.getSelected().isSection(section, view.getTab());
}

bool FmInstrumentViewPainter::isPointed(const FmInstrumentView &view, FmInstrumentSection section)
{
    const InstrumentViewPart &hovered = view.getHovered();
    return hovered.getKind() == InstrumentViewPartKind::DIAGRAM &&
           FmInstrumentPart::ofNumber(hovered.getIndex()).isSection(section, view.getTab());
}

void FmInstrumentViewPainter::paintColumn(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                          FmInstrumentSection section, const java::String &title,
                                          const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getColumnBox(section);
    const ColorRgb color = colorOf(view, section);
    fill(out, box, PANEL);
    addText(out, title, box.getX() + FmInstrumentView::GAP, box.getY() + 0.5 * FmInstrumentView::TITLE_HEIGHT,
            box.getWidth() - 2.0 * FmInstrumentView::GAP, color, FONT_SIZE, measurer);
    const bool selected = isSelected(view, section) && view.getSelected().getField() == FmInstrumentPart::NONE;
    frame(out, box, selected ? 2.0 : 1.0, selected ? WHITE : isPointed(view, section) ? color : mix(PANEL, color, 0.5));
}

void FmInstrumentViewPainter::paintOperator(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            FmInstrumentSection section, const FmOperator &data,
                                            const FmVoiceWave &wave, const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const bool first = section == FmInstrumentSection::MODULATOR;
    const ColorRgb color = colorOf(view, section);
    paintColumn(out, view, section, first ? "Modulator" : "Carrier", measurer);
    paintWave(out, view.getWaveBox(section), wave, section, 1.0, color);
    paintEnvelope(out, view, section, data, color, measurer);
    for (int i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        const bool selected = isSelected(view, section) && view.getSelected().getField() == i;
        const bool pointed = isPointed(view, section) &&
                             FmInstrumentPart::ofNumber(view.getHovered().getIndex()).getField() == i;
        paintField(out, view.getFieldBox(section, i), FmInstrumentView::getFieldTitle(i), view.getFieldText(section, i),
                   selected, pointed, measurer);
    }
}

void FmInstrumentViewPainter::paintVoice(Gizmo2DDrawList &out, const FmInstrumentView &view, const FmVoiceWave &wave,
                                         const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const FmInstrumentSection section = FmInstrumentSection::VOICE;
    const bool additive = view.getVoice().isAdditive();
    paintColumn(out, view, section, additive ? "Sound: both added" : "Sound: the carrier moved", measurer);
    paintWave(out, view.getWaveBox(section), wave, section, additive ? 2.0 : 1.0, colorOf(view, section));
    for (int i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        const java::String text = view.getSoundText(i);
        if (!text.isEmpty())
        {
            paintField(out, view.getFieldBox(section, i), "", text,
                       i == 1 && isSelected(view, FmInstrumentSection::KEY_OFFSET),
                       i == 1 && isPointed(view, FmInstrumentSection::KEY_OFFSET), measurer);
        }
    }
}

void FmInstrumentViewPainter::paintWave(Gizmo2DDrawList &out, const PianoRollBox &box, const FmVoiceWave &wave,
                                        FmInstrumentSection section, double limit, const ColorRgb &color)
{
    if (box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const double middle = box.getY() + 0.5 * box.getHeight();
    const double scale = (0.5 * box.getHeight() - 2.0) / limit;
    fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
    fillArea(out, box.getX() + 0.5 * box.getWidth(), box.getY(), 1.0, box.getHeight(), PANEL_LINE);
    double lastX = 0.0;
    double lastY = 0.0;
    for (int i = 0; i < wave.getSampleCount(); i++)
    {
        const double sample = section == FmInstrumentSection::MODULATOR ? wave.getModulator(i)
                              : section == FmInstrumentSection::CARRIER ? wave.getCarrier(i)
                                                                        : wave.getSound(i);
        const double x = box.getX() + box.getWidth() * i / (wave.getSampleCount() - 1);
        const double y = middle - sample * scale;
        if (i > 0)
        {
            out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
        }
        lastX = x;
        lastY = y;
    }
}

void FmInstrumentViewPainter::paintEnvelope(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            FmInstrumentSection section, const FmOperator &data, const ColorRgb &color,
                                            const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getEnvelopeBox(section);
    if (box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const double seconds = FmInstrumentView::PRESSED_SECONDS + FmInstrumentView::RELEASED_SECONDS;
    const double release = box.getX() + box.getWidth() * FmInstrumentView::PRESSED_SECONDS / seconds;
    fillArea(out, release, box.getY(), 1.0, box.getHeight(), PANEL_LINE);
    const int points = java::Math::max(2, static_cast<int>(java::Math::floor(box.getWidth())));
    const FmEnvelopeCurve curve =
        FmEnvelopeCurve(data, FmSynthesizer::frequencyOf(view.getPitch()), FmInstrumentView::PRESSED_SECONDS,
                        FmInstrumentView::RELEASED_SECONDS, points);
    double lastY = 0.0;
    for (int i = 0; i < points; i++)
    {
        const double y = heightOf(box, curve.getLoss(i));
        if (i > 0)
        {
            out.addOverlayLine(box.getX() + i - 1.0, lastY, box.getX() + i, y, color, 1.5);
        }
        lastY = y;
    }
    if (box.getHeight() >= 30.0)
    {
        addText(out, "released", release + 4.0, box.getY() + 8.0, box.getRight() - release - 6.0, FAINT_TEXT,
                SMALL_FONT_SIZE, measurer);
    }
    const FmVoiceMonitor &monitor = view.getMonitor();
    if (monitor.isActive())
    {
        const double moment = monitor.isReleased() ? FmInstrumentView::PRESSED_SECONDS + monitor.getReleasedSeconds()
                                                   : monitor.getPressedSeconds();
        const double limit = monitor.isReleased() ? seconds : FmInstrumentView::PRESSED_SECONDS;
        const double x = box.getX() + box.getWidth() * java::Math::min(limit, moment) / seconds;
        const double y = heightOf(box, section == FmInstrumentSection::MODULATOR ? monitor.getModulatorLoss()
                                                                                 : monitor.getCarrierLoss());
        fillArea(out, x, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
        fillArea(out, java::Math::min(x, box.getRight() - 3.0) - 3.0, y - 3.0, 6.0, 6.0, WHITE);
    }
}

double FmInstrumentViewPainter::heightOf(const PianoRollBox &box, double loss)
{
    return box.getY() + 2.0 + (box.getHeight() - 4.0) * java::Math::min(1.0, loss / ENVELOPE_RANGE);
}
