#ifndef __DOOM_LINE_SIDE_INDEX__
#define __DOOM_LINE_SIDE_INDEX__

/**
The values of the side of a line (DoomLine::getFrontSide, DoomLine::getBackSide) that are not an index in
DoomMap::getLineSides().

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomLineSideIndex`.
C++ port note: the Java enum field `index` is `DoomLineSideIndexUtil::getIndex`.
*/
enum class DoomLineSideIndex {
    /// The line has not that side
    NO_SIDE
};

class DoomLineSideIndexUtil {
public:
    /**
    The value in a record of the LINEDEFS lump
    */
    static int getIndex(DoomLineSideIndex side)
    {
        switch ( side ) {
          case DoomLineSideIndex::NO_SIDE: default: return -1;
        }
    }

private:
    DoomLineSideIndexUtil() {}
};

#endif
