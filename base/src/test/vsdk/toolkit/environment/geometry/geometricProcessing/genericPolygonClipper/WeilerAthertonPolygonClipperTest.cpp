#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"

// The regions given by the clipper are compared, by sampling points, with the
// point in polygon test of the operands.
static const double MARGIN = 2.0e-4;
static const double PI = 3.14159265358979323846;

class TestRandom {
  private:
    unsigned long state;

  public:
    TestRandom(unsigned long seed) : state(seed) {}

    double next() {
        state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
        return (double)(state >> 8) / (double)(0x7fffffffUL >> 8);
    }

    int next(int limit) {
        const int value = (int)(next() * limit);
        return value < limit ? value : limit - 1;
    }
};

// Contour around a center, with the radius of each vertex between two limits
static void addStar(
    Polygon2D &polygon, TestRandom &random, double cx, double cy, double low, double high, bool hole)
{
    // With less vertices the contour could go through its hole
    const int n = 8 + random.next(6);
    java::ArrayList<Vertex2D> vertexes;
    int i;
    for ( i = 0; i < n; i++ ) {
        const double angle = (i + 0.7*random.next())*2*PI/n;
        const double radius = low + (high - low)*random.next();
        vertexes.add(Vertex2D(cx + radius*cos(angle), cy + radius*sin(angle)));
    }
    for ( i = 0; i < n; i++ ) {
        const Vertex2D v = vertexes.get(hole ? n - 1 - i : i);
        polygon.addVertex(v.x, v.y);
    }
}

// Columns with integer coordinates: two of them have many edges in common
static void addStairs(Polygon2D &polygon, TestRandom &random)
{
    const int x = random.next(4);
    const int y = random.next(3);
    const int n = 1 + random.next(4);
    int last = 0;
    polygon.addVertex(x, y);
    polygon.addVertex(x + n, y);
    for ( int i = n - 1; i >= 0; i-- ) {
        int height = 1 + random.next(4);
        if ( height == last ) {
            height++;
        }
        polygon.addVertex(x + i + 1, y + height);
        polygon.addVertex(x + i, y + height);
        last = height;
    }
}

static void addOperand(Polygon2D &polygon, TestRandom &random, int kind)
{
    const double cx = 2*random.next();
    const double cy = 2*random.next();
    switch ( kind ) {
      case 0:
        addStar(polygon, random, cx, cy, 1.5, 1.5, false);
        break;
      case 1:
        addStar(polygon, random, cx, cy, 1, 2, false);
        break;
      case 2:
        addStar(polygon, random, cx, cy, 1, 2, false);
        polygon.nextLoop();
        addStar(polygon, random, cx, cy, 0.2, 0.6, true);
        break;
      default:
        addStairs(polygon, random);
        break;
    }
}

static void addRectangle(Polygon2D &polygon, double x0, double y0, double x1, double y1)
{
    polygon.addVertex(x0, y0);
    polygon.addVertex(x1, y0);
    polygon.addVertex(x1, y1);
    polygon.addVertex(x0, y1);
}

static double areaOf(const Polygon2D &polygon)
{
    double area = 0;
    for ( long int i = 0; i < polygon.loops.size(); i++ ) {
        const _Polygon2DContour *contour = polygon.loops.get(i);
        const long int n = contour->vertices.size();
        for ( long int j = 0; j < n; j++ ) {
            const Vertex2D a = contour->vertices.get(j);
            const Vertex2D b = contour->vertices.get((j + 1) % n);
            area += (a.x*b.y - b.x*a.y)/2;
        }
    }
    return area;
}

static bool contains(const Polygon2D &polygon, double x, double y)
{
    bool inside = false;
    for ( long int i = 0; i < polygon.loops.size(); i++ ) {
        const _Polygon2DContour *contour = polygon.loops.get(i);
        const long int n = contour->vertices.size();
        for ( long int j = 0; j < n; j++ ) {
            const Vertex2D a = contour->vertices.get(j);
            const Vertex2D b = contour->vertices.get((j + 1) % n);
            if ( (a.y > y) != (b.y > y) && x < (b.x - a.x)*(y - a.y)/(b.y - a.y) + a.x ) {
                inside = !inside;
            }
        }
    }
    return inside;
}

static bool isNearBorder(const Polygon2D &polygon, double x, double y)
{
    for ( long int i = 0; i < polygon.loops.size(); i++ ) {
        const _Polygon2DContour *contour = polygon.loops.get(i);
        const long int n = contour->vertices.size();
        for ( long int j = 0; j < n; j++ ) {
            const Vertex2D a = contour->vertices.get(j);
            const Vertex2D b = contour->vertices.get((j + 1) % n);
            const double dx = b.x - a.x;
            const double dy = b.y - a.y;
            double t = ((x - a.x)*dx + (y - a.y)*dy)/(dx*dx + dy*dy);
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const double ex = a.x + t*dx - x;
            const double ey = a.y + t*dy - y;
            if ( ex*ex + ey*ey < MARGIN*MARGIN ) {
                return true;
            }
        }
    }
    return false;
}

TEST(WeilerAthertonPolygonClipperTest, GivesTheRegionsOfRandomPolygons)
{
    for ( int kind = 0; kind < 4; kind++ ) {
        TestRandom random(17 + kind);
        for ( int k = 0; k < 150; k++ ) {
            // 1. Arrange
            Polygon2D a;
            Polygon2D b;
            Polygon2D inner;
            Polygon2D outer;
            Polygon2D both;
            WeilerAthertonPolygonClipper clipper;
            int errors = 0;
            addOperand(a, random, kind);
            addOperand(b, random, kind);

            // Action
            clipper.clipPolygons(&b, &a, &inner, &outer);
            const bool abandoned = clipper.isLastClipAbandoned();
            clipper.unionPolygons(&a, &b, &both);

            // Assert
            for ( int i = 0; i < 30*30; i++ ) {
                const double x = -2.03 + (i % 30)*0.34;
                const double y = -2.04 + (i/30)*0.34;
                if ( isNearBorder(a, x, y) || isNearBorder(b, x, y) ) {
                    continue;
                }
                const bool inA = contains(a, x, y);
                const bool inB = contains(b, x, y);
                if ( contains(inner, x, y) != (inA && inB) ||
                     contains(outer, x, y) != (inA && !inB) ||
                     contains(both, x, y) != (inA || inB) ) {
                    errors++;
                }
            }
            EXPECT_FALSE(abandoned);
            EXPECT_EQ(0, errors);
        }
    }
}

TEST(WeilerAthertonPolygonClipperTest, GivesTheAreasOfRectangles)
{
    // Subject, clip, and area of the intersection
    const double cases[][9] = {
        {0, 0, 4, 4, 1, 1, 2, 2, 1}, {1, 1, 2, 2, 0, 0, 4, 4, 1},
        {0, 0, 1, 1, 2, 2, 3, 3, 0}, {0, 0, 1, 1, 0, 0, 1, 1, 1},
        // With edges in common: one, two or three, and from outside
        {0, 1, 1, 2, 0, 0, 4, 4, 1}, {0, 0, 1, 1, 0, 0, 4, 4, 1},
        {0, 0, 1, 4, 0, 0, 4, 4, 4}, {0, 0, 4, 4, 0, 0, 1, 4, 4},
        {0, 0, 1, 1, 1, 0, 2, 1, 0}, {0, 0, 1, 1, 1, 1, 2, 2, 0}
    };
    for ( int i = 0; i < 10; i++ ) {
        // 1. Arrange
        const double *c = cases[i];
        const double subjectArea = (c[2] - c[0])*(c[3] - c[1]);
        const double clipArea = (c[6] - c[4])*(c[7] - c[5]);
        Polygon2D subject;
        Polygon2D clip;
        Polygon2D inner;
        Polygon2D outer;
        Polygon2D both;
        WeilerAthertonPolygonClipper clipper;
        addRectangle(subject, c[0], c[1], c[2], c[3]);
        addRectangle(clip, c[4], c[5], c[6], c[7]);

        // Action
        clipper.clipPolygons(&clip, &subject, &inner, &outer);
        clipper.unionPolygons(&subject, &clip, &both);

        // Assert
        EXPECT_NEAR(c[8], areaOf(inner), 1.0e-9);
        EXPECT_NEAR(subjectArea - c[8], areaOf(outer), 1.0e-9);
        EXPECT_NEAR(subjectArea + clipArea - c[8], areaOf(both), 1.0e-9);
    }
}

// The vertices used to be removed, as the angles between the edges are small
TEST(WeilerAthertonPolygonClipperTest, KeepsTheVerticesOfACircle)
{
    // 1. Arrange
    Polygon2D circle;
    Polygon2D half;
    Polygon2D inner;
    Polygon2D outer;
    WeilerAthertonPolygonClipper clipper;
    for ( int i = 0; i < 720; i++ ) {
        circle.addVertex(cos((i + 0.5)*PI/360), sin((i + 0.5)*PI/360));
    }
    addRectangle(half, 0, -2, 2, 2);

    // Action
    clipper.clipPolygons(&half, &circle, &inner, &outer);

    // Assert
    EXPECT_NEAR(PI/2, areaOf(inner), 1.0e-4);
    EXPECT_NEAR(PI/2, areaOf(outer), 1.0e-4);
}
