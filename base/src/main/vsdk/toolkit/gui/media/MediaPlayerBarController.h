#ifndef __MEDIA_PLAYER_BAR_CONTROLLER__
#define __MEDIA_PLAYER_BAR_CONTROLLER__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/Controller.h"

class MediaPlayerBar;
class MouseEvent;
class PcmSoundPlayer;

/**
Joins a `MediaPlayerBar` with the `PcmSoundPlayer` that it shows: it takes the
mouse events of the toolkit, in pixels of the surface, and plays, pauses,
stops or moves the sound as the part of the bar that they touch. The program
that has the surface only converts its events, asks this controller first
(each method gives whether the event was for the bar), and draws the bar.

The sound pauses while its knob is dragged, and goes on from there when it is
released if it played.

Before each frame, `update` takes the position and the state of the player to
the bar, and while `isAnimated` is true there is another frame to draw.

C++ port of Java's `vsdk.toolkit.gui.media.MediaPlayerBarController`.
C++ port note: the bar and the player are not owned. A player is disposed
when another one is shown (or null): only after that it can be deleted.
*/
class MediaPlayerBarController : public Controller {
private:
    MediaPlayerBar& bar;
    PcmSoundPlayer* player;
    /// Whether the pointer was pressed on the bar and not released yet
    bool pressed;
    bool resumeAfterScrub;

    MediaPlayerBarController(const MediaPlayerBarController& other);
    MediaPlayerBarController& operator=(const MediaPlayerBarController& other);

public:
    explicit MediaPlayerBarController(MediaPlayerBar& inBar);

    MediaPlayerBar& getBar() const;

    /**
    The player of the bar, or null when there is nothing to play, and so no bar
    to draw
    */
    PcmSoundPlayer* getPlayer() const;

    /**
    Shows a player with a title, and disposes the one before; null leaves
    nothing to play
    */
    void showPlayer(PcmSoundPlayer* inPlayer, const java::String& title);

    /**
    Takes the position and the state of the player to the bar
    */
    void update();

    /**
    Whether the bar changes by itself: the sound plays, or it ended and the bar
    does not show it yet
    */
    bool isAnimated() const;

    /**
    A button sinks, or the knob is taken
    */
    bool processMousePressedEvent(const MouseEvent& e);

    /**
    The knob follows the pointer, also out of the bar. Every event is for the
    bar while the pointer is pressed on it.
    */
    bool processMouseDraggedEvent(const MouseEvent& e);

    /**
    The button clicked acts, or the sound goes on from the knob
    */
    bool processMouseReleasedEvent(const MouseEvent& e);

    /**
    The part under the pointer, not pressed, is lighter
    */
    bool processMouseMovedEvent(const MouseEvent& e);
};

inline MediaPlayerBar& MediaPlayerBarController::getBar() const
{
    return bar;
}

inline PcmSoundPlayer* MediaPlayerBarController::getPlayer() const
{
    return player;
}

#endif
