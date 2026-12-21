#ifndef __DOOM_TEXTURE_LUMP_PAINTER__
#define __DOOM_TEXTURE_LUMP_PAINTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomTextureLump;
class Gizmo2DDrawList;

/**
Places a DoomTextureLump in the HUD of a viewport, over what the viewport shows:

- MINI: its picture at its own size (a texel is a pixel), in the upper right corner, under the white lines that tell
  its name, its kind, its size in pixels and in bytes and, when it is animated, its frame in its animation;
- ANIMATION: only when it is animated, its animation under MINI, in the same column, at its own size, playing from the
  picture of the lump as the engine does, under the lines that tell the animation and the frame shown;
- BIG: the same picture, enlarged by the largest whole factor that fits in the room at the left of that column (the
  upper left corner stays free for what the viewport writes there), with that factor under it.

The pictures and the lines of the column are aligned at its right side. A sprite also has a cyan cross at its origin
in BIG and in ANIMATION (the point of the thing on the floor, where the offsets of the picture put it), and the frames
of its animation are placed by their origins, which stays still, as the engine places them over the thing.

An adapter draws the pictures as textured rectangles, without interpolation, at calculateRectangle (the frame of
ANIMATION is the one of getFrameAt of the lump), and then the list of paint: the white frame of each picture and the
labels over black.

C++ port of Java's `vsdk.toolkit.render.doom.DoomTextureLumpPainter`.

C++ port note: the arrays of numbers are given in a parameter, where Java returns them.
*/
class DoomTextureLumpPainter {
public:
    static constexpr int MINI = 0;
    static constexpr int BIG = 1;
    static constexpr int ANIMATION = 2;
    /// The distance from the pictures and the labels to the sides of the viewport, in pixels
    static constexpr int MARGIN = 24;
    /// The distance between the columns of the corners and the enlarged picture, in pixels
    static constexpr int GAP = 24;
    static constexpr int FONT_SIZE = 18;
    static constexpr int LINE_HEIGHT = 26;
    static constexpr double FRAME_WIDTH = 2.0;
    /// Half the length of the arms of the cross at the origin of a sprite, in pixels
    static constexpr double ORIGIN_ARM = 8.0;

    /**
    The lines over the picture at its own size, such as "NUKAGE2", "Type: FLAT", "64 x 64 pixels, 4096 bytes" and
    "Frame 2 of 3 of the animation NUKAGE"; for a sprite, such as "TROOA2A8", "Type: SPRITE",
    "41 x 57 pixels, 1432 bytes", "Sprite TROO, frame A, angle 2 and angle 8 mirrored", "Offsets: left 19, top 52" and
    "Frame 1 of 21 of TROO from the angle 2"; for a picture of the HUD, the GUI or the font, such as
    "STFST01", "Type: HUD", "24 x 29 pixels, 808 bytes" and "Offsets: left -5, top -2", which the game takes from the
    place where it draws it
    */
    static java::ArrayList<java::String> getLabels(const DoomTextureLump& texture);

    /**
    The lines over a frame of the animation, such as "Animation NUKAGE: 3 frames of 8 tics" and "Frame 3: NUKAGE3"
    (and "of SLADRIP3", the wall texture of the frame, for a patch); for a sprite, such as
    "Sprite TROO from the angle 2: 21 frames of 8 tics" and "Frame C: TROOC2C8" (and " mirrored")
    @param frame the frame shown
    */
    static java::ArrayList<java::String> getAnimationLabels(const DoomTextureLump& texture, int frame);

    /**
    The label under the enlarged picture, such as "Scale 12:1"
    */
    static java::String getScaleLabel(int scale);

    /**
    The whole factor that the enlarged picture has: the largest one that fits in the room at the left of the column, at
    least 1
    */
    static int getScale(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                        const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    The place of a picture in the viewport
    @param image MINI, BIG or ANIMATION
    @param tic the tic of the animation, from 0
    @param outRectangle receives its left, top, right and bottom, in whole pixels from the upper left corner of the
    viewport
    */
    static void calculateRectangle(const DoomTextureLump& texture, int image, long long tic, int viewportWidth,
                                   int viewportHeight, const InputGizmo2DPainter::TextMeasurer* measurer,
                                   int outRectangle[4]);

    /**
    Adds the frames of the pictures and the labels
    @param tic the tic of the animation, from 0
    @param measurer measures the text as the backend draws it, to put it over black
    */
    static void paint(Gizmo2DDrawList* out, const DoomTextureLump& texture, long long tic, int viewportWidth,
                      int viewportHeight, const InputGizmo2DPainter::TextMeasurer* measurer);

private:
    DoomTextureLumpPainter();

    static java::String getOffsetsLabel(const DoomTextureLump& texture);

    /**
    The lines of a sprite after its size
    */
    static void addSpriteLabels(java::ArrayList<java::String>& labels, const DoomTextureLump& texture);

    static double widestLabel(const java::ArrayList<java::String>& labels,
                              const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    The width of MINI and its lines: the picture at its own size or its widest line
    */
    static int getMiniWidth(const DoomTextureLump& texture, const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    The width of ANIMATION and its lines: its widest frame or line, over all the frames, so that it does not change
    while the animation plays; 0 without an animation
    */
    static int getAnimationWidth(const DoomTextureLump& texture, const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    The box of all the frames of a sprite placed by their origins
    @param outBounds receives the distance from its left side to the origin and from its top to the origin, its width
    and its height
    */
    static void getSpriteBounds(const DoomTextureLump& texture, int outBounds[4]);

    /**
    The origin of the frames of the animation of a sprite in the viewport, so that the box of all its frames is at the
    right side of the column, under the lines of ANIMATION
    @param outOrigin receives its x and its y
    */
    static void getAnimationOrigin(const DoomTextureLump& texture, int viewportWidth, int outOrigin[2]);

    /**
    Adds a cyan cross at a point
    */
    static void addOrigin(Gizmo2DDrawList* out, double x, double y);

    /**
    The width of the column at the right: MINI and ANIMATION with their lines
    */
    static int getColumnWidth(const DoomTextureLump& texture, const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    The top of the lines of ANIMATION, under MINI
    */
    static int getAnimationTop(const DoomTextureLump& texture);

    /**
    The room of the enlarged picture
    @param outRoom receives its left, top, right and bottom, in pixels from the upper left corner of the viewport
    */
    static void getRoom(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                        const InputGizmo2DPainter::TextMeasurer* measurer, int outRoom[4]);

    /**
    Adds a line of text over black, at its left or right side
    */
    static void addLabel(Gizmo2DDrawList* out, const java::String& text, double x, double top, bool alignRight,
                         const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    Adds a white frame just outside a rectangle
    */
    static void addFrame(Gizmo2DDrawList* out, const int r[4]);
};

#endif
