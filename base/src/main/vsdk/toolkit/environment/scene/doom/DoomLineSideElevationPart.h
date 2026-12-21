#ifndef __DOOM_LINE_SIDE_ELEVATION_PART__
#define __DOOM_LINE_SIDE_ELEVATION_PART__

#include "java/lang/String.h"

/**
A rectangle of a wall seen from the front (DoomLineSideElevation): its place along the wall and in height, in map units,
and the texels of its image at its corners. The column goes from firstColumn to lastColumn with the length of the wall,
and the row from bottomRow to topRow with the height; they repeat with the size of the image, and those of a scrolling
part are one column further at each tic.

C++ port of Java's `vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart`.
C++ port note: it is a value, copied where Java shares the reference; the default one, which the lists need, is empty.
*/
class DoomLineSideElevationPart
{
  private:
    java::String image;
    double start;
    double end;
    double bottom;
    double top;
    double firstColumn;
    double lastColumn;
    double bottomRow;
    double topRow;
    bool scrolling;
    int sidePart;

  public:
    // Only used by ArrayList
    DoomLineSideElevationPart();
    DoomLineSideElevationPart(const java::String &inImage, double inStart, double inEnd, double inBottom, double inTop,
                              double inFirstColumn, double inLastColumn, double inBottomRow, double inTopRow,
                              bool inScrolling, int inSidePart);

    const java::String &getImage() const;
    double getStart() const;
    double getEnd() const;
    double getBottom() const;
    double getTop() const;
    double getFirstColumn() const;
    double getLastColumn() const;
    double getBottomRow() const;
    double getTopRow() const;
    bool isScrolling() const;
    int getSidePart() const;
};

inline DoomLineSideElevationPart::DoomLineSideElevationPart()
    : image(), start(0.0), end(0.0), bottom(0.0), top(0.0), firstColumn(0.0), lastColumn(0.0), bottomRow(0.0),
      topRow(0.0), scrolling(false), sidePart(0)
{
}

inline DoomLineSideElevationPart::DoomLineSideElevationPart(const java::String &inImage, double inStart, double inEnd,
                                                            double inBottom, double inTop, double inFirstColumn,
                                                            double inLastColumn, double inBottomRow, double inTopRow,
                                                            bool inScrolling, int inSidePart)
    : image(inImage), start(inStart), end(inEnd), bottom(inBottom), top(inTop), firstColumn(inFirstColumn),
      lastColumn(inLastColumn), bottomRow(inBottomRow), topRow(inTopRow), scrolling(inScrolling), sidePart(inSidePart)
{
}

/**
The name of its wall texture, or empty when the side has none there
*/
inline const java::String &DoomLineSideElevationPart::getImage() const
{
    return image;
}

/**
The distances of its ends from the start of the side
*/
inline double DoomLineSideElevationPart::getStart() const
{
    return start;
}

inline double DoomLineSideElevationPart::getEnd() const
{
    return end;
}

inline double DoomLineSideElevationPart::getBottom() const
{
    return bottom;
}

inline double DoomLineSideElevationPart::getTop() const
{
    return top;
}

inline double DoomLineSideElevationPart::getFirstColumn() const
{
    return firstColumn;
}

inline double DoomLineSideElevationPart::getLastColumn() const
{
    return lastColumn;
}

inline double DoomLineSideElevationPart::getBottomRow() const
{
    return bottomRow;
}

inline double DoomLineSideElevationPart::getTopRow() const
{
    return topRow;
}

inline bool DoomLineSideElevationPart::isScrolling() const
{
    return scrolling;
}

/**
The part of the side that it belongs to: DoomMapDynamicState::UPPER, MIDDLE or LOWER
*/
inline int DoomLineSideElevationPart::getSidePart() const
{
    return sidePart;
}

#endif
