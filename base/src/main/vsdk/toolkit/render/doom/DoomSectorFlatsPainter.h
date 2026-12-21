#ifndef __DOOM_SECTOR_FLATS_PAINTER__
#define __DOOM_SECTOR_FLATS_PAINTER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class DoomSector;
class DoomSkyBackground;
class Gizmo2DDrawList;

/**
Places the flats of a DoomSector in the HUD of a viewport: its ceiling over its floor, in the upper left corner, each one
as a square of SIZE_FRACTION of the smaller side of the viewport with its name over it, such as "Ceiling: CEIL3_5". A
flat that is the one of the sky shows the texture of the sky, as the engine does, and its name says so.

An adapter draws, in this order: the list of paintBackground (gray where a flat is missing), each flat that has an image
as a textured rectangle (calculateRectangle and calculateTextureCoordinates), and the list of paintFrame (the yellow
frame of each flat and its name over it, over black).

C++ port of Java's `vsdk.toolkit.render.doom.DoomSectorFlatsPainter`.

C++ port note: the arrays of numbers are given in a parameter, where Java returns them.
*/
class DoomSectorFlatsPainter {
public:
    static constexpr int CEILING = 0;
    static constexpr int FLOOR = 1;
    static constexpr double SIZE_FRACTION = 0.22;
    /// The distance from the flats to the sides of the viewport, in pixels
    static constexpr int MARGIN = 24;
    static constexpr double FRAME_WIDTH = 3.0;
    static constexpr int FONT_SIZE = 20;
    /// The room for the name over each flat, in pixels
    static constexpr int NAME_HEIGHT = 32;

    /**
    The side of each flat, in pixels
    */
    static double getSize(int viewportWidth, int viewportHeight);

    /**
    The place of a flat in the viewport
    @param flat CEILING or FLOOR
    @param outRectangle receives its left, top, right and bottom, in pixels
    from the upper left corner of the viewport
    */
    static void calculateRectangle(int flat, int viewportWidth,
                                   int viewportHeight, double outRectangle[4]);

    /**
    The texture coordinates of a flat, for an image of width x height texels
    whose rows go up from 0, as those of VITRAL: the whole image of a flat,
    upright, and the square of the left of a wider one, such as a sky
    @param outCoordinates receives the ones at its left, top, right and bottom
    */
    static void calculateTextureCoordinates(int width, int height,
                                            double outCoordinates[4]);

    /**
    The name of the flat of a sector, as the WAD names it
    @param flat CEILING or FLOOR
    */
    static const java::String& getFlatName(const DoomSector& sector, int flat);

    /**
    Whether the flat of a sector is the one of the sky
    @param flat CEILING or FLOOR
    */
    static bool isSky(const DoomSector& sector, int flat,
                      const DoomSkyBackground& sky);

    /**
    The name of the image that a flat of a sector shows: the flat, or the wall
    texture of the sky (see isSky)
    @param flat CEILING or FLOOR
    */
    static java::String getImageName(const DoomSector& sector, int flat,
                                     const DoomSkyBackground& sky);

    /**
    The name over a flat, such as "Ceiling: CEIL3_5" or
    "Ceiling: F_SKY1 (sky SKY1)", with "-" for a flat without a name
    @param flat CEILING or FLOOR
    */
    static java::String getLabel(const DoomSector& sector, int flat,
                                 const DoomSkyBackground& sky);

    /**
    Adds what is behind the images of the flats
    */
    static void paintBackground(Gizmo2DDrawList* out, int viewportWidth,
                                int viewportHeight);

    /**
    Adds the frame of each flat, with its name over it
    @param measurer measures the text as the backend draws it, to put it over
    black
    */
    static void paintFrame(Gizmo2DDrawList* out, const DoomSector& sector,
                           const DoomSkyBackground& sky, int viewportWidth,
                           int viewportHeight,
                           const InputGizmo2DPainter::TextMeasurer* measurer);

private:
    DoomSectorFlatsPainter();
};

#endif
