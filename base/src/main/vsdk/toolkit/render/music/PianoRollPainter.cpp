#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRoll.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/music/PianoRollPainter.h"

namespace
{

constexpr int FONT_SIZE = 12;
constexpr int SMALL_FONT_SIZE = 10;
constexpr double PIANO_WIDTH = PianoRoll::PIANO_WIDTH;
/// The pixels between two marks of the ruler, at least
constexpr double RULER_STEP = 64.0;
/// The height of a key from which its name is drawn
constexpr double NAMED_KEY_SIZE = 9.0;
/// The size of a key from which the names of the notes are in the piano of the vertical layout
constexpr double LETTERED_KEY_SIZE = 8.0;
constexpr double POINTER_TEXT_HEIGHT = 20.0;
constexpr double CHECK_SIZE = 14.0;
const ColorRgb PANEL(0.16, 0.17, 0.20);
const ColorRgb PANEL_LINE(0.28, 0.30, 0.35);
const ColorRgb BUTTON(0.27, 0.29, 0.34);
const ColorRgb HOVERED_BUTTON(0.36, 0.39, 0.46);
const ColorRgb EMPTY_BUTTON(0.20, 0.21, 0.24);
const ColorRgb ACTIVE(0.36, 0.78, 0.89);
const ColorRgb MUTED(0.93, 0.47, 0.42);
const ColorRgb SOLOED(0.96, 0.82, 0.36);
const ColorRgb TEXT(0.90, 0.91, 0.93);
const ColorRgb DIM_TEXT(0.62, 0.65, 0.70);
const ColorRgb FAINT_TEXT(0.38, 0.40, 0.45);
const ColorRgb DARK_TEXT(0.08, 0.09, 0.11);
const ColorRgb WHITE_ROW(0.105, 0.11, 0.13);
const ColorRgb BLACK_ROW(0.08, 0.085, 0.10);
const ColorRgb GRID(0.17, 0.18, 0.21);
const ColorRgb OCTAVE_LINE(0.22, 0.23, 0.27);
const ColorRgb WHITE(1.0, 1.0, 1.0);
const ColorRgb WHITE_KEY(0.92, 0.92, 0.90);
const ColorRgb BLACK_KEY(0.12, 0.12, 0.13);
constexpr int STEP_COUNT = 12;
const double STEPS[STEP_COUNT] = {0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0};

} // namespace

void PianoRollPainter::paint(Gizmo2DDrawList &out, const PianoRoll &roll,
                             const InputGizmo2DPainter::TextMeasurer &measurer)
{
    paintRows(out, roll);
    paintNotes(out, roll);
    paintMarkers(out, roll);
    if (roll.isVertical())
    {
        paintUprightRuler(out, roll, measurer);
        paintPiano(out, roll);
    }
    else
    {
        paintPosition(out, roll);
        paintRuler(out, roll);
        paintKeys(out, roll, measurer);
    }
    paintScrollBar(out, roll, PianoRollPartKind::TIME_SCROLL);
    paintScrollBar(out, roll, PianoRollPartKind::KEY_SCROLL);
    paintCorners(out, roll, measurer);
    paintRollBar(out, roll, measurer);
    paintMixer(out, roll, measurer);
    paintTrackBar(out, roll, measurer);
    paintPointerText(out, roll, measurer);
}

void PianoRollPainter::paintCorners(Gizmo2DDrawList &out, const PianoRoll &roll,
                                    const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox notes = roll.getNotesBox();
    fillArea(out, 0.0, notes.getBottom(), notes.getX(), roll.getHeight() - notes.getBottom(), PANEL);
    if (!roll.isVertical())
    {
        addText(out, "events", PianoRoll::GAP, notes.getBottom() + 0.5 * PianoRoll::MARKERS_HEIGHT, DIM_TEXT,
                SMALL_FONT_SIZE, measurer);
        return;
    }
    const PianoRollBox corner = PianoRollBox(notes.getRight(), notes.getBottom(), roll.getWidth() - notes.getRight(),
                                             roll.getHeight() - notes.getBottom());
    fill(out, corner, PANEL);
    addCenteredText(out, "events", PianoRollBox(corner.getX(), corner.getY() + 4.0, corner.getWidth(), 12.0), DIM_TEXT,
                    SMALL_FONT_SIZE);
}

void PianoRollPainter::paintPointerText(Gizmo2DDrawList &out, const PianoRoll &roll,
                                        const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const java::String text = roll.getPointerText();
    if (text.length() == 0)
    {
        return;
    }
    const double width = measurer.getTextWidth(text, FONT_SIZE) + 2.0 * PianoRoll::GAP;
    const double left = java::Math::max(0.0, java::Math::min(roll.getWidth() - width, roll.getPointerX() + 10.0));
    const double top = java::Math::max(0.0, roll.getPointerY() - POINTER_TEXT_HEIGHT - 6.0);
    const PianoRollBox box = PianoRollBox(left, top, width, POINTER_TEXT_HEIGHT);
    fill(out, box, DIM_TEXT);
    fillArea(out, left + 1.0, top + 1.0, width - 2.0, POINTER_TEXT_HEIGHT - 2.0, PANEL);
    addCenteredText(out, text, box, TEXT, FONT_SIZE);
}

void PianoRollPainter::fill(Gizmo2DDrawList &out, const PianoRollBox &box, const ColorRgb &color)
{
    if (box.getWidth() > 0.0 && box.getHeight() > 0.0)
    {
        out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
    }
}

void PianoRollPainter::fillArea(Gizmo2DDrawList &out, double x, double y, double width, double height,
                                const ColorRgb &color)
{
    fill(out, PianoRollBox(x, y, width, height), color);
}

void PianoRollPainter::addText(Gizmo2DDrawList &out, const java::String &text, double left, double middle,
                               const ColorRgb &color, int fontSize, const InputGizmo2DPainter::TextMeasurer &measurer)
{
    out.addOverlayLabel(left + 0.5 * measurer.getTextWidth(text, fontSize), middle, text, color, fontSize,
                        Gizmo2DDrawList::Alignment::CENTER);
}

void PianoRollPainter::addCenteredText(Gizmo2DDrawList &out, const java::String &text, const PianoRollBox &box,
                                       const ColorRgb &color, int fontSize)
{
    out.addOverlayLabel(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight(), text, color, fontSize,
                        Gizmo2DDrawList::Alignment::CENTER);
}

java::String PianoRollPainter::cut(const java::String &text, double width, int fontSize,
                                   const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (measurer.getTextWidth(text, fontSize) <= width)
    {
        return text;
    }
    int length = text.length();
    while (length > 0 && measurer.getTextWidth(text.substring(0, length) + "...", fontSize) > width)
    {
        length--;
    }
    return length == 0 ? "" : text.substring(0, length) + "...";
}

ColorRgb PianoRollPainter::mix(const ColorRgb &first, const ColorRgb &second, double part)
{
    return ColorRgb(first.r() + (second.r() - first.r()) * part, first.g() + (second.g() - first.g()) * part,
                    first.b() + (second.b() - first.b()) * part);
}

bool PianoRollPainter::isHovered(const PianoRoll &roll, PianoRollPartKind kind, int track)
{
    return roll.getHovered().getKind() == kind && roll.getHovered().getTrack() == track;
}

void PianoRollPainter::paintButton(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind,
                                   const java::String &text, bool active)
{
    const PianoRollBox box = roll.getBox(kind, -1);
    fill(out, box, active ? ACTIVE : isHovered(roll, kind, -1) ? HOVERED_BUTTON : BUTTON);
    addCenteredText(out, text, box, active ? DARK_TEXT : TEXT, FONT_SIZE);
}

void PianoRollPainter::paintRows(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox area = roll.getNotesBox();
    fill(out, area, WHITE_ROW);
    for (int key = roll.getLowestKey(); key <= roll.getHighestKey(); key++)
    {
        const PianoRollBox row = roll.getKeyBox(key, area);
        if (GeneralMidi::isBlackKey(key))
        {
            fill(out, row.clipTo(area), BLACK_ROW);
        }
        if (key % 12 == 0)
        {
            // Between each C and the key under it
            fill(out,
                 (roll.isVertical() ? PianoRollBox(row.getX(), row.getY(), 1.0, row.getHeight())
                                    : PianoRollBox(row.getX(), row.getBottom() - 1.0, row.getWidth(), 1.0))
                     .clipTo(area),
                 OCTAVE_LINE);
        }
    }
    const double step = getRulerStep(roll);
    for (int i = static_cast<int>(java::Math::ceil(roll.getFirstSecond() / step)); i * step < getLastSecond(roll); i++)
    {
        fill(out, roll.getTimeBox(i * step, 1.0, area).clipTo(area), GRID);
    }
}

double PianoRollPainter::getLastSecond(const PianoRoll &roll)
{
    return roll.getFirstSecond() + roll.getTimeSpan();
}

double PianoRollPainter::getRulerStep(const PianoRoll &roll)
{
    for (int i = 0; i < STEP_COUNT; i++)
    {
        if (STEPS[i] * roll.getSecondSize() >= RULER_STEP)
        {
            return STEPS[i];
        }
    }
    return 2.0 * STEPS[STEP_COUNT - 1];
}

bool PianoRollPainter::isHeard(const PianoRoll &roll, const PianoRollNote &note)
{
    return roll.isPlaying() && note.getStart() <= roll.getPosition() && roll.getPosition() < note.getEnd();
}

void PianoRollPainter::paintNotes(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox area = roll.getNotesBox();
    for (int i = 0; i < roll.getTrackCount(); i++)
    {
        const PianoRollTrack &track = roll.getTrack(i);
        if (!track.isVisible())
        {
            continue;
        }
        const double strength = roll.isAudible(i) ? 1.0 : 0.35;
        for (int k = 0; k < track.getNoteCount(); k++)
        {
            const PianoRollNote &note = track.getNote(k);
            if (note.getStart() >= getLastSecond(roll))
            {
                break;
            }
            const PianoRollBox whole = roll.getNoteBox(note);
            const PianoRollBox box = whole.clipTo(area);
            if (box.getWidth() <= 0.0 || box.getHeight() <= 0.0)
            {
                continue;
            }
            const double part = strength * (0.5 + 0.5 * note.getVelocity() / 127.0);
            ColorRgb color = mix(WHITE_ROW, track.getColor(), part);
            if (isHeard(roll, note) && roll.isAudible(i))
            {
                color = mix(color, WHITE, 0.6);
            }
            const bool marked = note.getEvent() == roll.getSelectedEvent() ||
                                (isHovered(roll, PianoRollPartKind::NOTE, i) && roll.getHovered().getElement() == k);
            if (marked)
            {
                fill(out,
                     PianoRollBox(whole.getX() - 2.0, whole.getY() - 2.0, whole.getWidth() + 4.0,
                                  whole.getHeight() + 4.0)
                         .clipTo(area),
                     WHITE);
            }
            fill(out, getNoteBody(roll, whole).clipTo(area), color);
        }
    }
}

PianoRollBox PianoRollPainter::getNoteBody(const PianoRoll &roll, const PianoRollBox &whole)
{
    if (roll.isVertical())
    {
        const double gap = whole.getHeight() > 4.0 ? 1.0 : 0.0;
        return PianoRollBox(whole.getX() + 0.5, whole.getY() + gap,
                            whole.getWidth() - (whole.getWidth() > 4.0 ? 1.0 : 0.0), whole.getHeight() - gap);
    }
    return PianoRollBox(whole.getX(), whole.getY() + 0.5, whole.getWidth() - (whole.getWidth() > 4.0 ? 1.0 : 0.0),
                        whole.getHeight() - (whole.getHeight() > 4.0 ? 1.0 : 0.0));
}

void PianoRollPainter::paintPosition(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox area = roll.getNotesBox();
    fill(out, PianoRollBox(roll.getPlaceOf(roll.getPosition()) - 0.75, area.getY(), 1.5, area.getHeight()).clipTo(area),
         WHITE);
}

void PianoRollPainter::paintMarkers(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox area = roll.getBox(PianoRollPartKind::MARKERS, -1);
    fill(out, area, BLACK_ROW);
    fillArea(out, area.getX(), area.getY(), roll.isVertical() ? 1.0 : area.getWidth(),
             roll.isVertical() ? area.getHeight() : 1.0, PANEL_LINE);
    for (int i = 0; i < roll.getTrackCount(); i++)
    {
        const PianoRollTrack &track = roll.getTrack(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (int k = 0; k < track.getMarkerCount(); k++)
        {
            if (track.getMarker(k).getTime() > getLastSecond(roll))
            {
                break;
            }
            const double place = roll.getPlaceOf(track.getMarker(k).getTime());
            const bool marked = track.getMarker(k).getEvent() == roll.getSelectedEvent() ||
                                (isHovered(roll, PianoRollPartKind::MARKER, i) && roll.getHovered().getElement() == k);
            const double half = marked ? 2.5 : 1.0;
            const PianoRollBox mark =
                roll.isVertical() ? PianoRollBox(area.getX() + 4.0, place - half, area.getWidth() - 7.0, 2.0 * half)
                                  : PianoRollBox(place - half, area.getY() + 4.0, 2.0 * half, area.getHeight() - 7.0);
            fill(out, mark.clipTo(area), marked ? WHITE : track.getColor());
        }
    }
}

void PianoRollPainter::paintRuler(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox box = roll.getBox(PianoRollPartKind::RULER, -1);
    fillArea(out, 0.0, box.getY(), roll.getWidth(), box.getHeight(), PANEL);
    const double step = getRulerStep(roll);
    for (int i = static_cast<int>(java::Math::ceil(roll.getFirstSecond() / step)); i * step < getLastSecond(roll); i++)
    {
        const double x = roll.getPlaceOf(i * step);
        fillArea(out, x, box.getBottom() - 6.0, 1.0, 6.0, DIM_TEXT);
        // A text that the right side would cut is left out
        if (x + 40.0 < roll.getWidth())
        {
            out.addOverlayLabel(x + 3.0, box.getBottom() - 4.0, getRulerText(i * step, step), DIM_TEXT, SMALL_FONT_SIZE,
                                Gizmo2DDrawList::Alignment::LOWER_LEFT);
        }
    }
    const double x = roll.getPlaceOf(roll.getPosition());
    if (x >= box.getX() - 1.0 && x <= box.getRight())
    {
        const double signX[] = {x - 5.0, x + 5.0, x};
        const double signY[] = {box.getBottom() - 8.0, box.getBottom() - 8.0, box.getBottom()};
        out.addOverlayPolygon(signX, signY, 3, WHITE);
    }
}

void PianoRollPainter::paintUprightRuler(Gizmo2DDrawList &out, const PianoRoll &roll,
                                         const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = roll.getBox(PianoRollPartKind::RULER, -1);
    fill(out, box, PANEL);
    const double step = getRulerStep(roll);
    for (int i = static_cast<int>(java::Math::ceil(roll.getFirstSecond() / step)); i * step < getLastSecond(roll); i++)
    {
        const double y = roll.getPlaceOf(i * step);
        fill(out, PianoRollBox(box.getRight() - 6.0, y - 1.0, 6.0, 1.0).clipTo(box), DIM_TEXT);
        // A text that the sides would cut is left out
        if (y > box.getY() + 6.0 && y < box.getBottom() - 4.0)
        {
            const java::String text = getRulerText(i * step, step);
            addText(out, text, box.getRight() - 9.0 - measurer.getTextWidth(text, SMALL_FONT_SIZE), y, DIM_TEXT,
                    SMALL_FONT_SIZE, measurer);
        }
    }
}

java::String PianoRollPainter::getRulerText(double second, double step)
{
    const java::String text = MediaPlayerBar::formatTime(second);
    return step < 1.0 ? text : text.substring(0, text.length() - 3);
}

void PianoRollPainter::paintKeys(Gizmo2DDrawList &out, const PianoRoll &roll,
                                 const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox area = roll.getBox(PianoRollPartKind::KEYS, -1);
    const double piano = area.getRight() - PIANO_WIDTH;
    fill(out, area, PANEL);
    fillArea(out, piano, area.getY(), PIANO_WIDTH, area.getHeight(), WHITE_KEY);
    const PianoRollBox keys = PianoRollBox(piano, area.getY(), PIANO_WIDTH, area.getHeight());
    for (int key = roll.getLowestKey(); key <= roll.getHighestKey(); key++)
    {
        const PianoRollBox row = roll.getKeyBox(key, keys);
        const bool black = GeneralMidi::isBlackKey(key);
        const int track = findTrackHeard(roll, key);
        if (black || track >= 0)
        {
            fill(out,
                 PianoRollBox(row.getX(), row.getY(), black ? 0.6 * PIANO_WIDTH : PIANO_WIDTH, row.getHeight())
                     .clipTo(area),
                 track >= 0 ? roll.getTrack(track).getColor() : BLACK_KEY);
        }
        else
        {
            fill(out, PianoRollBox(piano, row.getBottom() - 0.5, PIANO_WIDTH, 0.5).clipTo(area), DIM_TEXT);
        }
        const double middle = row.getY() + 0.5 * row.getHeight();
        if (middle < area.getY() + 5.0 || middle > area.getBottom() - 5.0)
        {
            continue;
        }
        if (key % 12 == 0)
        {
            const java::String name = GeneralMidi::getNoteName(key);
            addText(out, name, area.getRight() - 3.0 - measurer.getTextWidth(name, SMALL_FONT_SIZE), middle, DARK_TEXT,
                    SMALL_FONT_SIZE, measurer);
        }
        if (piano > 0.0 && roll.getKeySize() >= NAMED_KEY_SIZE)
        {
            addText(out, cut(roll.getOwnKeyName(key), piano - 6.0, SMALL_FONT_SIZE, measurer), 4.0, middle, DIM_TEXT,
                    SMALL_FONT_SIZE, measurer);
        }
    }
}

void PianoRollPainter::paintPiano(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox area = roll.getBox(PianoRollPartKind::KEYS, -1);
    const int highest = java::Math::min(PianoRoll::KEY_COUNT - 1, roll.getHighestKey() + 1);
    fill(out, area, PANEL);
    for (int pass = 0; pass < 2; pass++)
    {
        for (int key = java::Math::max(0, roll.getLowestKey() - 1); key <= highest; key++)
        {
            if (GeneralMidi::isBlackKey(key) == (pass == 1))
            {
                paintPianoKey(out, roll, key, area);
            }
        }
    }
    fillArea(out, area.getX(), area.getY(), area.getWidth(), 1.0, PANEL_LINE);
}

void PianoRollPainter::paintPianoKey(Gizmo2DDrawList &out, const PianoRoll &roll, int key, const PianoRollBox &area)
{
    const PianoRollBox box = roll.getPianoKeyBox(key);
    const bool black = GeneralMidi::isBlackKey(key);
    const int track = findTrackHeard(roll, key);
    ColorRgb color = black ? BLACK_KEY : WHITE_KEY;
    if (track >= 0)
    {
        color = roll.getTrack(track).getColor();
    }
    else if (isHovered(roll, PianoRollPartKind::KEYS, -1) && roll.getHovered().getElement() == key)
    {
        color = mix(color, ACTIVE, 0.35);
    }
    fill(out, box.clipTo(area), color);
    if (black)
    {
        return;
    }
    fill(out, PianoRollBox(box.getRight() - 1.0, box.getY(), 1.0, box.getHeight()).clipTo(area), FAINT_TEXT);
    if (key % 12 == 0 && roll.getKeySize() >= LETTERED_KEY_SIZE && box.getX() >= area.getX() &&
        box.getRight() <= area.getRight())
    {
        addCenteredText(out, GeneralMidi::getNoteName(key),
                        PianoRollBox(box.getX(), box.getBottom() - 15.0, box.getWidth(), 12.0), DARK_TEXT,
                        SMALL_FONT_SIZE);
    }
}

int PianoRollPainter::findTrackHeard(const PianoRoll &roll, int key)
{
    if (!roll.isPlaying())
    {
        return -1;
    }
    for (int i = 0; i < roll.getTrackCount(); i++)
    {
        const PianoRollTrack &track = roll.getTrack(i);
        if (!track.isVisible() || !roll.isAudible(i))
        {
            continue;
        }
        for (int k = 0; k < track.getNoteCount() && track.getNote(k).getStart() <= roll.getPosition(); k++)
        {
            if (track.getNote(k).getKey() == key && isHeard(roll, track.getNote(k)))
            {
                return i;
            }
        }
    }
    return -1;
}

void PianoRollPainter::paintScrollBar(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind)
{
    fill(out, roll.getBox(kind, -1), EMPTY_BUTTON);
    const PianoRollBox thumb = roll.getThumbBox(kind);
    fillArea(out, thumb.getX() + 1.0, thumb.getY() + 2.0, thumb.getWidth() - 2.0, thumb.getHeight() - 4.0,
             isHovered(roll, kind, -1) ? DIM_TEXT : FAINT_TEXT);
}

void PianoRollPainter::paintRollBar(Gizmo2DDrawList &out, const PianoRoll &roll,
                                    const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox bar = roll.getRollBarBox();
    const double middle = bar.getY() + 0.5 * PianoRoll::ROLL_BAR_HEIGHT;
    fill(out, bar, PANEL);
    fillArea(out, 0.0, bar.getY(), bar.getWidth(), 1.0, PANEL_LINE);
    paintButton(out, roll, PianoRollPartKind::PLAY, "", roll.isPlaying());
    paintPlaySign(out, roll);
    paintButton(out, roll, PianoRollPartKind::STOP, "", false);
    const PianoRollBox stop = roll.getBox(PianoRollPartKind::STOP, -1);
    fillArea(out, stop.getX() + 0.5 * stop.getWidth() - 5.0, middle - 5.0, 10.0, 10.0, TEXT);
    const java::String time =
        MediaPlayerBar::formatTime(roll.getPosition()) + " / " + MediaPlayerBar::formatTime(roll.getDuration());
    addText(out, time, 86.0, middle, roll.isPaused() ? SOLOED : TEXT, FONT_SIZE, measurer);
    addText(out, "time", 222.0, middle, DIM_TEXT, SMALL_FONT_SIZE, measurer);
    paintButton(out, roll, PianoRollPartKind::TIME_ZOOM_OUT, "-", false);
    paintButton(out, roll, PianoRollPartKind::TIME_ZOOM_IN, "+", false);
    addText(out, "keys", 318.0, middle, DIM_TEXT, SMALL_FONT_SIZE, measurer);
    paintButton(out, roll, PianoRollPartKind::KEY_ZOOM_OUT, "-", false);
    paintButton(out, roll, PianoRollPartKind::KEY_ZOOM_IN, "+", false);
    paintButton(out, roll, PianoRollPartKind::FIT, "Fit", false);
    if (roll.isVertical())
    {
        // The notes that fall always follow the music
        addCenteredText(out, "Follow", roll.getBox(PianoRollPartKind::FOLLOW, -1), FAINT_TEXT, FONT_SIZE);
    }
    else
    {
        paintButton(out, roll, PianoRollPartKind::FOLLOW, "Follow", roll.isFollowing());
    }
    const PianoRollBox output = roll.getBox(PianoRollPartKind::OUTPUT, -1);
    if (output.getWidth() > 0.0)
    {
        paintButton(out, roll, PianoRollPartKind::OUTPUT,
                    cut(roll.getOutputName(), output.getWidth() - 2.0 * PianoRoll::GAP, FONT_SIZE, measurer), false);
    }
    const double left = output.getRight() + PianoRoll::GAP;
    addText(out, cut(roll.describe(roll.getHovered()), bar.getWidth() - left - PianoRoll::GAP, FONT_SIZE, measurer),
            left, output.getY() + 0.5 * output.getHeight(), TEXT, FONT_SIZE, measurer);
}

void PianoRollPainter::paintPlaySign(Gizmo2DDrawList &out, const PianoRoll &roll)
{
    const PianoRollBox box = roll.getBox(PianoRollPartKind::PLAY, -1);
    const double x = box.getX() + 0.5 * box.getWidth();
    const double y = box.getY() + 0.5 * box.getHeight();
    if (roll.isPlaying())
    {
        fillArea(out, x - 5.0, y - 6.0, 4.0, 12.0, DARK_TEXT);
        fillArea(out, x + 1.0, y - 6.0, 4.0, 12.0, DARK_TEXT);
        return;
    }
    const double signX[] = {x - 5.0, x + 7.0, x - 5.0};
    const double signY[] = {y - 7.0, y, y + 7.0};
    out.addOverlayPolygon(signX, signY, 3, TEXT);
}

void PianoRollPainter::paintTrackBar(Gizmo2DDrawList &out, const PianoRoll &roll,
                                     const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox bar = roll.getTrackPanelBox();
    fill(out, bar, PANEL);
    paintButton(out, roll, PianoRollPartKind::SHOW_ALL, "All", false);
    paintButton(out, roll, PianoRollPartKind::SHOW_NONE, "None", false);
    double right = 0.0;
    for (int i = 0; i < roll.getTrackCount(); i++)
    {
        const PianoRollTrack &track = roll.getTrack(i);
        const PianoRollBox box = roll.getBox(PianoRollPartKind::TRACK, i);
        const bool hovered = isHovered(roll, PianoRollPartKind::TRACK, i);
        ColorRgb color = hovered ? HOVERED_BUTTON : BUTTON;
        ColorRgb text = DIM_TEXT;
        if (track.isEmpty())
        {
            color = EMPTY_BUTTON;
            text = FAINT_TEXT;
        }
        else if (track.isVisible())
        {
            color = hovered ? mix(track.getColor(), WHITE, 0.4) : track.getColor();
            text = DARK_TEXT;
        }
        fill(out, box, color);
        if (!track.isEmpty() && !track.isVisible())
        {
            fillArea(out, box.getX(), box.getBottom() - 3.0, box.getWidth(), 3.0, track.getColor());
        }
        addCenteredText(out, java::String::valueOf(track.getNumber()), box, text, FONT_SIZE);
        right = box.getRight();
    }
    const PianoRollBox layout = roll.getBox(PianoRollPartKind::VERTICAL_LAYOUT, -1);
    const double left = right + 2.0 * PianoRoll::GAP;
    addText(out, cut(roll.getTitle(), layout.getX() - left - PianoRoll::GAP, FONT_SIZE, measurer), left,
            0.5 * bar.getHeight(), TEXT, FONT_SIZE, measurer);
    paintLayoutCheck(out, roll, layout, measurer);
}

void PianoRollPainter::paintLayoutCheck(Gizmo2DDrawList &out, const PianoRoll &roll, const PianoRollBox &box,
                                        const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const double left = box.getRight() - CHECK_SIZE - 5.0;
    const double top = box.getY() + 0.5 * (box.getHeight() - CHECK_SIZE);
    const bool hovered = isHovered(roll, PianoRollPartKind::VERTICAL_LAYOUT, -1);
    fill(out, box, PANEL);
    if (box.getWidth() > 2.0 * box.getHeight())
    {
        const java::String name = "Vertical layout";
        addText(out, name, left - PianoRoll::GAP - measurer.getTextWidth(name, FONT_SIZE),
                box.getY() + 0.5 * box.getHeight(), hovered ? WHITE : TEXT, FONT_SIZE, measurer);
    }
    fillArea(out, left, top, CHECK_SIZE, CHECK_SIZE, roll.isVertical() ? ACTIVE : hovered ? TEXT : DIM_TEXT);
    if (!roll.isVertical())
    {
        fillArea(out, left + 1.5, top + 1.5, CHECK_SIZE - 3.0, CHECK_SIZE - 3.0, EMPTY_BUTTON);
        return;
    }
    out.addOverlayLine(left + 3.0, top + 7.0, left + 6.0, top + 10.5, DARK_TEXT, 2.0);
    out.addOverlayLine(left + 6.0, top + 10.5, left + 11.5, top + 3.5, DARK_TEXT, 2.0);
}

void PianoRollPainter::paintMixer(Gizmo2DDrawList &out, const PianoRoll &roll,
                                  const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox panel = roll.getMixerPanelBox();
    fill(out, panel, PANEL);
    for (int i = 0; i < roll.getTrackCount(); i++)
    {
        const PianoRollBox strip = roll.getStripBox(i);
        if (strip.getWidth() > 0.0 && strip.getRight() > 0.0 && strip.getX() < roll.getWidth())
        {
            paintStrip(out, roll, i, strip, measurer);
        }
    }
    fillArea(out, 0.0, panel.getY(), panel.getWidth(), 1.0, PANEL_LINE);
    if (roll.getBox(PianoRollPartKind::MIXER_SCROLL, -1).getHeight() > 0.0)
    {
        paintScrollBar(out, roll, PianoRollPartKind::MIXER_SCROLL);
    }
}

void PianoRollPainter::paintStrip(Gizmo2DDrawList &out, const PianoRoll &roll, int index, const PianoRollBox &strip,
                                  const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollTrack &track = roll.getTrack(index);
    const PianoRollBox mute = roll.getBox(PianoRollPartKind::MUTE, index);
    const PianoRollBox number(strip.getX() + PianoRoll::GAP, mute.getY(), 22.0, mute.getHeight());
    const bool audible = roll.isAudible(index);
    fill(out, number, audible ? track.getColor() : mix(PANEL, track.getColor(), 0.35));
    addCenteredText(out, java::String::valueOf(track.getNumber()), number, DARK_TEXT, FONT_SIZE);
    addText(out, cut(track.getName(), mute.getX() - number.getRight() - 8.0, FONT_SIZE, measurer),
            number.getRight() + 4.0, number.getY() + 0.5 * number.getHeight(), audible ? TEXT : DIM_TEXT, FONT_SIZE,
            measurer);
    paintSwitch(out, roll, PianoRollPartKind::MUTE, index, "M", track.isMuted() ? &MUTED : nullptr);
    paintSwitch(out, roll, PianoRollPartKind::SOLO, index, "S", track.isSoloed() ? &SOLOED : nullptr);
    const int volume = track.getVolumeAt(roll.getPosition());
    const int pan = track.getPanAt(roll.getPosition());
    paintSlider(out, roll, PianoRollPartKind::VOLUME, index, volume, 0, measurer);
    paintSlider(out, roll, PianoRollPartKind::PAN, index, pan, 64, measurer);
    fillArea(out, strip.getRight() - 1.0, strip.getY() + 4.0, 1.0, strip.getHeight() - 8.0, PANEL_LINE);
}

void PianoRollPainter::paintSwitch(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind, int track,
                                   const java::String &text, const ColorRgb *active)
{
    const PianoRollBox box = roll.getBox(kind, track);
    fill(out, box, active != nullptr ? *active : isHovered(roll, kind, track) ? HOVERED_BUTTON : BUTTON);
    addCenteredText(out, text, box, active != nullptr ? DARK_TEXT : TEXT, FONT_SIZE);
}

void PianoRollPainter::paintSlider(Gizmo2DDrawList &out, const PianoRoll &roll, PianoRollPartKind kind, int index,
                                   int value, int neutral, const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollTrack &track = roll.getTrack(index);
    const PianoRollBox box = roll.getBox(kind, index);
    const double middle = box.getY() + 0.5 * box.getHeight();
    const double from = box.getX() + box.getWidth() * neutral / 127.0;
    const double to = box.getX() + box.getWidth() * value / 127.0;
    const bool isPan = kind == PianoRollPartKind::PAN;
    const bool own = (isPan ? track.getPan() : track.getVolume()) != PianoRollTrack::OF_THE_MUSIC;
    addText(out, isPan ? "Pan" : "Vol", roll.getStripBox(index).getX() + PianoRoll::GAP, middle, DIM_TEXT,
            SMALL_FONT_SIZE, measurer);
    fillArea(out, box.getX(), middle - 2.0, box.getWidth(), 4.0, EMPTY_BUTTON);
    fillArea(out, java::Math::min(from, to), middle - 2.0, java::Math::abs(to - from), 4.0, own ? ACTIVE : DIM_TEXT);
    fillArea(out, to - 3.0, middle - 6.0, 6.0, 12.0, isHovered(roll, kind, index) ? WHITE : TEXT);
    const PianoRollBox place =
        roll.getBox(isPan ? PianoRollPartKind::PAN_VALUE : PianoRollPartKind::VOLUME_VALUE, index);
    addCenteredText(out, isPan ? getPanText(value) : java::String::valueOf(value), place, own ? ACTIVE : DIM_TEXT,
                    SMALL_FONT_SIZE);
}

java::String PianoRollPainter::getPanText(int pan)
{
    if (pan == 64)
    {
        return "C";
    }
    return pan < 64 ? java::String("L ") + java::String::valueOf(64 - pan)
                    : java::String("R ") + java::String::valueOf(pan - 64);
}
