#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRoll.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollNote.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

namespace
{

constexpr int KEYS_OF_OCTAVE = 12;
/// Where the front of each white key of an octave starts, in keys, and where the octave ends: its back is between
/// the ones of the black keys, and all the backs have the same width, as in a piano
const double WHITE_KEY_STARTS[] = {0.0, 5.0 / 3.0, 10.0 / 3.0, 5.0, 6.75, 8.5, 10.25, 12.0};
/// The white keys before each key of an octave
const int WHITE_KEYS_BEFORE[] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
/// The part of a white key that a black one has along it
constexpr double BLACK_KEY_LENGTH = 0.62;
constexpr double LONGEST_PIANO = 110.0;
constexpr double SHORTEST_PIANO = 40.0;
/// The part of the roll that the piano takes in the vertical layout, between the two lengths
constexpr double PIANO_PART = 0.28;
constexpr double BUTTON_HEIGHT = 24.0;
constexpr double LAYOUT_BUTTON_WIDTH = 114.0;
/// The width from which the button of the layout has its name
constexpr double NAMED_LAYOUT_WIDTH = 660.0;
constexpr double SMALL_BUTTON = 18.0;
constexpr double OUTPUT_LEFT = 505.0;
constexpr double OUTPUT_WIDTH = 260.0;
/// The least width of the text that describes what is under the pointer, beside the output
constexpr double DESCRIPTION_WIDTH = 240.0;
constexpr double SLIDER_LABEL_WIDTH = 30.0;
constexpr double VALUE_WIDTH = 34.0;
constexpr double SLIDER_HEIGHT = 16.0;
constexpr double MINIMUM_THUMB = 24.0;
constexpr double MINIMUM_KEY_SIZE = 3.0;
constexpr double MAXIMUM_KEY_SIZE = 28.0;
/// The largest key that shows all the ones of the music in the horizontal layout
constexpr double FITTED_KEY_SIZE = 16.0;
constexpr double INITIAL_SECOND_SIZE = 60.0;
constexpr double MAXIMUM_SECOND_SIZE = 3000.0;
/// The place of what is heard in the view that follows it, from its left side
constexpr double FOLLOWED_PLACE = 0.3;
constexpr int STRIP_PART_COUNT = 6;
constexpr int ROLL_PART_COUNT = 15;
/// The parts of the strip of a track in the mixer, and the ones of the roll and its bar
const PianoRollPartKind STRIP_PARTS[STRIP_PART_COUNT] = {PianoRollPartKind::VOLUME,       PianoRollPartKind::PAN,
                                                         PianoRollPartKind::VOLUME_VALUE, PianoRollPartKind::PAN_VALUE,
                                                         PianoRollPartKind::MUTE,         PianoRollPartKind::SOLO};
const PianoRollPartKind ROLL_PARTS[ROLL_PART_COUNT] = {
    PianoRollPartKind::PLAY,         PianoRollPartKind::STOP,         PianoRollPartKind::TIME_ZOOM_OUT,
    PianoRollPartKind::TIME_ZOOM_IN, PianoRollPartKind::KEY_ZOOM_OUT, PianoRollPartKind::KEY_ZOOM_IN,
    PianoRollPartKind::FIT,          PianoRollPartKind::FOLLOW,       PianoRollPartKind::OUTPUT,
    PianoRollPartKind::RULER,        PianoRollPartKind::KEYS,         PianoRollPartKind::NOTES,
    PianoRollPartKind::MARKERS,      PianoRollPartKind::TIME_SCROLL,  PianoRollPartKind::KEY_SCROLL};

} // namespace

constexpr double PianoRoll::TRACK_BAR_HEIGHT;
constexpr double PianoRoll::STRIP_HEIGHT;
constexpr double PianoRoll::STRIP_MINIMUM_WIDTH;
constexpr double PianoRoll::STRIP_MAXIMUM_WIDTH;
constexpr double PianoRoll::ROLL_BAR_HEIGHT;
constexpr double PianoRoll::RULER_HEIGHT;
constexpr double PianoRoll::RULER_WIDTH;
constexpr double PianoRoll::MARKERS_HEIGHT;
constexpr double PianoRoll::SCROLL_SIZE;
constexpr double PianoRoll::PIANO_WIDTH;
constexpr double PianoRoll::NAMED_KEYS_WIDTH;
constexpr double PianoRoll::GAP;
constexpr int PianoRoll::KEY_COUNT;
constexpr double PianoRoll::MARKER_REACH;

PianoRoll::PianoRoll(const java::ArrayList<PianoRollTrack> &inTracks, double inDuration, const java::String &inTitle,
                     double firstHue)
    : tracks(inTracks), duration(inDuration), title(inTitle), width(0.0), height(0.0), vertical(false),
      secondSize(INITIAL_SECOND_SIZE), keySize(MINIMUM_KEY_SIZE), firstSecond(0.0), keyScroll(0.0), mixerScroll(0.0),
      position(0.0), playing(false), paused(false), following(true), framed(false), selectedEvent(-1),
      hovered(PianoRollPartKind::NONE, -1, -1), pointerX(0.0), pointerY(0.0), outputName(""), outputNotice("")
{
    int used = 0;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        const bool empty = tracks.get(i).isEmpty();
        tracks.get(i).setVisible(!empty);
        if (!empty)
        {
            tracks.get(i).setColor(PastelColors::colorOf(firstHue, used));
            used++;
        }
    }
}

int PianoRoll::getTrackCount() const
{
    return static_cast<int>(tracks.size());
}

const PianoRollTrack &PianoRoll::getTrack(int index) const
{
    return tracks.get(index);
}

PianoRollTrack &PianoRoll::getTrack(int index)
{
    return tracks.get(index);
}

void PianoRoll::setPlayback(double inPosition, bool inPlaying, bool inPaused)
{
    position = inPosition;
    playing = inPlaying;
    paused = inPaused;
    if (vertical)
    {
        setFirstSecond(position);
    }
    else if (playing && following)
    {
        setFirstSecond(position - FOLLOWED_PLACE * getTimeSpan());
    }
}

bool PianoRoll::isFollowing() const
{
    return vertical || following;
}

void PianoRoll::setFollowing(bool inFollowing)
{
    following = inFollowing;
}

void PianoRoll::setOutputName(const java::String &name)
{
    outputName = name;
    outputNotice = "";
}

void PianoRoll::setOutputNotice(const java::String &notice)
{
    outputNotice = notice;
}

void PianoRoll::selectEvent(int event)
{
    selectedEvent = event;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        PianoRollTrack &track = tracks.get(i);
        for (int k = 0; k < track.getNoteCount(); k++)
        {
            if (track.getNote(k).getEvent() == event)
            {
                track.setVisible(true);
                revealTime(track.getNote(k).getStart(), track.getNote(k).getEnd());
                revealKey(track.getNote(k).getKey());
                return;
            }
        }
        for (int k = 0; k < track.getMarkerCount(); k++)
        {
            if (track.getMarker(k).getEvent() == event)
            {
                track.setVisible(true);
                reveal(track.getMarker(k).getTime());
                return;
            }
        }
    }
}

void PianoRoll::reveal(double time)
{
    revealTime(time, time);
}

void PianoRoll::revealTime(double start, double end)
{
    const double span = getTimeSpan();
    if (end < firstSecond || start > firstSecond + 0.95 * span)
    {
        setFirstSecond(start - 0.5 * span);
    }
}

void PianoRoll::revealKey(int key)
{
    const double first = getKeysBefore(key) * keySize;
    if (first < keyScroll || first + keySize > keyScroll + getKeysLength())
    {
        setKeyScroll(first - 0.5 * getKeysLength());
    }
}

bool PianoRoll::isAudible(int index) const
{
    bool anySolo = false;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        anySolo = anySolo || tracks.get(i).isSoloed();
    }
    return !tracks.get(index).isMuted() && (!anySolo || tracks.get(index).isSoloed());
}

void PianoRoll::showAll(bool visible)
{
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        tracks.get(i).setVisible(visible && !tracks.get(i).isEmpty());
    }
}

void PianoRoll::setHovered(const PianoRollPart &part)
{
    hovered = part;
}

void PianoRoll::setPointer(double x, double y)
{
    pointerX = x;
    pointerY = y;
}

void PianoRoll::setVertical(bool inVertical)
{
    if (vertical == inVertical)
    {
        return;
    }
    vertical = inVertical;
    setSecondSize(secondSize);
    setFirstSecond(vertical ? position : position - FOLLOWED_PLACE * getTimeSpan());
    if (framed)
    {
        fitKeys();
    }
}

double PianoRoll::getTimeLength() const
{
    return vertical ? getNotesBox().getHeight() : getNotesBox().getWidth();
}

double PianoRoll::getKeysLength() const
{
    return vertical ? getNotesBox().getWidth() : getNotesBox().getHeight();
}

double PianoRoll::getTimeSpan() const
{
    return getTimeLength() / secondSize;
}

int PianoRoll::getKeysBefore(int key) const
{
    return vertical ? key : KEY_COUNT - 1 - key;
}

void PianoRoll::reshape(double inWidth, double inHeight)
{
    width = inWidth;
    height = inHeight;
    if (!framed && width > 0.0 && height > 0.0)
    {
        framed = true;
        fitKeys();
    }
    setSecondSize(secondSize);
    setFirstSecond(firstSecond);
    setKeySize(keySize);
    setKeyScroll(keyScroll);
    setMixerScroll(mixerScroll);
}

void PianoRoll::fit()
{
    setSecondSize(0.0);
    setFirstSecond(vertical ? position : 0.0);
    fitKeys();
}

void PianoRoll::fitKeys()
{
    int lowest = KEY_COUNT;
    int highest = -1;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        const PianoRollTrack &track = tracks.get(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (int k = 0; k < track.getNoteCount(); k++)
        {
            lowest = java::Math::min(lowest, track.getNote(k).getKey());
            highest = java::Math::max(highest, track.getNote(k).getKey());
        }
    }
    if (highest < 0)
    {
        lowest = 36;
        highest = 84;
    }
    setKeySize(
        java::Math::min(vertical ? MAXIMUM_KEY_SIZE : FITTED_KEY_SIZE, getKeysLength() / (highest - lowest + 3)));
    const double middle = 0.5 * (getKeysBefore(lowest) + getKeysBefore(highest) + 1) * keySize;
    setKeyScroll(middle - 0.5 * getKeysLength());
}

void PianoRoll::zoomTime(double factor, double around)
{
    if (vertical)
    {
        setSecondSize(secondSize * factor);
        return;
    }
    const double place = (around - firstSecond) * secondSize;
    setSecondSize(secondSize * factor);
    setFirstSecond(around - place / secondSize);
}

void PianoRoll::zoomKeys(double factor, double x, double y)
{
    const double place = vertical ? x - getNotesBox().getX() : y - getNotesBox().getY();
    const double key = (keyScroll + place) / keySize;
    setKeySize(keySize * factor);
    setKeyScroll(key * keySize - place);
}

void PianoRoll::moveNotes(double dx, double dy)
{
    setFirstSecond(firstSecond + (vertical ? dy : -dx) / secondSize);
    setKeyScroll(keyScroll - (vertical ? dx : dy));
}

void PianoRoll::setFirstSecond(double second)
{
    firstSecond = java::Math::max(0.0, java::Math::min(getLastFirstSecond(), second));
}

double PianoRoll::getLastFirstSecond() const
{
    return vertical ? duration : duration - getTimeSpan();
}

void PianoRoll::setMixerScroll(double pixels)
{
    mixerScroll = java::Math::max(0.0, java::Math::min(getMixerWidth() - width, pixels));
}

void PianoRoll::moveMixer(double pixels)
{
    setMixerScroll(mixerScroll + pixels);
}

void PianoRoll::setSecondSize(double pixels)
{
    const double whole = getTimeLength() / java::Math::max(0.001, duration);
    secondSize = java::Math::max(java::Math::max(0.001, whole), java::Math::min(MAXIMUM_SECOND_SIZE, pixels));
}

void PianoRoll::setKeySize(double pixels)
{
    keySize = java::Math::max(java::Math::max(MINIMUM_KEY_SIZE, getKeysLength() / KEY_COUNT),
                              java::Math::min(MAXIMUM_KEY_SIZE, pixels));
}

void PianoRoll::setKeyScroll(double pixels)
{
    keyScroll = java::Math::max(0.0, java::Math::min(KEY_COUNT * keySize - getKeysLength(), pixels));
}

double PianoRoll::getPlaceOf(double second) const
{
    return vertical ? getNotesBox().getBottom() - (second - firstSecond) * secondSize
                    : getNotesBox().getX() + (second - firstSecond) * secondSize;
}

double PianoRoll::getSecondAt(double x, double y) const
{
    return firstSecond + (vertical ? getNotesBox().getBottom() - y : x - getNotesBox().getX()) / secondSize;
}

PianoRollBox PianoRoll::getTimeBox(double start, double size, const PianoRollBox &area) const
{
    return vertical ? PianoRollBox(area.getX(), getPlaceOf(start) - size, area.getWidth(), size)
                    : PianoRollBox(getPlaceOf(start), area.getY(), size, area.getHeight());
}

PianoRollBox PianoRoll::getKeyBox(int key, const PianoRollBox &area) const
{
    const double before = getKeysBefore(key) * keySize - keyScroll;
    return vertical ? PianoRollBox(getNotesBox().getX() + before, area.getY(), keySize, area.getHeight())
                    : PianoRollBox(area.getX(), getNotesBox().getY() + before, area.getWidth(), keySize);
}

int PianoRoll::getKeyAt(double x, double y) const
{
    const double place = vertical ? x - getNotesBox().getX() : y - getNotesBox().getY();
    const int before = static_cast<int>(java::Math::floor((place + keyScroll) / keySize));
    return vertical ? before : KEY_COUNT - 1 - before;
}

int PianoRoll::getLowestKey() const
{
    const PianoRollBox notes = getNotesBox();
    return java::Math::max(0, getKeyAt(notes.getX(), notes.getBottom() - 0.5));
}

int PianoRoll::getHighestKey() const
{
    const PianoRollBox notes = getNotesBox();
    return java::Math::min(KEY_COUNT - 1, getKeyAt(notes.getRight() - 0.5, notes.getY()));
}

PianoRollBox PianoRoll::getPianoKeyBox(int key) const
{
    const PianoRollBox piano = getBox(PianoRollPartKind::KEYS, -1);
    if (GeneralMidi::isBlackKey(key))
    {
        const PianoRollBox back = getKeyBox(key, piano);
        return PianoRollBox(back.getX(), back.getY(), back.getWidth(), BLACK_KEY_LENGTH * back.getHeight());
    }
    const int white = WHITE_KEYS_BEFORE[key % KEYS_OF_OCTAVE];
    const double left = getKeyBox(key - key % KEYS_OF_OCTAVE, piano).getX();
    return PianoRollBox(left + WHITE_KEY_STARTS[white] * keySize, piano.getY(),
                        (WHITE_KEY_STARTS[white + 1] - WHITE_KEY_STARTS[white]) * keySize, piano.getHeight());
}

int PianoRoll::findPianoKey(double x, double y) const
{
    const int back = getKeyAt(x, y);
    int found = -1;
    for (int key = java::Math::max(0, back - 1); key <= java::Math::min(KEY_COUNT - 1, back + 1); key++)
    {
        if ((found < 0 || GeneralMidi::isBlackKey(key)) && getPianoKeyBox(key).contains(x, y))
        {
            found = key;
        }
    }
    return found;
}

double PianoRoll::getTrackButtonWidth() const
{
    const double bar = width - 2.0 * 44.0 - 5.0 * GAP - getLayoutButtonWidth();
    return java::Math::max(16.0,
                           java::Math::min(28.0, bar / java::Math::max(1, static_cast<int>(tracks.size())) - 3.0));
}

double PianoRoll::getLayoutButtonWidth() const
{
    return width < NAMED_LAYOUT_WIDTH ? BUTTON_HEIGHT : LAYOUT_BUTTON_WIDTH;
}

int PianoRoll::getStripCount() const
{
    int count = 0;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        count += tracks.get(i).isEmpty() ? 0 : 1;
    }
    return count;
}

double PianoRoll::getStripWidth() const
{
    return java::Math::max(STRIP_MINIMUM_WIDTH,
                           java::Math::min(STRIP_MAXIMUM_WIDTH, width / java::Math::max(1, getStripCount())));
}

double PianoRoll::getMixerWidth() const
{
    return getStripWidth() * getStripCount();
}

bool PianoRoll::isMixerScrolled() const
{
    return getMixerWidth() > width + 0.5;
}

PianoRollBox PianoRoll::getTrackPanelBox() const
{
    return PianoRollBox(0.0, 0.0, width, TRACK_BAR_HEIGHT);
}

PianoRollBox PianoRoll::getMixerPanelBox() const
{
    return PianoRollBox(0.0, TRACK_BAR_HEIGHT, width, STRIP_HEIGHT + (isMixerScrolled() ? SCROLL_SIZE : 0.0));
}

PianoRollBox PianoRoll::getRollBarBox() const
{
    return PianoRollBox(0.0, getMixerPanelBox().getBottom(), width,
                        isRollBarFolded() ? 2.0 * ROLL_BAR_HEIGHT : ROLL_BAR_HEIGHT);
}

bool PianoRoll::isRollBarFolded() const
{
    return width < OUTPUT_LEFT + OUTPUT_WIDTH + DESCRIPTION_WIDTH;
}

PianoRollBox PianoRoll::getStripBox(int track) const
{
    int place = 0;
    for (int i = 0; i < track; i++)
    {
        place += tracks.get(i).isEmpty() ? 0 : 1;
    }
    return PianoRollBox(place * getStripWidth() - mixerScroll, TRACK_BAR_HEIGHT,
                        tracks.get(track).isEmpty() ? 0.0 : getStripWidth(), STRIP_HEIGHT);
}

bool PianoRoll::hasNamedKeys() const
{
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        if (tracks.get(i).isVisible() && tracks.get(i).hasKeyNames())
        {
            return true;
        }
    }
    return false;
}

double PianoRoll::getKeysWidth() const
{
    return hasNamedKeys() && width > 5.0 * NAMED_KEYS_WIDTH ? NAMED_KEYS_WIDTH : PIANO_WIDTH;
}

PianoRollBox PianoRoll::getNotesBox() const
{
    const double bar = getRollBarBox().getBottom();
    if (vertical)
    {
        const double bottom = height - SCROLL_SIZE - getPianoLength();
        return PianoRollBox(RULER_WIDTH, bar, java::Math::max(1.0, width - RULER_WIDTH - MARKERS_HEIGHT - SCROLL_SIZE),
                            java::Math::max(1.0, bottom - bar));
    }
    const double left = getKeysWidth();
    const double top = bar + RULER_HEIGHT;
    return PianoRollBox(left, top, java::Math::max(1.0, width - left - SCROLL_SIZE),
                        java::Math::max(1.0, height - top - MARKERS_HEIGHT - SCROLL_SIZE));
}

double PianoRoll::getPianoLength() const
{
    return java::Math::max(SHORTEST_PIANO,
                           java::Math::min(LONGEST_PIANO, PIANO_PART * (height - getRollBarBox().getBottom())));
}

PianoRollBox PianoRoll::getBox(PianoRollPartKind kind, int track) const
{
    const PianoRollBox notes = getNotesBox();
    switch (kind)
    {
    case PianoRollPartKind::SHOW_ALL:
        return barButton(0.0, GAP, 44.0);
    case PianoRollPartKind::SHOW_NONE:
        return barButton(0.0, GAP + 48.0, 44.0);
    case PianoRollPartKind::TRACK:
        return barButton(0.0, 2.0 * GAP + 96.0 + track * (getTrackButtonWidth() + 3.0), getTrackButtonWidth());
    case PianoRollPartKind::VERTICAL_LAYOUT:
        return barButton(0.0, width - GAP - getLayoutButtonWidth(), getLayoutButtonWidth());
    case PianoRollPartKind::MIXER:
        return getMixerPanelBox();
    case PianoRollPartKind::MIXER_SCROLL:
        return PianoRollBox(0.0, TRACK_BAR_HEIGHT + STRIP_HEIGHT, width, isMixerScrolled() ? SCROLL_SIZE : 0.0);
    case PianoRollPartKind::NOTES:
        return notes;
    case PianoRollPartKind::RULER:
    case PianoRollPartKind::KEYS:
    case PianoRollPartKind::MARKERS:
    case PianoRollPartKind::TIME_SCROLL:
    case PianoRollPartKind::KEY_SCROLL:
        return vertical ? getPartBesideFallingNotes(kind, notes) : getPartBesideNotes(kind, notes);
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
    case PianoRollPartKind::VOLUME_VALUE:
    case PianoRollPartKind::PAN_VALUE:
    case PianoRollPartKind::MUTE:
    case PianoRollPartKind::SOLO:
        return getStripPartBox(kind, getStripBox(track));
    default:
        return getRollButtonBox(kind, getRollBarBox().getY());
    }
}

PianoRollBox PianoRoll::getPartBesideNotes(PianoRollPartKind kind, const PianoRollBox &notes)
{
    switch (kind)
    {
    case PianoRollPartKind::RULER:
        return PianoRollBox(notes.getX(), notes.getY() - RULER_HEIGHT, notes.getWidth(), RULER_HEIGHT);
    case PianoRollPartKind::KEYS:
        return PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
    case PianoRollPartKind::MARKERS:
        return PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), MARKERS_HEIGHT);
    case PianoRollPartKind::TIME_SCROLL:
        return PianoRollBox(notes.getX(), notes.getBottom() + MARKERS_HEIGHT, notes.getWidth(), SCROLL_SIZE);
    default:
        return PianoRollBox(notes.getRight(), notes.getY(), SCROLL_SIZE, notes.getHeight());
    }
}

PianoRollBox PianoRoll::getPartBesideFallingNotes(PianoRollPartKind kind, const PianoRollBox &notes) const
{
    switch (kind)
    {
    case PianoRollPartKind::RULER:
        return PianoRollBox(0.0, notes.getY(), notes.getX(), notes.getHeight());
    case PianoRollPartKind::KEYS:
        return PianoRollBox(notes.getX(), notes.getBottom(), notes.getWidth(), getPianoLength());
    case PianoRollPartKind::MARKERS:
        return PianoRollBox(notes.getRight(), notes.getY(), MARKERS_HEIGHT, notes.getHeight());
    case PianoRollPartKind::TIME_SCROLL:
        return PianoRollBox(notes.getRight() + MARKERS_HEIGHT, notes.getY(), SCROLL_SIZE, notes.getHeight());
    default:
        return PianoRollBox(notes.getX(), notes.getBottom() + getPianoLength(), notes.getWidth(), SCROLL_SIZE);
    }
}

PianoRollBox PianoRoll::barButton(double top, double x, double buttonWidth)
{
    return PianoRollBox(x, top + 0.5 * (TRACK_BAR_HEIGHT - BUTTON_HEIGHT), buttonWidth, BUTTON_HEIGHT);
}

PianoRollBox PianoRoll::getRollButtonBox(PianoRollPartKind kind, double top) const
{
    switch (kind)
    {
    case PianoRollPartKind::PLAY:
        return barButton(top, GAP, 34.0);
    case PianoRollPartKind::STOP:
        return barButton(top, GAP + 38.0, 34.0);
    case PianoRollPartKind::TIME_ZOOM_OUT:
        return barButton(top, 250.0, 24.0);
    case PianoRollPartKind::TIME_ZOOM_IN:
        return barButton(top, 277.0, 24.0);
    case PianoRollPartKind::KEY_ZOOM_OUT:
        return barButton(top, 346.0, 24.0);
    case PianoRollPartKind::KEY_ZOOM_IN:
        return barButton(top, 373.0, 24.0);
    case PianoRollPartKind::FIT:
        return barButton(top, 407.0, 34.0);
    case PianoRollPartKind::FOLLOW:
        return barButton(top, 445.0, 54.0);
    case PianoRollPartKind::OUTPUT:
        return barButton(isRollBarFolded() ? top + ROLL_BAR_HEIGHT : top, isRollBarFolded() ? GAP : OUTPUT_LEFT,
                         outputName.length() == 0 ? 0.0 : OUTPUT_WIDTH);
    default:
        return PianoRollBox(0.0, 0.0, 0.0, 0.0);
    }
}

PianoRollBox PianoRoll::getStripPartBox(PianoRollPartKind kind, const PianoRollBox &strip)
{
    const double left = strip.getX() + GAP;
    const double right = strip.getRight() - GAP;
    const double first = strip.getY() + 30.0;
    const double second = first + 22.0;
    const double slider = java::Math::max(0.0, right - VALUE_WIDTH - left - SLIDER_LABEL_WIDTH);
    switch (kind)
    {
    case PianoRollPartKind::VOLUME:
        return PianoRollBox(left + SLIDER_LABEL_WIDTH, first, slider, SLIDER_HEIGHT);
    case PianoRollPartKind::PAN:
        return PianoRollBox(left + SLIDER_LABEL_WIDTH, second, slider, SLIDER_HEIGHT);
    case PianoRollPartKind::VOLUME_VALUE:
        return PianoRollBox(right - VALUE_WIDTH, first, VALUE_WIDTH, SLIDER_HEIGHT);
    case PianoRollPartKind::PAN_VALUE:
        return PianoRollBox(right - VALUE_WIDTH, second, VALUE_WIDTH, SLIDER_HEIGHT);
    case PianoRollPartKind::MUTE:
        return PianoRollBox(right - 2.0 * SMALL_BUTTON - 3.0, strip.getY() + 6.0, SMALL_BUTTON, SMALL_BUTTON);
    default:
        return PianoRollBox(right - SMALL_BUTTON, strip.getY() + 6.0, SMALL_BUTTON, SMALL_BUTTON);
    }
}

bool PianoRoll::isUpright(PianoRollPartKind kind) const
{
    return vertical ? kind == PianoRollPartKind::TIME_SCROLL : kind == PianoRollPartKind::KEY_SCROLL;
}

PianoRollBox PianoRoll::getThumbBox(PianoRollPartKind kind) const
{
    const PianoRollBox bar = getBox(kind, -1);
    switch (kind)
    {
    case PianoRollPartKind::MIXER_SCROLL:
        return thumbOf(bar, false, partOf(mixerScroll, getMixerWidth() - width),
                       width / java::Math::max(0.001, getMixerWidth()));
    case PianoRollPartKind::TIME_SCROLL:
    {
        const double part = partOf(firstSecond, getLastFirstSecond());
        return thumbOf(bar, vertical, vertical ? 1.0 - part : part,
                       getTimeSpan() / java::Math::max(0.001, getLastFirstSecond() + getTimeSpan()));
    }
    default:
    {
        const double whole = KEY_COUNT * keySize;
        return thumbOf(bar, !vertical, partOf(keyScroll, whole - getKeysLength()), getKeysLength() / whole);
    }
    }
}

PianoRollBox PianoRoll::thumbOf(const PianoRollBox &bar, bool upright, double part, double seen)
{
    const double length = upright ? bar.getHeight() : bar.getWidth();
    const double size = java::Math::min(length, java::Math::max(MINIMUM_THUMB, length * seen));
    const double before = part * (length - size);
    return upright ? PianoRollBox(bar.getX(), bar.getY() + before, bar.getWidth(), size)
                   : PianoRollBox(bar.getX() + before, bar.getY(), size, bar.getHeight());
}

void PianoRoll::moveThumb(PianoRollPartKind kind, double place)
{
    const PianoRollBox bar = getBox(kind, -1);
    const PianoRollBox thumb = getThumbBox(kind);
    const double part = isUpright(kind) ? partOf(place - bar.getY(), bar.getHeight() - thumb.getHeight())
                                        : partOf(place - bar.getX(), bar.getWidth() - thumb.getWidth());
    switch (kind)
    {
    case PianoRollPartKind::MIXER_SCROLL:
        setMixerScroll(part * (getMixerWidth() - width));
        break;
    case PianoRollPartKind::TIME_SCROLL:
        setFirstSecond((vertical ? 1.0 - part : part) * getLastFirstSecond());
        break;
    default:
        setKeyScroll(part * (KEY_COUNT * keySize - getKeysLength()));
        break;
    }
}

double PianoRoll::partOf(double place, double whole)
{
    return whole <= 0.0 ? 0.0 : java::Math::max(0.0, java::Math::min(1.0, place / whole));
}

int PianoRoll::getSliderValueAt(PianoRollPartKind kind, int track, double x) const
{
    const PianoRollBox box = getBox(kind, track);
    return static_cast<int>(java::Math::round(127.0 * partOf(x - box.getX(), box.getWidth())));
}

PianoRollBox PianoRoll::getNoteBox(const PianoRollNote &note) const
{
    return getTimeBox(note.getStart(), java::Math::max(2.0, (note.getEnd() - note.getStart()) * secondSize),
                      getKeyBox(note.getKey(), getNotesBox()));
}

PianoRollPart PianoRoll::findPart(double x, double y) const
{
    if (getTrackPanelBox().contains(x, y))
    {
        return findTrackButton(x, y);
    }
    if (getMixerPanelBox().contains(x, y))
    {
        return findMixerPart(x, y);
    }
    for (int i = 0; i < ROLL_PART_COUNT; i++)
    {
        const PianoRollPartKind kind = ROLL_PARTS[i];
        if (getBox(kind, -1).contains(x, y))
        {
            if (kind == PianoRollPartKind::NOTES)
            {
                return findNote(x, y);
            }
            if (kind == PianoRollPartKind::MARKERS)
            {
                return findMarker(vertical ? y : x);
            }
            return PianoRollPart(kind, -1, vertical && kind == PianoRollPartKind::KEYS ? findPianoKey(x, y) : -1);
        }
    }
    return PianoRollPart(PianoRollPartKind::NONE, -1, -1);
}

PianoRollPart PianoRoll::findTrackButton(double x, double y) const
{
    if (getBox(PianoRollPartKind::VERTICAL_LAYOUT, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::VERTICAL_LAYOUT, -1, -1);
    }
    if (getBox(PianoRollPartKind::SHOW_ALL, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::SHOW_ALL, -1, -1);
    }
    if (getBox(PianoRollPartKind::SHOW_NONE, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::SHOW_NONE, -1, -1);
    }
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        if (getBox(PianoRollPartKind::TRACK, i).contains(x, y) && !tracks.get(i).isEmpty())
        {
            return PianoRollPart(PianoRollPartKind::TRACK, i, -1);
        }
    }
    return PianoRollPart(PianoRollPartKind::NONE, -1, -1);
}

PianoRollPart PianoRoll::findMixerPart(double x, double y) const
{
    if (getBox(PianoRollPartKind::MIXER_SCROLL, -1).contains(x, y))
    {
        return PianoRollPart(PianoRollPartKind::MIXER_SCROLL, -1, -1);
    }
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        if (!getStripBox(i).contains(x, y))
        {
            continue;
        }
        for (int k = 0; k < STRIP_PART_COUNT; k++)
        {
            if (getBox(STRIP_PARTS[k], i).contains(x, y))
            {
                return PianoRollPart(STRIP_PARTS[k], i, -1);
            }
        }
        return PianoRollPart(PianoRollPartKind::MIXER, i, -1);
    }
    return PianoRollPart(PianoRollPartKind::MIXER, -1, -1);
}

PianoRollPart PianoRoll::findNote(double x, double y) const
{
    const double near = 2.0 / secondSize;
    const double second = getSecondAt(x, y);
    const int key = getKeyAt(x, y);
    for (int i = static_cast<int>(tracks.size()) - 1; i >= 0; i--)
    {
        const PianoRollTrack &track = tracks.get(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (int k = track.getNoteCount() - 1; k >= 0; k--)
        {
            const PianoRollNote &note = track.getNote(k);
            if (note.getKey() == key && second >= note.getStart() - near &&
                second <= java::Math::max(note.getEnd(), note.getStart() + near) + near)
            {
                return PianoRollPart(PianoRollPartKind::NOTE, i, k);
            }
        }
    }
    return PianoRollPart(PianoRollPartKind::NOTES, -1, -1);
}

PianoRollPart PianoRoll::findMarker(double place) const
{
    PianoRollPart found(PianoRollPartKind::MARKERS, -1, -1);
    double best = MARKER_REACH;
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        const PianoRollTrack &track = tracks.get(i);
        if (!track.isVisible())
        {
            continue;
        }
        for (int k = 0; k < track.getMarkerCount(); k++)
        {
            const double distance = java::Math::abs(getPlaceOf(track.getMarker(k).getTime()) - place);
            if (distance < best)
            {
                best = distance;
                found = PianoRollPart(PianoRollPartKind::MARKER, i, k);
            }
        }
    }
    return found;
}

java::String PianoRoll::describe(const PianoRollPart &part) const
{
    if (part.getTrack() < 0)
    {
        return describeButton(part.getKind());
    }
    const PianoRollTrack &track = tracks.get(part.getTrack());
    const java::String label = java::String("channel ") + java::String::valueOf(track.getNumber());
    switch (part.getKind())
    {
    case PianoRollPartKind::NOTE:
    {
        const PianoRollNote &note = track.getNote(part.getElement());
        return label + ": " + getKeyName(track, note.getKey()) + ", velocity " +
               java::String::valueOf(note.getVelocity()) + ", at " + MediaPlayerBar::formatTime(note.getStart()) +
               ", for " + MediaPlayerBar::formatTime(note.getEnd() - note.getStart());
    }
    case PianoRollPartKind::MARKER:
        return track.getMarker(part.getElement()).getText() + ", at " +
               MediaPlayerBar::formatTime(track.getMarker(part.getElement()).getTime());
    case PianoRollPartKind::TRACK:
        return java::String(track.isVisible() ? "hide " : "show ") + label + ": " + track.getName();
    case PianoRollPartKind::MUTE:
        return "mute " + label;
    case PianoRollPartKind::SOLO:
        return "hear only " + label;
    case PianoRollPartKind::VOLUME_VALUE:
        return "follow the volume of the music in " + label;
    case PianoRollPartKind::PAN_VALUE:
        return "follow the pan of the music in " + label;
    default:
        return label + ": " + track.getName();
    }
}

java::String PianoRoll::describeButton(PianoRollPartKind kind) const
{
    switch (kind)
    {
    case PianoRollPartKind::SHOW_ALL:
        return "show every channel of the music";
    case PianoRollPartKind::SHOW_NONE:
        return "show no channel";
    case PianoRollPartKind::FIT:
        return "show the whole music";
    case PianoRollPartKind::FOLLOW:
        return vertical ? "the notes that fall always follow the music" : "move the roll with the music while it plays";
    case PianoRollPartKind::VERTICAL_LAYOUT:
        return vertical ? "show the piano at the left" : "show the notes falling to the piano";
    case PianoRollPartKind::RULER:
        return "go to a moment of the music";
    case PianoRollPartKind::OUTPUT:
        return outputNotice.length() > 0 ? outputNotice
                                         : java::String("heard in ") + outputName + ": click for another output";
    default:
        return outputNotice;
    }
}

java::String PianoRoll::getPointerText() const
{
    if (vertical && hovered.getKind() == PianoRollPartKind::NOTE)
    {
        const PianoRollTrack &track = tracks.get(hovered.getTrack());
        return getKeyName(track, track.getNote(hovered.getElement()).getKey());
    }
    if (!vertical || hovered.getKind() != PianoRollPartKind::KEYS || hovered.getElement() < 0)
    {
        return "";
    }
    const java::String note = GeneralMidi::getNoteName(hovered.getElement());
    const java::String own = getOwnKeyName(hovered.getElement());
    return own.length() == 0 ? note : note + ": " + own;
}

java::String PianoRoll::getOwnKeyName(int key) const
{
    for (int i = 0; i < static_cast<int>(tracks.size()); i++)
    {
        if (tracks.get(i).isVisible() && tracks.get(i).hasKeyNames())
        {
            return tracks.get(i).getKeyName(key);
        }
    }
    return "";
}

java::String PianoRoll::getKeyName(const PianoRollTrack &track, int key)
{
    const java::String own = track.getKeyName(key);
    return own.length() == 0 ? GeneralMidi::getNoteName(key) : own;
}
