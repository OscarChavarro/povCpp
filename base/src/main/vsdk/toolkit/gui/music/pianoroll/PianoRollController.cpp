#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollController.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollListener.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"
#include "vsdk/toolkit/media/music/MidiPlayer.h"
#include "vsdk/toolkit/media/music/MidiPlayerState.h"

namespace
{

constexpr double ZOOM_STEP = 1.25;
constexpr double WHEEL_SCROLL = 60.0;
constexpr double KEY_STEP = 40.0;

} // namespace

constexpr double PianoRollController::CLICK_DISTANCE;

PianoRollController::PianoRollController(PianoRoll &inRoll, MidiPlayer *inPlayer)
    : roll(inRoll), player(inPlayer), outputs(), selectedOutput(-1), moreOutputs(true), listener(nullptr),
      pressed(PianoRollPartKind::NONE, -1, -1), pressX(0.0), pressY(0.0), lastX(0.0), lastY(0.0), grip(0.0),
      moved(false), resumeAfterSeek(false), pointed(false)
{
}

void PianoRollController::setListener(PianoRollListener *inListener)
{
    listener = inListener;
}

void PianoRollController::setOutputs(const java::ArrayList<MidiOutput *> &inOutputs)
{
    outputs = inOutputs;
    const int found = findOutput(roll.getOutputName());
    if (found >= 0)
    {
        selectedOutput = found;
    }
    else if (!outputs.isEmpty())
    {
        selectOutput(0);
    }
}

int PianoRollController::findOutput(const java::String &name) const
{
    for (int i = 0; i < static_cast<int>(outputs.size()); i++)
    {
        if (outputs.get(i)->getName().equals(name))
        {
            return i;
        }
    }
    return -1;
}

int PianoRollController::getOutputCount() const
{
    return static_cast<int>(outputs.size());
}

java::String PianoRollController::getOutputName(int index) const
{
    return outputs.get(index)->getName();
}

void PianoRollController::selectOutput(int index)
{
    if (player == nullptr)
    {
        return;
    }
    selectedOutput = index;
    player->setOutput(*outputs.get(index));
    roll.setOutputName(outputs.get(index)->getName());
    update();
}

void PianoRollController::selectEvent(int event)
{
    roll.selectEvent(event);
    if (!roll.isPlaying())
    {
        moveMusicToTheRoll();
    }
}

void PianoRollController::refuseOutputs(const java::String &reason)
{
    moreOutputs = false;
    roll.setOutputNotice(reason);
}

void PianoRollController::setMoreOutputs(bool inMoreOutputs)
{
    moreOutputs = inMoreOutputs;
}

void PianoRollController::requestOutputs()
{
    if (listener != nullptr)
    {
        listener->outputsRequested();
    }
}

void PianoRollController::selectNextOutput()
{
    if (selectedOutput + 1 < static_cast<int>(outputs.size()))
    {
        selectOutput(selectedOutput + 1);
    }
    else if (listener != nullptr && (moreOutputs || static_cast<int>(outputs.size()) < 2))
    {
        requestOutputs();
    }
    else if (static_cast<int>(outputs.size()) > 1)
    {
        selectOutput(0);
    }
}

void PianoRollController::update()
{
    if (player == nullptr)
    {
        return;
    }
    player->update();
    roll.setPlayback(player->getPosition(), player->getState() == MidiPlayerState::PLAYING,
                     player->getState() == MidiPlayerState::PAUSED);
    if (pointed && roll.isPlaying() && pressed.getKind() == PianoRollPartKind::NONE)
    {
        // The notes move under a pointer that does not
        roll.setHovered(roll.findPart(roll.getPointerX(), roll.getPointerY()));
    }
}

bool PianoRollController::isAnimated() const
{
    return player != nullptr && (player->getState() == MidiPlayerState::PLAYING || roll.isPlaying());
}

void PianoRollController::dispose()
{
    if (player != nullptr)
    {
        player->dispose();
    }
}

void PianoRollController::playOrPause()
{
    if (player == nullptr)
    {
        return;
    }
    if (player->getState() == MidiPlayerState::PLAYING)
    {
        player->pause();
    }
    else
    {
        player->play();
    }
    update();
}

void PianoRollController::stop()
{
    if (player != nullptr)
    {
        player->stop();
        roll.setFirstSecond(0.0);
        update();
    }
}

void PianoRollController::seek(double second)
{
    if (player != nullptr)
    {
        player->seek(second);
        update();
    }
    else if (roll.isVertical())
    {
        roll.setPlayback(second, false, false);
    }
}

void PianoRollController::moveMusicToTheRoll()
{
    if (roll.isVertical() && roll.getFirstSecond() != roll.getPosition())
    {
        seek(roll.getFirstSecond());
    }
}

void PianoRollController::holdMusic()
{
    if (player != nullptr && player->getState() == MidiPlayerState::PLAYING)
    {
        resumeAfterSeek = true;
        player->pause();
        update();
    }
}

bool PianoRollController::processMousePressedEvent(const MouseEvent &e)
{
    if (e.getButton() != MouseEvent::BUTTON1)
    {
        return false;
    }
    pressed = roll.findPart(e.getX(), e.getY());
    pressX = e.getX();
    pressY = e.getY();
    lastX = pressX;
    lastY = pressY;
    moved = false;
    switch (pressed.getKind())
    {
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
        moveSlider(e.getX());
        break;
    case PianoRollPartKind::RULER:
        if (!roll.isVertical())
        {
            holdMusic();
            seek(roll.getSecondAt(e.getX(), e.getY()));
        }
        break;
    case PianoRollPartKind::MIXER_SCROLL:
    case PianoRollPartKind::TIME_SCROLL:
    case PianoRollPartKind::KEY_SCROLL:
        takeThumb(e.getX(), e.getY());
        break;
    default:
        break;
    }
    return true;
}

void PianoRollController::takeThumb(double x, double y)
{
    const PianoRollBox thumb = roll.getThumbBox(pressed.getKind());
    const bool upright = roll.isUpright(pressed.getKind());
    const double place = upright ? y : x;
    const double first = upright ? thumb.getY() : thumb.getX();
    const double size = upright ? thumb.getHeight() : thumb.getWidth();
    grip = place >= first && place < first + size ? place - first : 0.5 * size;
    takeTime();
    moveThumb(x, y);
}

void PianoRollController::moveThumb(double x, double y)
{
    roll.moveThumb(pressed.getKind(), (roll.isUpright(pressed.getKind()) ? y : x) - grip);
    moveMusicToTheRoll();
}

void PianoRollController::moveSlider(double x)
{
    const int value = roll.getSliderValueAt(pressed.getKind(), pressed.getTrack(), x);
    if (pressed.getKind() == PianoRollPartKind::VOLUME)
    {
        setVolume(pressed.getTrack(), value);
    }
    else
    {
        setPan(pressed.getTrack(), value);
    }
}

void PianoRollController::setVolume(int track, int value)
{
    roll.getTrack(track).setVolume(value);
    if (player != nullptr)
    {
        player->setVolume(track, value);
    }
}

void PianoRollController::setPan(int track, int value)
{
    roll.getTrack(track).setPan(value);
    if (player != nullptr)
    {
        player->setPan(track, value);
    }
}

void PianoRollController::takeTime()
{
    if (pressed.getKind() == PianoRollPartKind::MIXER_SCROLL || pressed.getKind() == PianoRollPartKind::KEY_SCROLL)
    {
        return;
    }
    if (roll.isVertical())
    {
        holdMusic();
    }
    else if (roll.isPlaying())
    {
        roll.setFollowing(false);
    }
}

bool PianoRollController::processMouseDraggedEvent(const MouseEvent &e)
{
    const double dx = e.getX() - lastX;
    const double dy = e.getY() - lastY;
    roll.setPointer(e.getX(), e.getY());
    switch (pressed.getKind())
    {
    case PianoRollPartKind::NONE:
        return false;
    case PianoRollPartKind::VOLUME:
    case PianoRollPartKind::PAN:
        moveSlider(e.getX());
        break;
    case PianoRollPartKind::RULER:
        if (roll.isVertical())
        {
            dragNotes(e.getX(), e.getY(), dx, dy);
        }
        else
        {
            seek(roll.getSecondAt(e.getX(), e.getY()));
        }
        break;
    case PianoRollPartKind::MIXER_SCROLL:
    case PianoRollPartKind::TIME_SCROLL:
    case PianoRollPartKind::KEY_SCROLL:
        moveThumb(e.getX(), e.getY());
        break;
    case PianoRollPartKind::MIXER:
        roll.moveMixer(-dx);
        break;
    case PianoRollPartKind::KEYS:
        moveKeys(roll.isVertical() ? dx : dy);
        break;
    case PianoRollPartKind::NOTES:
    case PianoRollPartKind::NOTE:
    case PianoRollPartKind::MARKERS:
    case PianoRollPartKind::MARKER:
        dragNotes(e.getX(), e.getY(), dx, dy);
        break;
    default:
        return false;
    }
    lastX = e.getX();
    lastY = e.getY();
    return true;
}

void PianoRollController::dragNotes(double x, double y, double dx, double dy)
{
    if (moved)
    {
        roll.moveNotes(dx, dy);
        moveMusicToTheRoll();
        return;
    }
    if (java::Math::abs(x - pressX) > CLICK_DISTANCE || java::Math::abs(y - pressY) > CLICK_DISTANCE)
    {
        moved = true;
        takeTime();
        roll.moveNotes(x - pressX, y - pressY);
        moveMusicToTheRoll();
    }
}

void PianoRollController::moveKeys(double pixels)
{
    roll.moveNotes(roll.isVertical() ? pixels : 0.0, roll.isVertical() ? 0.0 : pixels);
}

bool PianoRollController::processMouseReleasedEvent(const MouseEvent &e)
{
    const PianoRollPart part = pressed;
    pressed = PianoRollPart(PianoRollPartKind::NONE, -1, -1);
    if (part.getKind() == PianoRollPartKind::NONE)
    {
        return false;
    }
    if (resumeAfterSeek)
    {
        resumeAfterSeek = false;
        player->play();
        update();
    }
    if (!moved && roll.findPart(e.getX(), e.getY()).isSameAs(part))
    {
        click(part);
    }
    return true;
}

void PianoRollController::click(const PianoRollPart &part)
{
    switch (part.getKind())
    {
    case PianoRollPartKind::SHOW_ALL:
        roll.showAll(true);
        break;
    case PianoRollPartKind::SHOW_NONE:
        roll.showAll(false);
        break;
    case PianoRollPartKind::VERTICAL_LAYOUT:
        roll.setVertical(!roll.isVertical());
        break;
    case PianoRollPartKind::PLAY:
        playOrPause();
        break;
    case PianoRollPartKind::STOP:
        stop();
        break;
    case PianoRollPartKind::TIME_ZOOM_OUT:
        zoomTime(1.0 / ZOOM_STEP);
        break;
    case PianoRollPartKind::TIME_ZOOM_IN:
        zoomTime(ZOOM_STEP);
        break;
    case PianoRollPartKind::KEY_ZOOM_OUT:
        zoomKeys(1.0 / ZOOM_STEP);
        break;
    case PianoRollPartKind::KEY_ZOOM_IN:
        zoomKeys(ZOOM_STEP);
        break;
    case PianoRollPartKind::FIT:
        roll.fit();
        break;
    case PianoRollPartKind::FOLLOW:
        if (!roll.isVertical())
        {
            roll.setFollowing(!roll.isFollowing());
        }
        break;
    case PianoRollPartKind::RULER:
        if (roll.isVertical())
        {
            seek(roll.getSecondAt(pressX, pressY));
        }
        break;
    case PianoRollPartKind::OUTPUT:
        selectNextOutput();
        break;
    case PianoRollPartKind::NOTE:
        pick(roll.getTrack(part.getTrack()).getNote(part.getElement()).getEvent());
        break;
    case PianoRollPartKind::MARKER:
        pick(roll.getTrack(part.getTrack()).getMarker(part.getElement()).getEvent());
        break;
    default:
        clickTrack(part);
        break;
    }
}

void PianoRollController::clickTrack(const PianoRollPart &part)
{
    if (part.getTrack() < 0)
    {
        return;
    }
    PianoRollTrack &track = roll.getTrack(part.getTrack());
    switch (part.getKind())
    {
    case PianoRollPartKind::TRACK:
        track.setVisible(!track.isVisible());
        break;
    case PianoRollPartKind::MUTE:
        track.setMuted(!track.isMuted());
        mix();
        break;
    case PianoRollPartKind::SOLO:
        track.setSoloed(!track.isSoloed());
        mix();
        break;
    case PianoRollPartKind::VOLUME_VALUE:
        setVolume(part.getTrack(), PianoRollTrack::OF_THE_MUSIC);
        break;
    case PianoRollPartKind::PAN_VALUE:
        setPan(part.getTrack(), PianoRollTrack::OF_THE_MUSIC);
        break;
    default:
        break;
    }
}

void PianoRollController::mix()
{
    for (int i = 0; player != nullptr && i < roll.getTrackCount(); i++)
    {
        player->setAudible(i, roll.isAudible(i));
    }
}

void PianoRollController::pick(int event)
{
    roll.selectEvent(event);
    if (listener != nullptr)
    {
        listener->eventPicked(event);
    }
}

void PianoRollController::zoomTime(double factor)
{
    const double first = roll.getFirstSecond();
    const double span = roll.getTimeSpan();
    const bool seen = roll.getPosition() >= first && roll.getPosition() <= first + span;
    roll.zoomTime(factor, seen ? roll.getPosition() : first + 0.5 * span);
}

void PianoRollController::zoomKeys(double factor)
{
    const PianoRollBox notes = roll.getNotesBox();
    roll.zoomKeys(factor, notes.getX() + 0.5 * notes.getWidth(), notes.getY() + 0.5 * notes.getHeight());
}

bool PianoRollController::processMouseMovedEvent(const MouseEvent &e)
{
    const PianoRollPart part = roll.findPart(e.getX(), e.getY());
    pointed = true;
    roll.setPointer(e.getX(), e.getY());
    if (part.isSameAs(roll.getHovered()))
    {
        // The text beside the pointer goes with it
        return roll.getPointerText().length() > 0;
    }
    roll.setHovered(part);
    return true;
}

bool PianoRollController::processMouseExitedEvent()
{
    pointed = false;
    if (roll.getHovered().getKind() == PianoRollPartKind::NONE)
    {
        return false;
    }
    roll.setHovered(PianoRollPart(PianoRollPartKind::NONE, -1, -1));
    return true;
}

bool PianoRollController::processMouseWheelEvent(const MouseEvent &e)
{
    const PianoRollPart part = roll.findPart(e.getX(), e.getY());
    const double factor = e.getClicks() > 0 ? 1.0 / ZOOM_STEP : ZOOM_STEP;
    if (e.getClicks() == 0)
    {
        return false;
    }
    switch (part.getKind())
    {
    case PianoRollPartKind::NOTES:
    case PianoRollPartKind::NOTE:
        if ((e.getModifiers() & MouseEvent::CTRL_DOWN_MASK) != 0)
        {
            roll.zoomKeys(factor, e.getX(), e.getY());
        }
        else
        {
            roll.zoomTime(factor, roll.getSecondAt(e.getX(), e.getY()));
        }
        return true;
    case PianoRollPartKind::KEYS:
        roll.zoomKeys(factor, e.getX(), e.getY());
        return true;
    case PianoRollPartKind::KEY_SCROLL:
        moveKeys(-WHEEL_SCROLL * e.getClicks());
        return true;
    case PianoRollPartKind::RULER:
    case PianoRollPartKind::MARKERS:
    case PianoRollPartKind::MARKER:
    case PianoRollPartKind::TIME_SCROLL:
        scrollTime((roll.isVertical() ? -WHEEL_SCROLL : WHEEL_SCROLL) * e.getClicks());
        return true;
    default:
        if (!roll.getMixerPanelBox().contains(e.getX(), e.getY()))
        {
            return false;
        }
        roll.moveMixer(WHEEL_SCROLL * e.getClicks());
        return true;
    }
}

bool PianoRollController::processSidewaysWheel(double y, double pixels)
{
    if (roll.getMixerPanelBox().contains(0.0, y))
    {
        roll.moveMixer(pixels);
    }
    else if (roll.isVertical())
    {
        moveKeys(-pixels);
    }
    else
    {
        scrollTime(pixels);
    }
    return true;
}

void PianoRollController::scrollTime(double pixels)
{
    if (roll.isVertical())
    {
        roll.moveNotes(0.0, pixels);
        moveMusicToTheRoll();
        return;
    }
    if (roll.isPlaying())
    {
        roll.setFollowing(false);
    }
    roll.moveNotes(-pixels, 0.0);
}

void PianoRollController::moveInTime(double seconds)
{
    seek(roll.getPosition() + seconds);
    roll.reveal(roll.getPosition());
}

bool PianoRollController::processKeyPressedEvent(const KeyEvent &e)
{
    switch (e.keycode)
    {
    case KeyEvent::KEY_SPACE:
        playOrPause();
        return true;
    case KeyEvent::KEY_HOME:
        stop();
        return true;
    case KeyEvent::KEY_LEFT:
        if (roll.isVertical())
        {
            moveKeys(KEY_STEP);
        }
        else
        {
            moveInTime(-1.0);
        }
        return true;
    case KeyEvent::KEY_RIGHT:
        if (roll.isVertical())
        {
            moveKeys(-KEY_STEP);
        }
        else
        {
            moveInTime(1.0);
        }
        return true;
    case KeyEvent::KEY_UP:
        if (roll.isVertical())
        {
            moveInTime(1.0);
        }
        else
        {
            moveKeys(KEY_STEP);
        }
        return true;
    case KeyEvent::KEY_DOWN:
        if (roll.isVertical())
        {
            moveInTime(-1.0);
        }
        else
        {
            moveKeys(-KEY_STEP);
        }
        return true;
    case KeyEvent::KEY_MINUS:
        zoomTime(1.0 / ZOOM_STEP);
        return true;
    case KeyEvent::KEY_EQUALS:
        zoomTime(ZOOM_STEP);
        return true;
    default:
        return false;
    }
}
