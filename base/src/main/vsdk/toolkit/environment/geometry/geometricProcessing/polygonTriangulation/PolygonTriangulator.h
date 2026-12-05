#ifndef __POLYGON_TRIANGULATOR__
#define __POLYGON_TRIANGULATOR__

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.h"

class Polygon2D;

/**
Common interface of the triangulation methods. The parameters of a method, if
it has any, are given to its constructor.
*/
class PolygonTriangulator {
  public:
    virtual ~PolygonTriangulator() {}

    /**
    Covers the interior of the polygon with triangles. The loops are closed
    contours, in any orientation. A contour inside of another one is a hole,
    and so on alternately. Each method tells which polygons it supports.
    */
    virtual PolygonTriangulation triangulate(const Polygon2D& polygon) const = 0;
};

#endif
