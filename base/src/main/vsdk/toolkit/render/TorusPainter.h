#ifndef __TORUS_PAINTER__
#define __TORUS_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Gizmo3DDrawList;
class GizmoPrimitiveSink;
class Torus;

/**
Points, wires and vertex normals of a torus, on the grid of majorSegments x
minorSegments points at the angles w = 2 pi i / majorSegments (along the
major circle) and v = 2 pi j / minorSegments (along the minor circle), see
`GeometryTessellator::torusPoint` and `GeometryTessellator::torusNormal`. Its
surface is `GeometryTessellator::tessellateTorus` on the same grid.

C++ counterpart of Java's `vsdk.toolkit.render.TorusPainter`.
*/
class TorusPainter {
public:
    static const ColorRgb POINT_COLOR;
    static const ColorRgb WIRE_COLOR;
    static const ColorRgb NORMAL_COLOR;
    /// Length of the vertex normals
    static constexpr double NORMAL_LENGTH = 0.1;
    static constexpr double POINT_SIZE = 1.0;
    static constexpr double LINE_WIDTH = 1.0;

    /**
    Adds a point for each point of the grid, row by row along the major
    circle.
    */
    static void paintPoints(Gizmo3DDrawList* out, const Torus* torus,
                            int majorSegments, int minorSegments);

    /**
    Adds, for each point (i, j) of the grid, the segment to (i, j + 1) along
    the minor circle, then the segment to (i + 1, j) along the major circle.
    */
    static void paintWires(GizmoPrimitiveSink* out, const Torus* torus,
                           int majorSegments, int minorSegments);

    /**
    Adds, for each point of the grid, a segment of `NORMAL_LENGTH` along its
    unit normal.
    */
    static void paintVertexNormals(GizmoPrimitiveSink* out,
                                   const Torus* torus, int majorSegments,
                                   int minorSegments);

private:
    TorusPainter();

    static Vector3Dd pointAt(const Torus* torus, int i, int j,
                             int majorSegments, int minorSegments);
};

#endif
