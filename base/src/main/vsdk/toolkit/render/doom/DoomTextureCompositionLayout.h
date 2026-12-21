#ifndef __DOOM_TEXTURE_COMPOSITION_LAYOUT__
#define __DOOM_TEXTURE_COMPOSITION_LAYOUT__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomTextureComposition;

/**
The places of a DoomTextureComposition in the HUD of a viewport: at the right, the column of its labels
(DoomTextureCompositionPainter); at the left of it, the composed texture and its patches taken apart, in rows, beside
the texture or under it, whichever gives the larger pictures. Each patch has over it the lines that tell which one it
is.

The patches have the largest whole factor with which all of them fit with their lines, and the texture that one or a
larger one when there is room. With so many patches that they do not fit with their lines at the size of their texels,
their lines are only their number, and after that they are reduced.

All the rectangles are left, top, right and bottom, in whole pixels from the upper left corner of the viewport.

C++ port of Java's `vsdk.toolkit.render.doom.DoomTextureCompositionLayout`.
C++ port notes: the composition is not owned, and it must live as long as its layout; the rectangles are given in a
parameter, where Java returns them.
*/
class DoomTextureCompositionLayout {
private:
    static constexpr int SMALLEST_FRACTION = 8;

    const DoomTextureComposition* composition;
    int columnWidth;
    java::ArrayList<double> lineWidths;
    java::ArrayList<double> numberWidths;
    int roomWidth;
    int roomHeight;
    int texture[4];
    /// The left, top, right and bottom of each patch, one after the other
    java::ArrayList<int> tiles;
    int textureScale;
    double patchScale;
    bool detailed;
    bool beside;
    // The size of the rows of patches of the last call to arrange
    int rowsWidth;
    int rowsHeight;

    static double widestOf(const java::ArrayList<java::String>& labels, int fontSize,
                           const InputGizmo2DPainter::TextMeasurer* measurer);

    void chooseScales();

    /**
    Takes the scales when the pictures fit with them, with the larger texture that the patches leave room for
    */
    bool choose(int scale, double ofPatches, bool withLines, int largest);

    bool fits(int scale, double ofPatches, bool withLines, bool atTheSide);

    /**
    Puts the pictures of the patches in rows, from the upper left corner of the rows
    @return whether each patch is as narrow as the rows
    */
    bool arrange(int width, double scale, bool withLines);

public:
    static constexpr int TILE_FONT_SIZE = 14;
    static constexpr int TILE_LINE_HEIGHT = 20;
    /** The distance between the pictures of the patches, in pixels */
    static constexpr int TILE_GAP = 14;

    /**
    @param inComposition the texture to place
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param measurer measures the text as the backend draws it
    */
    DoomTextureCompositionLayout(const DoomTextureComposition& inComposition, int viewportWidth, int viewportHeight,
                                 const InputGizmo2DPainter::TextMeasurer* measurer);

    /** @return the width of the column of the labels, with the lines of any patch */
    int getColumnWidth() const;

    int getTextureScale() const;

    /** @return the factor of the patches taken apart, below 1 when they are reduced */
    double getPatchScale() const;

    /** @return whether the lines of each patch tell its name and its place, or only its number */
    bool isDetailed() const;

    void getTextureRectangle(int outRectangle[4]) const;

    /** Gives the picture of a patch taken apart */
    void getPatchRectangle(int patch, int outRectangle[4]) const;

    /**
    Gives the patch inside the texture, cut to it
    @return false when it is out of the texture, where Java gives null
    */
    bool getPatchFrame(int patch, int outRectangle[4]) const;
};

inline int DoomTextureCompositionLayout::getColumnWidth() const
{
    return columnWidth;
}

inline int DoomTextureCompositionLayout::getTextureScale() const
{
    return textureScale;
}

inline double DoomTextureCompositionLayout::getPatchScale() const
{
    return patchScale;
}

inline bool DoomTextureCompositionLayout::isDetailed() const
{
    return detailed;
}

#endif
