#ifndef __DOOM_MAP_THING_SHAPE__
#define __DOOM_MAP_THING_SHAPE__

/**
The outline of the block that stands for a thing of a map of the Doom engine (DoomMapThingPainter), seen from
above: an arrow that points where the thing faces, a star of six points, a cross, a diamond, a square, an octagon
or a triangle

C++ port of Java's `vsdk.toolkit.render.doom.DoomMapThingShape`.
C++ port note: Java's `values()` is `DoomMapThingShapeUtil::values`, with
`COUNT` constants, and `ordinal()` the value of the constant.
*/
enum class DoomMapThingShape {
    ARROW,
    STAR,
    CROSS,
    DIAMOND,
    SQUARE,
    OCTAGON,
    TRIANGLE
};

class DoomMapThingShapeUtil {
public:
    /// The number of constants, as the length of Java's `values()`
    static const int COUNT = 7;

    /** @return the COUNT constants, in the order of Java's `values()` */
    static const DoomMapThingShape* values()
    {
        static const DoomMapThingShape VALUES[COUNT] = {
            DoomMapThingShape::ARROW,
            DoomMapThingShape::STAR,
            DoomMapThingShape::CROSS,
            DoomMapThingShape::DIAMOND,
            DoomMapThingShape::SQUARE,
            DoomMapThingShape::OCTAGON,
            DoomMapThingShape::TRIANGLE
        };
        return VALUES;
    }

private:
    DoomMapThingShapeUtil() {}
};

#endif
