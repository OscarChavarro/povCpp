#ifndef __THICK_LINE_TESSELLATOR__
#define __THICK_LINE_TESSELLATOR__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"

/**
Turns a set of segments into the triangles of lines of a given width in
pixels, for the presentations that can not draw wide lines (the core
profiles of OpenGL and WebGL accept only lines of one pixel).

Each segment is clipped in homogeneous coordinates (see
`HomogeneousClipper`), divided by w and widened in the image plane: it
becomes a rectangle of two triangles, perpendicular to its direction in
pixels, whose vertices are given in normalized device coordinates (the depth
of each end is kept, so the depth test still applies to the line).
*/
class ThickLineTessellator {
private:
    java::ArrayList<float> positions;
    java::ArrayList<float> colors;

    void addVertex(const Vector4Dd& ndc, double offsetX, double offsetY,
                   const java::ArrayList<float>& inColors, long colorIndex);

public:
    /**
    @param modelViewProjection matrix that takes the positions to clip space
    @param inPositions x, y, z of the two ends of each segment
    @param inColors r, g, b of each end of each segment
    @param lineWidth width of the lines, in pixels
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    */
    ThickLineTessellator(const Matrix4x4d& modelViewProjection,
                         const java::ArrayList<float>& inPositions,
                         const java::ArrayList<float>& inColors,
                         double lineWidth, double viewportWidth,
                         double viewportHeight);

    /**
    @return x, y, z of the vertices of the triangles, in normalized device
    coordinates
    */
    const java::ArrayList<float>& getPositions() const;

    /**
    @return r, g, b of the vertices of the triangles
    */
    const java::ArrayList<float>& getColors() const;
};

#endif
