#ifndef __POLYGON_MEASURER__
#define __POLYGON_MEASURER__

class Polygon2D;

class BoundingBox2D {
public:
    double minX;
    double minY;
    double maxX;
    double maxY;

    double width() const { return maxX - minX; }
    double height() const { return maxY - minY; }
};

// Properties of a polygon whose interior is defined by the even-odd rule. They do
// not depend on any triangulation, so they are used to verify them.
class PolygonMeasurer {
public:
    static BoundingBox2D boundingBox(const Polygon2D& polygon);
    static double area(const Polygon2D& polygon);
    static bool contains(const Polygon2D& polygon, double x, double y);
};

#endif
