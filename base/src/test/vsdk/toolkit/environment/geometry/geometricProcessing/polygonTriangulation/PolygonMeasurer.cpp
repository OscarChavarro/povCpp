#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.h"

class Segment {
public:
    Vertex2D low;
    Vertex2D high;

    double xAt(double y) const
    {
        return low.x + (high.x - low.x) * ((y - low.y) / (high.y - low.y));
    }
};

static java::ArrayList<Segment> collectNonHorizontalSegments(const Polygon2D& polygon)
{
    java::ArrayList<Segment> segments;
    for (long i = 0; i < polygon.loops.size(); ++i) {
        const java::ArrayList<Vertex2D>& loop = polygon.loops.get(i)->vertices;
        for (long j = 0; j < loop.size(); ++j) {
            const Vertex2D& a = loop.get(j);
            const Vertex2D& b = loop.get((j + 1) % loop.size());
            if (a.y < b.y) {
                segments.add(Segment{a, b});
            }
            else if (b.y < a.y) {
                segments.add(Segment{b, a});
            }
        }
    }
    return segments;
}

static void addCrossingHeight(const Segment& s, const Segment& t, java::ArrayList<double>& heights)
{
    const double yMin = java::Math::max(s.low.y, t.low.y);
    const double yMax = java::Math::min(s.high.y, t.high.y);
    if (yMin >= yMax) {
        return;
    }
    const double lowGap = s.xAt(yMin) - t.xAt(yMin);
    const double highGap = s.xAt(yMax) - t.xAt(yMax);
    if ((lowGap < 0.0 && highGap > 0.0) || (lowGap > 0.0 && highGap < 0.0)) {
        heights.add(yMin + (yMax - yMin) * (lowGap / (lowGap - highGap)));
    }
}

BoundingBox2D PolygonMeasurer::boundingBox(const Polygon2D& polygon)
{
    const double* minMax = polygon.getMinMax();
    const BoundingBox2D box = {minMax[0], minMax[1], minMax[3], minMax[4]};
    delete[] minMax;
    return box;
}

// The polygon is cut in horizontal slabs, at its vertices and at the crossings of
// its edges. Inside a slab, every piece of the polygon is a trapezoid.
double PolygonMeasurer::area(const Polygon2D& polygon)
{
    const java::ArrayList<Segment> segments = collectNonHorizontalSegments(polygon);
    java::ArrayList<double> heights;
    for (long i = 0; i < segments.size(); ++i) {
        heights.add(segments.get(i).low.y);
        heights.add(segments.get(i).high.y);
        for (long j = i + 1; j < segments.size(); ++j) {
            addCrossingHeight(segments.get(i), segments.get(j), heights);
        }
    }
    heights.sort(nullptr);

    double area = 0.0;
    java::ArrayList<double> crossings;
    for (long i = 0; i + 1 < heights.size(); ++i) {
        const double slabHeight = heights.get(i + 1) - heights.get(i);
        if (slabHeight == 0.0) {
            continue;
        }
        const double y = heights.get(i) + slabHeight / 2.0;
        crossings.clear();
        for (long j = 0; j < segments.size(); ++j) {
            const Segment& segment = segments.get(j);
            if (segment.low.y <= y && y < segment.high.y) {
                crossings.add(segment.xAt(y));
            }
        }
        crossings.sort(nullptr);
        for (long j = 0; j + 1 < crossings.size(); j += 2) {
            area += (crossings.get(j + 1) - crossings.get(j)) * slabHeight;
        }
    }
    return area;
}

bool PolygonMeasurer::contains(const Polygon2D& polygon, double x, double y)
{
    bool inside = false;
    const java::ArrayList<Segment> segments = collectNonHorizontalSegments(polygon);
    for (long i = 0; i < segments.size(); ++i) {
        const Segment& segment = segments.get(i);
        if (segment.low.y <= y && y < segment.high.y && x < segment.xAt(y)) {
            inside = !inside;
        }
    }
    return inside;
}
