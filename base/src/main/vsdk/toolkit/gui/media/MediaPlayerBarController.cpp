#include "vsdk/toolkit/gui/MouseEvent.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBarController.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"

MediaPlayerBarController::MediaPlayerBarController(MediaPlayerBar& inBar)
    : bar(inBar), player(nullptr), pressed(false), resumeAfterScrub(false)
{
}

void MediaPlayerBarController::showPlayer(PcmSoundPlayer* inPlayer, const java::String& title)
{
    if ( player != nullptr && player != inPlayer ) {
        player->dispose();
    }
    player = inPlayer;
    pressed = false;
    resumeAfterScrub = false;
    bar.setTitle(title);
    bar.setDuration(player == nullptr ? 0.0 : player->getDuration());
    update();
}

void MediaPlayerBarController::update()
{
    if ( player == nullptr ) {
        bar.setPosition(0.0);
        bar.setState(PcmSoundPlayer::STOPPED);
        return;
    }
    if ( !bar.isScrubbing() ) {
        bar.setPosition(player->getPosition());
    }
    bar.setState(player->getState());
}

bool MediaPlayerBarController::isAnimated() const
{
    return player != nullptr &&
        (player->getState() == PcmSoundPlayer::PLAYING || bar.getState() != player->getState());
}

bool MediaPlayerBarController::processMousePressedEvent(const MouseEvent& e)
{
    if ( player == nullptr || e.getButton() != MouseEvent::BUTTON1 ||
         bar.press(e.getX(), e.getY()) == MediaPlayerBar::NONE ) {
        return false;
    }
    pressed = true;
    if ( bar.isScrubbing() ) {
        resumeAfterScrub = player->getState() == PcmSoundPlayer::PLAYING;
        player->pause();
        player->seek(bar.getPosition());
    }
    return true;
}

bool MediaPlayerBarController::processMouseDraggedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return false;
    }
    if ( bar.drag(e.getX(), e.getY()) ) {
        player->seek(bar.getPosition());
    }
    return true;
}

bool MediaPlayerBarController::processMouseReleasedEvent(const MouseEvent& e)
{
    if ( !pressed ) {
        return false;
    }
    pressed = false;
    switch ( bar.release(e.getX(), e.getY()) ) {
        case MediaPlayerBar::PLAY_PAUSE:
            if ( player->getState() == PcmSoundPlayer::PLAYING ) {
                player->pause();
            }
            else {
                player->play();
            }
            break;
        case MediaPlayerBar::STOP:
            player->stop();
            break;
        case MediaPlayerBar::TRACK:
        case MediaPlayerBar::KNOB:
            player->seek(bar.getPosition());
            if ( resumeAfterScrub ) {
                player->play();
            }
            break;
        default:
            break;
    }
    resumeAfterScrub = false;
    update();
    return true;
}

bool MediaPlayerBarController::processMouseMovedEvent(const MouseEvent& e)
{
    if ( player == nullptr ) {
        return false;
    }
    bar.hover(e.getX(), e.getY());
    return bar.getHoveredPart() != MediaPlayerBar::NONE;
}
