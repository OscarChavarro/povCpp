#ifndef __VSDK_INSTRUMENT_VIEW_CONTROLLER__
#define __VSDK_INSTRUMENT_VIEW_CONTROLLER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/Controller.h"
#include "vsdk/toolkit/gui/music/InstrumentViewPart.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"

class InstrumentView;
class InstrumentViewListener;
class KeyEvent;
class MidiLiveEngine;
class MouseEvent;

/**
Joins an `InstrumentView` with the `MidiLiveEngine` that plays its notes: it takes the mouse and the keyboard events
of the toolkit, in pixels of the surface, and plays, chooses or scrolls as the part that they touch. The program that
has the surface only converts its events, and draws the view when a method gives true.

A key of the piano sounds while the pointer presses it, and dragging the pointer goes over the keys. The keyboard of the
computer plays two octaves (`PianoTypingKeys`); the left and right arrows move them an octave, and the up and down ones
go to the instrument before and to the next one.

Before each frame, `update` takes the moment of the note and the wave of what is heard to the view, and while
`isAnimated` is true there is another frame to draw.

C++ port of Java's `vsdk.toolkit.gui.music.InstrumentViewController`.
C++ port note: the view, the engine (which may be null, for a view that is only seen) and the listener are not
owned.
*/
class InstrumentViewController : public Controller
{
  private:
    InstrumentView &view;
    MidiLiveEngine *engine;
    InstrumentViewListener *listener;
    InstrumentViewPart pressed;
    /// The key of the piano under the pointer that presses it, or -1
    int pointedKey;
    /// The key of the piano that each key of the keyboard of the computer plays, or -1
    java::ArrayList<int> typedKeys;
    /// The channel where each key was played, which the release needs
    int channels[GeneralMidi::KEYS];
    double grip;
    double lastSecond;
    double secondsSincePress;
    bool heard;

    //= The notes ==============================================================
    void pressKey(int key);

    void releaseKey(int key);

    //= The instrument =========================================================
    /**
    Shows an instrument, or a part of it, and tells the listener
    */
    void pick(int instrument, int element);

    void pickNeighbor(int distance);

    void click(const InstrumentViewPart &part);

  public:
    /**
    @param inEngine plays the notes, with a synthesizer that has the instruments of the view, or null for a view
    that is only seen
    */
    InstrumentViewController(InstrumentView &inView, MidiLiveEngine *inEngine);

    InstrumentView &getView() const;

    void setListener(InstrumentViewListener *inListener);

    /**
    Takes the view to a moment
    @param second the one of any clock that goes on
    */
    void update(double second);

    /**
    Whether the view changes by itself
    */
    bool isAnimated() const;

    void dispose();

    /**
    Releases every key, as when the surface does not receive the keyboard any more
    */
    bool releaseKeys();

    //= The events =============================================================
    bool processMousePressedEvent(const MouseEvent &e);

    bool processMouseDraggedEvent(const MouseEvent &e);

    bool processMouseReleasedEvent(const MouseEvent &e);

    bool processMouseMovedEvent(const MouseEvent &e);

    /**
    The clicks of the event are positive towards the user
    */
    bool processMouseWheelEvent(const MouseEvent &e);

    /**
    A key that is held may come many times: only the first one plays
    */
    bool processKeyPressedEvent(const KeyEvent &e);

    bool processKeyReleasedEvent(const KeyEvent &e);
};

inline InstrumentView &InstrumentViewController::getView() const
{
    return view;
}

#endif
