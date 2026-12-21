#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/InstrumentViewController.h"
#include "vsdk/toolkit/gui/music/InstrumentViewListener.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/PianoTypingKeys.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/MidiEvent.h"
#include "vsdk/toolkit/media/music/MidiEventCommand.h"
#include "vsdk/toolkit/media/music/MidiLiveEngine.h"

namespace
{

constexpr int VELOCITY = 110;
constexpr int PROGRAM_CHANNEL = 0;
/// The rows of the list that a click of the wheel moves
constexpr int WHEEL_ROWS = 3;
/// The highest sample of a silence
constexpr double SILENT_SAMPLE = 0.0005;
/// The seconds after a press in which its sound may be on its way
constexpr double LATENCY = 0.5;

} // namespace

InstrumentViewController::InstrumentViewController(InstrumentView &inView, MidiLiveEngine *inEngine)
    : view(inView), engine(inEngine), listener(nullptr),
      pressed(InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1)), pointedKey(-1), grip(0.0),
      lastSecond(-1.0), secondsSincePress(LATENCY), heard(false)
{
    for (int i = 0; i < PianoTypingKeys::getSemitoneCount(); i++)
    {
        typedKeys.add(-1);
    }
    for (int i = 0; i < GeneralMidi::KEYS; i++)
    {
        channels[i] = PROGRAM_CHANNEL;
    }
}

void InstrumentViewController::setListener(InstrumentViewListener *inListener)
{
    listener = inListener;
}

void InstrumentViewController::update(double second)
{
    const double passed = lastSecond < 0.0 ? 0.0 : java::Math::max(0.0, second - lastSecond);
    lastSecond = second;
    secondsSincePress += passed;
    view.advanceMonitor(passed);
    heard = false;
    if (engine == nullptr)
    {
        return;
    }
    double *wave = view.getWave();
    engine->readWave(wave, InstrumentView::WAVE_SAMPLES);
    view.setWaveRate(engine->getSampleRate());
    for (int i = 0; i < InstrumentView::WAVE_SAMPLES; i++)
    {
        heard = heard || java::Math::abs(wave[i]) > SILENT_SAMPLE;
    }
}

bool InstrumentViewController::isAnimated() const
{
    return heard || view.isMonitorActive() || secondsSincePress < LATENCY;
}

void InstrumentViewController::dispose()
{
    if (engine != nullptr)
    {
        engine->stop();
    }
}

void InstrumentViewController::pressKey(int key)
{
    if (!view.hasSound(key) || view.isSounding(key))
    {
        return;
    }
    if (!isAnimated())
    {
        // The clock was not read while nothing moved
        lastSecond = -1.0;
    }
    view.pressKey(key);
    secondsSincePress = 0.0;
    channels[key] = view.isPercussion() ? GeneralMidi::PERCUSSION_CHANNEL : PROGRAM_CHANNEL;
    if (engine == nullptr)
    {
        return;
    }
    if (!view.isPercussion())
    {
        engine->processEvent(
            MidiEvent::ofChannel(0, MidiEventCommand::PROGRAM_CHANGE, PROGRAM_CHANNEL, view.getInstrumentIndex(), 0));
    }
    engine->processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_ON, channels[key], key, VELOCITY));
}

void InstrumentViewController::releaseKey(int key)
{
    if (key < 0 || !view.isSounding(key))
    {
        return;
    }
    view.releaseKey(key);
    if (engine != nullptr)
    {
        engine->processEvent(MidiEvent::ofChannel(0, MidiEventCommand::NOTE_OFF, channels[key], key, 0));
    }
}

bool InstrumentViewController::releaseKeys()
{
    bool released = false;
    for (int key = 0; key < GeneralMidi::KEYS; key++)
    {
        released = released || view.isSounding(key);
        releaseKey(key);
    }
    for (int i = 0; i < typedKeys.size(); i++)
    {
        typedKeys.get(i) = -1;
    }
    pointedKey = -1;
    return released;
}

void InstrumentViewController::pick(int instrument, int element)
{
    if (instrument < 0 || instrument >= view.getInstrumentCount())
    {
        return;
    }
    view.selectElement(instrument, element);
    if (listener != nullptr)
    {
        listener->instrumentPartPicked(instrument, element);
    }
}

void InstrumentViewController::pickNeighbor(int distance)
{
    const int row = view.getInstrumentIndex() - view.getListStart() + distance;
    if (row >= 0 && row < view.getListSize())
    {
        pick(view.getListStart() + row, InstrumentView::WHOLE_INSTRUMENT);
    }
}

bool InstrumentViewController::processMousePressedEvent(const MouseEvent &e)
{
    if (e.getButton() != MouseEvent::BUTTON1)
    {
        return false;
    }
    pressed = view.findPart(e.getX(), e.getY());
    if (pressed.getKind() == InstrumentViewPartKind::KEY)
    {
        pointedKey = pressed.getIndex();
        pressKey(pointedKey);
    }
    else if (pressed.getKind() == InstrumentViewPartKind::LIST_SCROLL)
    {
        // The thumb is taken where it is pressed; a press out of it brings its middle to the pointer
        const PianoRollBox thumb = view.getListThumbBox();
        grip = thumb.contains(e.getX(), e.getY()) ? e.getY() - thumb.getY() : 0.5 * thumb.getHeight();
        view.moveListThumb(e.getY() - grip);
    }
    return true;
}

bool InstrumentViewController::processMouseDraggedEvent(const MouseEvent &e)
{
    if (pressed.getKind() == InstrumentViewPartKind::LIST_SCROLL)
    {
        view.moveListThumb(e.getY() - grip);
        return true;
    }
    if (pressed.getKind() != InstrumentViewPartKind::KEY)
    {
        return false;
    }
    const InstrumentViewPart part = view.findPart(e.getX(), e.getY());
    const int key = part.getKind() == InstrumentViewPartKind::KEY ? part.getIndex() : -1;
    if (key == pointedKey)
    {
        return false;
    }
    releaseKey(pointedKey);
    pointedKey = key;
    pressKey(key);
    view.setHovered(part);
    return true;
}

bool InstrumentViewController::processMouseReleasedEvent(const MouseEvent &e)
{
    const InstrumentViewPart part = pressed;
    pressed = InstrumentViewPart::of(InstrumentViewPartKind::NONE, -1);
    if (part.getKind() == InstrumentViewPartKind::KEY)
    {
        releaseKey(pointedKey);
        pointedKey = -1;
        return true;
    }
    if (part.getKind() == InstrumentViewPartKind::NONE || !view.findPart(e.getX(), e.getY()).isSameAs(part))
    {
        return false;
    }
    click(part);
    return true;
}

void InstrumentViewController::click(const InstrumentViewPart &part)
{
    switch (part.getKind())
    {
    case InstrumentViewPartKind::PROGRAMS:
        if (view.isPercussion())
        {
            pick(0, InstrumentView::WHOLE_INSTRUMENT);
        }
        break;
    case InstrumentViewPartKind::PERCUSSIONS:
        if (!view.isPercussion())
        {
            pick(view.getProgramCount(), InstrumentView::WHOLE_INSTRUMENT);
        }
        break;
    case InstrumentViewPartKind::PREVIOUS:
        pickNeighbor(-1);
        break;
    case InstrumentViewPartKind::NEXT:
        pickNeighbor(1);
        break;
    case InstrumentViewPartKind::INSTRUMENT:
        pick(part.getIndex(), InstrumentView::WHOLE_INSTRUMENT);
        break;
    case InstrumentViewPartKind::TAB:
        view.setTab(part.getIndex());
        break;
    case InstrumentViewPartKind::DIAGRAM:
        pick(view.getInstrumentIndex(), part.getIndex());
        break;
    case InstrumentViewPartKind::OCTAVE_DOWN:
        view.moveTypingOctave(-1);
        break;
    case InstrumentViewPartKind::OCTAVE_UP:
        view.moveTypingOctave(1);
        break;
    default:
        break;
    }
}

bool InstrumentViewController::processMouseMovedEvent(const MouseEvent &e)
{
    const InstrumentViewPart part = view.findPart(e.getX(), e.getY());
    if (part.isSameAs(view.getHovered()))
    {
        return false;
    }
    view.setHovered(part);
    return true;
}

bool InstrumentViewController::processMouseWheelEvent(const MouseEvent &e)
{
    if (e.getClicks() == 0 || e.getY() >= view.getMiddle() || e.getX() >= view.getListScrollBox().getRight())
    {
        return false;
    }
    view.setFirstRow(view.getFirstRow() + WHEEL_ROWS * e.getClicks());
    return true;
}

bool InstrumentViewController::processKeyPressedEvent(const KeyEvent &e)
{
    switch (e.keycode)
    {
    case KeyEvent::KEY_LEFT:
        view.moveTypingOctave(-1);
        return true;
    case KeyEvent::KEY_RIGHT:
        view.moveTypingOctave(1);
        return true;
    case KeyEvent::KEY_UP:
        pickNeighbor(-1);
        return true;
    case KeyEvent::KEY_DOWN:
        pickNeighbor(1);
        return true;
    default:
        break;
    }
    const int semitone = PianoTypingKeys::findSemitone(e);
    if (semitone < 0)
    {
        return false;
    }
    if (typedKeys.get(semitone) < 0)
    {
        const int key = view.getTypingOctave() + semitone;
        if (key < GeneralMidi::KEYS)
        {
            typedKeys.get(semitone) = key;
            pressKey(key);
        }
    }
    return true;
}

bool InstrumentViewController::processKeyReleasedEvent(const KeyEvent &e)
{
    const int semitone = PianoTypingKeys::findSemitone(e);
    if (semitone < 0 || typedKeys.get(semitone) < 0)
    {
        return false;
    }
    releaseKey(typedKeys.get(semitone));
    typedKeys.get(semitone) = -1;
    return true;
}
