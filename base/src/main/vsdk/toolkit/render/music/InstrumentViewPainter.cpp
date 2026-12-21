#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/InstrumentViewPainter.h"

constexpr int InstrumentViewPainter::FONT_SIZE;
constexpr int InstrumentViewPainter::SMALL_FONT_SIZE;
constexpr double InstrumentViewPainter::FULL_SAMPLE;
constexpr double InstrumentViewPainter::SMALLEST_PLOT;
const ColorRgb InstrumentViewPainter::BACKGROUND(0.08, 0.085, 0.10);
const ColorRgb InstrumentViewPainter::PANEL(0.16, 0.17, 0.20);
const ColorRgb InstrumentViewPainter::PANEL_LINE(0.28, 0.30, 0.35);
const ColorRgb InstrumentViewPainter::BUTTON(0.27, 0.29, 0.34);
const ColorRgb InstrumentViewPainter::HOVERED_BUTTON(0.36, 0.39, 0.46);
const ColorRgb InstrumentViewPainter::EMPTY_BUTTON(0.20, 0.21, 0.24);
const ColorRgb InstrumentViewPainter::ACTIVE(0.36, 0.78, 0.89);
const ColorRgb InstrumentViewPainter::TEXT(0.90, 0.91, 0.93);
const ColorRgb InstrumentViewPainter::DIM_TEXT(0.62, 0.65, 0.70);
const ColorRgb InstrumentViewPainter::FAINT_TEXT(0.38, 0.40, 0.45);
const ColorRgb InstrumentViewPainter::DARK_TEXT(0.08, 0.09, 0.11);
const ColorRgb InstrumentViewPainter::WHITE(1.0, 1.0, 1.0);
const ColorRgb InstrumentViewPainter::WHITE_KEY(0.92, 0.92, 0.90);
const ColorRgb InstrumentViewPainter::BLACK_KEY(0.12, 0.12, 0.13);
const ColorRgb InstrumentViewPainter::SOUND(0.52, 0.88, 0.56);

InstrumentViewPainter::InstrumentViewPainter()
{
}

void InstrumentViewPainter::paintFrame(Gizmo2DDrawList &out, const InstrumentView &view,
                                       const InputGizmo2DPainter::TextMeasurer &measurer)
{
    fillArea(out, 0.0, 0.0, view.getWidth(), view.getHeight(), BACKGROUND);
    paintList(out, view, measurer);
    paintInstrumentBar(out, view, measurer);
    paintPianoBar(out, view, measurer);
    paintSound(out, view);
    paintPiano(out, view);
}

void InstrumentViewPainter::fill(Gizmo2DDrawList &out, const PianoRollBox &box, const ColorRgb &color)
{
    if (box.getWidth() > 0.0 && box.getHeight() > 0.0)
    {
        out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
    }
}

void InstrumentViewPainter::fillArea(Gizmo2DDrawList &out, double x, double y, double width, double height,
                                     const ColorRgb &color)
{
    fill(out, PianoRollBox(x, y, width, height), color);
}

void InstrumentViewPainter::frame(Gizmo2DDrawList &out, const PianoRollBox &box, double width, const ColorRgb &color)
{
    fillArea(out, box.getX(), box.getY(), box.getWidth(), width, color);
    fillArea(out, box.getX(), box.getBottom() - width, box.getWidth(), width, color);
    fillArea(out, box.getX(), box.getY(), width, box.getHeight(), color);
    fillArea(out, box.getRight() - width, box.getY(), width, box.getHeight(), color);
}

void InstrumentViewPainter::addText(Gizmo2DDrawList &out, const java::String &text, double left, double middle,
                                    double width, const ColorRgb &color, int fontSize,
                                    const InputGizmo2DPainter::TextMeasurer &measurer)
{
    java::String shown = text;
    int length = text.length();
    while (length > 0 && measurer.getTextWidth(shown, fontSize) > width)
    {
        length--;
        shown = text.substring(0, length) + "...";
    }
    if (length > 0)
    {
        out.addOverlayLabel(left + 0.5 * measurer.getTextWidth(shown, fontSize), middle, shown, color, fontSize,
                            Gizmo2DDrawList::Alignment::CENTER);
    }
}

void InstrumentViewPainter::addCenteredText(Gizmo2DDrawList &out, const java::String &text, const PianoRollBox &box,
                                            const ColorRgb &color, int fontSize)
{
    out.addOverlayLabel(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight(), text, color, fontSize,
                        Gizmo2DDrawList::Alignment::CENTER);
}

ColorRgb InstrumentViewPainter::mix(const ColorRgb &first, const ColorRgb &second, double part)
{
    return ColorRgb(first.r() + (second.r() - first.r()) * part, first.g() + (second.g() - first.g()) * part,
                    first.b() + (second.b() - first.b()) * part);
}

bool InstrumentViewPainter::isHovered(const InstrumentView &view, InstrumentViewPartKind kind, int index)
{
    return view.getHovered().getKind() == kind && view.getHovered().getIndex() == index;
}

void InstrumentViewPainter::paintButton(Gizmo2DDrawList &out, const InstrumentView &view,
                                        InstrumentViewPartKind kind, const java::String &text, bool active)
{
    const PianoRollBox box = view.getButtonBox(kind);
    fill(out, box, active ? ACTIVE : isHovered(view, kind, -1) ? HOVERED_BUTTON : BUTTON);
    addCenteredText(out, text, box, active ? DARK_TEXT : TEXT, FONT_SIZE);
}

void InstrumentViewPainter::paintField(Gizmo2DDrawList &out, const PianoRollBox &box, const java::String &name,
                                       const java::String &text, bool selected, bool pointed,
                                       const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (pointed)
    {
        fill(out, box, HOVERED_BUTTON);
    }
    const double middle = box.getY() + 0.5 * box.getHeight();
    const double nameWidth = name.isEmpty() ? 0.0 : java::Math::min(0.5 * box.getWidth(), 88.0);
    addText(out, name, box.getX() + 4.0, middle, nameWidth - 4.0, DIM_TEXT, SMALL_FONT_SIZE, measurer);
    addText(out, text, box.getX() + 4.0 + nameWidth, middle, box.getWidth() - nameWidth - 8.0, TEXT, SMALL_FONT_SIZE,
            measurer);
    if (selected)
    {
        frame(out, box, 1.0, WHITE);
    }
}

void InstrumentViewPainter::paintInstrumentBar(Gizmo2DDrawList &out, const InstrumentView &view,
                                               const InputGizmo2DPainter::TextMeasurer &measurer)
{
    fillArea(out, 0.0, 0.0, view.getWidth(), InstrumentView::BAR_HEIGHT, PANEL);
    paintButton(out, view, InstrumentViewPartKind::PROGRAMS, "Programs", !view.isPercussion());
    paintButton(out, view, InstrumentViewPartKind::PERCUSSIONS, "Percussion", view.isPercussion());
    paintButton(out, view, InstrumentViewPartKind::PREVIOUS, "<", false);
    paintButton(out, view, InstrumentViewPartKind::NEXT, ">", false);
    for (int i = 0; i < view.getTabCount(); i++)
    {
        const PianoRollBox box = view.getTabBox(i);
        const bool active = view.getTab() == i;
        const bool played = view.isTabPlayed(i);
        fill(out, box,
             active                                            ? ACTIVE
             : isHovered(view, InstrumentViewPartKind::TAB, i) ? HOVERED_BUTTON
             : played                                          ? BUTTON
                                                               : EMPTY_BUTTON);
        addCenteredText(out, view.getTabText(i), box,
                        active   ? DARK_TEXT
                        : played ? TEXT
                                 : FAINT_TEXT,
                        FONT_SIZE);
    }
    const double left = view.getButtonBox(InstrumentViewPartKind::NEXT).getRight() + 2.0 * InstrumentView::GAP;
    addText(out, view.getInstrumentTitle(), left, 0.5 * InstrumentView::BAR_HEIGHT,
            view.getTabBox(0).getX() - left - InstrumentView::GAP, TEXT, FONT_SIZE, measurer);
}

void InstrumentViewPainter::paintList(Gizmo2DDrawList &out, const InstrumentView &view,
                                      const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox list = view.getListBox();
    fill(out, list, PANEL);
    for (int i = view.getFirstRow(); i < view.getListSize(); i++)
    {
        const int index = view.getListStart() + i;
        const PianoRollBox row = view.getRowBox(index);
        if (row.getBottom() > list.getBottom())
        {
            break;
        }
        const bool shown = index == view.getInstrumentIndex();
        if (shown || isHovered(view, InstrumentViewPartKind::INSTRUMENT, index))
        {
            fill(out, row, shown ? ACTIVE : HOVERED_BUTTON);
        }
        addText(out, view.getInstrumentText(index), row.getX() + InstrumentView::GAP,
                row.getY() + 0.5 * row.getHeight(), row.getWidth() - 2.0 * InstrumentView::GAP,
                shown ? DARK_TEXT : TEXT, FONT_SIZE, measurer);
    }
    fill(out, view.getListScrollBox(), EMPTY_BUTTON);
    const PianoRollBox thumb = view.getListThumbBox();
    fillArea(out, thumb.getX() + 2.0, thumb.getY() + 1.0, thumb.getWidth() - 4.0, thumb.getHeight() - 2.0,
             isHovered(view, InstrumentViewPartKind::LIST_SCROLL, -1) ? DIM_TEXT : FAINT_TEXT);
}

void InstrumentViewPainter::paintPianoBar(Gizmo2DDrawList &out, const InstrumentView &view,
                                          const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const double top = view.getMiddle();
    const double middle = top + 0.5 * InstrumentView::BAR_HEIGHT;
    fillArea(out, 0.0, top, view.getWidth(), InstrumentView::BAR_HEIGHT, PANEL);
    fillArea(out, 0.0, top, view.getWidth(), 1.0, PANEL_LINE);
    paintButton(out, view, InstrumentViewPartKind::OCTAVE_DOWN, "<", false);
    paintButton(out, view, InstrumentViewPartKind::OCTAVE_UP, ">", false);
    const double left = view.getButtonBox(InstrumentViewPartKind::OCTAVE_UP).getRight() + InstrumentView::GAP;
    addText(out, "Z plays " + GeneralMidi::getNoteName(view.getTypingOctave()), left, middle, 80.0, TEXT, FONT_SIZE,
            measurer);
    addText(out, view.describe(), left + 86.0, middle, view.getWidth() - left - 86.0 - InstrumentView::GAP, DIM_TEXT,
            FONT_SIZE, measurer);
}

void InstrumentViewPainter::paintSound(Gizmo2DDrawList &out, const InstrumentView &view)
{
    const PianoRollBox box = view.getSoundBox();
    if (box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    const double middle = box.getY() + 0.5 * box.getHeight();
    fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
    const double *wave = view.getWave();
    const int first = view.getFirstShownSample();
    const double scale = (0.5 * box.getHeight() - 2.0) / FULL_SAMPLE;
    double lastX = 0.0;
    double lastY = 0.0;
    for (int i = 0; i < InstrumentView::SHOWN_SAMPLES; i++)
    {
        const double sample = java::Math::max(-FULL_SAMPLE, java::Math::min(FULL_SAMPLE, wave[first + i]));
        const double x = box.getX() + box.getWidth() * i / (InstrumentView::SHOWN_SAMPLES - 1);
        const double y = middle - sample * scale;
        if (i > 0)
        {
            out.addOverlayLine(lastX, lastY, x, y, SOUND, 1.5);
        }
        lastX = x;
        lastY = y;
    }
}

void InstrumentViewPainter::paintPiano(Gizmo2DDrawList &out, const InstrumentView &view)
{
    const PianoKeyboard keyboard = view.getKeyboard();
    if (keyboard.getBox().getHeight() < SMALLEST_PLOT || keyboard.getBox().getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    for (int pass = 0; pass < 2; pass++)
    {
        for (int key = keyboard.getFirstKey(); key <= keyboard.getLastKey(); key++)
        {
            if (GeneralMidi::isBlackKey(key) == (pass == 1))
            {
                paintKey(out, view, key, keyboard.getKeyBox(key));
            }
        }
    }
}

void InstrumentViewPainter::paintKey(Gizmo2DDrawList &out, const InstrumentView &view, int key,
                                     const PianoRollBox &box)
{
    const bool black = GeneralMidi::isBlackKey(key);
    ColorRgb color = black ? BLACK_KEY : WHITE_KEY;
    if (!view.hasSound(key))
    {
        color = mix(color, FAINT_TEXT, 0.7);
    }
    else if (view.isSounding(key))
    {
        color = SOUND;
    }
    else if (view.isPercussion() && key == view.getPercussionKey())
    {
        color = ACTIVE;
    }
    else if (isHovered(view, InstrumentViewPartKind::KEY, key))
    {
        color = mix(color, ACTIVE, 0.35);
    }
    fill(out, box, color);
    if (!black)
    {
        fillArea(out, box.getRight() - 1.0, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
    }
    const java::String letter = view.getTypingLetter(key);
    if (!letter.isEmpty() && box.getHeight() > 40.0 && box.getWidth() >= 8.0)
    {
        addCenteredText(out, letter, PianoRollBox(box.getX(), box.getBottom() - 30.0, box.getWidth(), 12.0),
                        view.isSounding(key) || !black ? DARK_TEXT : DIM_TEXT, SMALL_FONT_SIZE);
    }
    if (key % 12 == 0 && box.getHeight() > 24.0)
    {
        addCenteredText(out, GeneralMidi::getNoteName(key),
                        PianoRollBox(box.getX(), box.getBottom() - 15.0, box.getWidth(), 12.0), DARK_TEXT,
                        SMALL_FONT_SIZE);
    }
}
