#ifndef __MEDIA_PLAYER_BAR_PAINTER__
#define __MEDIA_PLAYER_BAR_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class Gizmo2DDrawList;
class MediaPlayerBar;

/**
The texts of a `MediaPlayerBar`, in a `Gizmo2DDrawList` in pixels from the upper left corner of the surface: at
the right of the view of its scene, over what the surface shows, the title in a first line and the position, the
duration and the state in a second one (`0:00.25 / 0:01.10  playing`), white over a black shadow so that they are
read over any scene. The scene of the bar is drawn by the backend in its view, without a background.

C++ port of Java's `vsdk.toolkit.render.MediaPlayerBarPainter`.
*/
class MediaPlayerBarPainter {
public:
    static constexpr int FONT_SIZE = 16;
    /// The space between the view of the scene and the texts
    static constexpr double PADDING = 12.0;
    /// The distance between the middles of both lines
    static constexpr double LINE_HEIGHT = 22.0;
    /// How far the shadow of a text goes right and down
    static constexpr double SHADOW_OFFSET = 2.0;

private:
    MediaPlayerBarPainter();

    static void addText(Gizmo2DDrawList* out, const InputGizmo2DPainter::TextMeasurer& measurer,
                        const java::String& text, double left, double middle);

public:
    /**
    The word of a state of the player
    */
    static java::String getStateName(int state);

    /**
    The second line of the texts: the position, the duration and the state
    */
    static java::String getTimeText(const MediaPlayerBar& bar);

    /**
    Adds the texts at the right of the view of the scene, centered on its height
    @param measurer measures the text as the backend draws it, to start the texts at the same left side
    */
    static void paint(Gizmo2DDrawList* out, const MediaPlayerBar& bar,
                      const InputGizmo2DPainter::TextMeasurer& measurer);
};

#endif
