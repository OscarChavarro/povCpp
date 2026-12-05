#ifndef __MESH_NORMAL_LINES__
#define __MESH_NORMAL_LINES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Line sets that show the normals of triangle arrays (as built by
`TriangleArrayBuilder`: three consecutive vertices per triangle), drawn by
the mesh renderers when the `RendererConfiguration` asks for the vertex
normals or for the triangle normals.

Each line starts a little away from the surface (`NORMAL_START_EPSILON`
times the characteristic size of the mesh) so it is not hidden by the
surface, and is `VERTEX_NORMAL_SCALE` (or `TRIANGLE_NORMAL_SCALE`) times
that size long. The results are arrays of x, y, z coordinates, two points
per line.

C++ counterpart of Java's `vsdk.toolkit.render.MeshNormalLines`.
*/
class MeshNormalLines {
public:
    /// Length of the vertex normals, relative to the characteristic size
    static constexpr double VERTEX_NORMAL_SCALE = 0.10;
    /// Length of the triangle normals, relative to the characteristic size
    static constexpr double TRIANGLE_NORMAL_SCALE = 0.12;
    /// Gap between the surface and the lines, relative to the characteristic size
    static constexpr double NORMAL_START_EPSILON = 0.002;
    /// Smallest characteristic size used
    static constexpr double MINIMUM_SIZE = 1e-6;
    static const ColorRgb VERTEX_NORMAL_COLOR;
    static const ColorRgb TRIANGLE_NORMAL_COLOR;

    /**
    @param positions x, y, z of each vertex
    @param normals x, y, z of the normal of each vertex
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per vertex, along its normal
    */
    static java::ArrayList<float> buildVertexNormalLines(
        const java::ArrayList<float>& positions,
        const java::ArrayList<float>& normals, int vertexCount,
        double characteristicSize);

    /**
    @param positions x, y, z of each vertex, three vertices per triangle
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per triangle, from its centroid along its unit normal
    (+z if it is degenerate), turned to point away from the origin
    */
    static java::ArrayList<float> buildTriangleNormalLines(
        const java::ArrayList<float>& positions, int vertexCount,
        double characteristicSize);

    /**
    @param vertexCount number of vertices
    @param color color of all of them
    @return r, g, b of each vertex
    */
    static java::ArrayList<float> buildUniformColors(int vertexCount,
                                                     const ColorRgb& color);

private:
    MeshNormalLines();

    static void addLine(java::ArrayList<float>& lines, float sx, float sy,
                        float sz, float nx, float ny, float nz, float length);
};

#endif
