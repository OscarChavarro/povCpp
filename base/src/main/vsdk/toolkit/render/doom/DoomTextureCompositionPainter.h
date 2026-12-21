#ifndef __DOOM_TEXTURE_COMPOSITION_PAINTER__
#define __DOOM_TEXTURE_COMPOSITION_PAINTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomTextureComposition;
class DoomTextureCompositionLayout;
class Gizmo2DDrawList;

/**
Paints how a wall texture is made of its patches (DoomTextureComposition), over what the viewport shows: the composed
texture with each patch inside a frame of a color of its own and with its number, and the patches taken apart, each
one inside a frame of the same color, under its number, its name, its index in PNAMES and the texel where it goes. In
the column of the upper right corner, the name of the texture, its size, its number of patches and the lump that
defines it, and the lines of the selected patch, which has white and wider frames.

An adapter draws the pictures as textured rectangles, without interpolation, where DoomTextureCompositionLayout places
them, and then the list of paint.

C++ port of Java's `vsdk.toolkit.render.doom.DoomTextureCompositionPainter`.
*/
class DoomTextureCompositionPainter {
public:
    static constexpr double FRAME_WIDTH = 3.0;
    static constexpr double SELECTED_FRAME_WIDTH = 6.0;

    /**
    The color of the frames of a patch
    */
    static ColorRgb getPatchColor(int patch);

    /**
    The lines of the texture, such as "STARTAN3", "Type: WALL TEXTURE", "128 x 128 pixels, 2 patches" and
    "TEXTURE1, texture[101]"
    */
    static java::ArrayList<java::String> getLabels(const DoomTextureComposition& composition);

    /**
    The lines of the selected patch, such as "patch[1]: SW11_2", "PNAMES[103] at (48, 40)" and "32 x 64 pixels"
    */
    static java::ArrayList<java::String> getPatchLabels(const DoomTextureComposition& composition, int patch);

    /**
    The lines over a patch taken apart, such as "1: SW11_2" and "PNAMES[103] at (48, 40)", or only "1"
    */
    static java::ArrayList<java::String> getTileLabels(const DoomTextureComposition& composition, int patch,
                                                       bool detailed);

    /**
    The line under the texture, such as "Scale 3:1", or "Scale 3:1, patches 1:2" when they have another one
    */
    static java::String getScaleLabel(const DoomTextureCompositionLayout& layout);

    /**
    Adds the frames of the pictures and the labels
    @param layout the places of the pictures in the viewport
    @param selectedPatch the patch to highlight, or -1 for none
    @param measurer measures the text as the backend draws it, to put it over black
    */
    static void paint(Gizmo2DDrawList* out, const DoomTextureComposition& composition,
                      const DoomTextureCompositionLayout& layout, int selectedPatch, int viewportWidth,
                      const InputGizmo2DPainter::TextMeasurer* measurer);

private:
    DoomTextureCompositionPainter();

    static java::String getPlaceLabel(const DoomTextureComposition& composition, int patch);

    /**
    Adds a line of text over black, from its left side
    */
    static void addLabel(Gizmo2DDrawList* out, const java::String& text, double left, double top,
                         const ColorRgb& color, int fontSize, int lineHeight,
                         const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    Adds lines of text at the right side of the viewport
    @return the top of the line after them
    */
    static double addColumn(Gizmo2DDrawList* out, const java::ArrayList<java::String>& labels, double top,
                            const ColorRgb& color, int viewportWidth,
                            const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    Adds a frame around a rectangle
    @param distance from the rectangle to the middle of the lines of the frame, negative for a frame inside it
    */
    static void addFrame(Gizmo2DDrawList* out, const int r[4], double distance, const ColorRgb& color, double width);

    /**
    @param rectangles the left, top, right and bottom of each one, one after the other
    */
    static bool overlaps(const java::ArrayList<int>& rectangles, const int r[4]);

    /**
    Adds the number of each patch in the upper left corner of its frame, at the right of the numbers that are there,
    when the frame has room for it
    */
    static void addNumbers(Gizmo2DDrawList* out, const DoomTextureComposition& composition,
                           const DoomTextureCompositionLayout& layout, int selectedPatch,
                           const InputGizmo2DPainter::TextMeasurer* measurer);
};

#endif
