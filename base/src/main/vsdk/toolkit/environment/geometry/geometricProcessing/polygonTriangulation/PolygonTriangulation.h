#ifndef __POLYGON_TRIANGULATION__
#define __POLYGON_TRIANGULATION__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

class Polygon2D;

/**
Triangles that cover the interior of a polygon. The vertices of the polygon
come first, loop by loop, so that their indices are the ones of the polygon. The
vertices that the triangulation method adds, if any, follow them.
*/
class PolygonTriangulation {
  private:
    java::ArrayList<Vector2Dd> vertices;
    long int inputVertexCount;

    // Three vertices per triangle
    java::ArrayList<int> triangleIndices;

  public:
    /// It has the vertices of the polygon, and no triangles.
    explicit PolygonTriangulation(const Polygon2D& polygon);

    /// Returns the index of the new vertex.
    int addVertex(const Vector2Dd& vertex);

    /// The vertices must be counterclockwise in a y-up coordinate system.
    void addTriangle(int vertexIndex0, int vertexIndex1, int vertexIndex2);

    long int getInputVertexCount() const;
    long int getVertexCount() const;
    long int getTriangleCount() const;
    const Vector2Dd& getVertex(long int vertexIndex) const;

    /// The corner is 0, 1 or 2.
    int getTriangleVertexIndex(long int triangleIndex, int corner) const;
    const Vector2Dd& getTriangleVertex(long int triangleIndex, int corner) const;

    /// Positive for counterclockwise triangles.
    double computeSignedArea(long int triangleIndex) const;
};

#endif
