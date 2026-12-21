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

TEST(WeilerAthertonPolygonClipperTest, HandlesCollapsedContours)
{
    Polygon2D subject;
    const double points[][2] = {
        {1.1663464011355331, 8.8817841970012523e-16},
        {1.2249999999999988, 8.4777074610452422e-16},
        {1.1226269416886401, 0.109893636533873},
        {-0.17315599999999964, 1.5008679999999999},
        {2.8344659952495022e-10, -2.4568347076153336e-09},
        {1.1663464028388262, -3.7252902984619141e-09}
    };
    Polygon2D clip;
    const double clipPoints[][2] = {
        {0.027040842138776888, 1.2859642023786035},
        {-0.17315599999999964, 1.5008680000000005},
        {-0.1286398698419923, 1.1150145774331337},
        {2.2204460492503131e-16, 0},
        {0.98678902164101601, 0},
        {0.99696294399088314, 0.24478922250327634}
    };
    for (int i = 0; i < 6; ++i) {
        subject.addVertex(points[i][0], points[i][1]);
        clip.addVertex(clipPoints[i][0], clipPoints[i][1]);
    }
    Polygon2D inner;
    Polygon2D outer;
    WeilerAthertonPolygonClipper clipper;
    clipper.clipPolygons(&clip, &subject, &inner, &outer);

    Polygon2D degenerate;
    degenerate.addVertex(0, 0);
    degenerate.addVertex(0, 0);
    degenerate.addVertex(0, 0);
    clipper.clipPolygons(&clip, &degenerate, &inner, &outer);
    for (long i = 0; i < inner.loops.size(); ++i) {
        EXPECT_EQ(0, inner.loops.get(i)->vertices.size());
    }
}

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

TEST(WeilerAthertonPolygonClipperTest, ClipsRectanglesAtDifferentScales)
{
    const double scales[] = {0.001, 1.0, 1000.0};
    for (int i = 0; i < 3; ++i) {
        const double s = scales[i];
        Polygon2D subject;
        Polygon2D clip;
        Polygon2D inner;
        Polygon2D outer;
        addRectangle(subject, 0, 0, 2 * s, 2 * s);
        addRectangle(clip, s, -s, 3 * s, s);
        WeilerAthertonPolygonClipper clipper;
        clipper.clipPolygons(&clip, &subject, &inner, &outer);
        EXPECT_FALSE(clipper.isLastClipAbandoned());
        EXPECT_NEAR(s * s, std::fabs(areaOf(inner)), s * s * 1.0e-8);
        EXPECT_NEAR(3 * s * s, std::fabs(areaOf(outer)), s * s * 1.0e-8);
    }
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

// The vertex (5, 0.4995) is under the edge, at less than the tolerance
TEST(WeilerAthertonPolygonClipperTest, KeepsOutsideAContourTouchingAnEdgeWithAVertex)
{
    Polygon2D subject;
    Polygon2D clip;
    Polygon2D inner;
    Polygon2D outer;
    subject.addVertex(0, 0);
    subject.addVertex(10, 0);
    subject.addVertex(10, 1);
    clip.addVertex(5, 0.4995);
    clip.addVertex(6, 3);
    clip.addVertex(4, 3);

    WeilerAthertonPolygonClipper clipper;
    clipper.clipPolygons(&clip, &subject, &inner, &outer);

    EXPECT_NEAR(0.0, areaOf(inner), 1.0e-12);
    EXPECT_NEAR(5.0, areaOf(outer), 1.0e-9);
}

// The edge to (5, 0.0003) crosses the one of the square with a small angle
TEST(WeilerAthertonPolygonClipperTest, FindsTheCutAtAVertexWithASmallAngle)
{
    Polygon2D subject;
    Polygon2D clip;
    Polygon2D inner;
    Polygon2D outer;
    addRectangle(subject, 0, 0, 10, 10);
    clip.addVertex(0.5, -0.03);
    clip.addVertex(5, 0.0003);
    clip.addVertex(9, 5);
    clip.addVertex(2, 8);

    WeilerAthertonPolygonClipper clipper;
    clipper.clipPolygons(&clip, &subject, &inner, &outer);

    EXPECT_NEAR(areaOf(clip), areaOf(inner), 0.1);
    EXPECT_NEAR(100.0, areaOf(inner) + areaOf(outer), 0.01);
}

// Helpers of the tests of degenerate operands: a margin relative to the size
// of the operands, and the crossings between the edges of a result

static double diagonalOf(const Polygon2D &a, const Polygon2D &b)
{
    double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;
    const Polygon2D *polygons[] = {&a, &b};
    for ( int p = 0; p < 2; p++ ) {
        for ( long int i = 0; i < polygons[p]->loops.size(); i++ ) {
            const _Polygon2DContour *contour = polygons[p]->loops.get(i);
            for ( long int j = 0; j < contour->vertices.size(); j++ ) {
                const Vertex2D v = contour->vertices.get(j);
                minX = v.x < minX ? v.x : minX;
                maxX = v.x > maxX ? v.x : maxX;
                minY = v.y < minY ? v.y : minY;
                maxY = v.y > maxY ? v.y : maxY;
            }
        }
    }
    return sqrt((maxX - minX)*(maxX - minX) + (maxY - minY)*(maxY - minY));
}

static double distanceToBorder(const Polygon2D &polygon, double x, double y)
{
    double best = 1e300;
    for ( long int i = 0; i < polygon.loops.size(); i++ ) {
        const _Polygon2DContour *contour = polygon.loops.get(i);
        const long int n = contour->vertices.size();
        for ( long int j = 0; j < n; j++ ) {
            const Vertex2D a = contour->vertices.get(j);
            const Vertex2D b = contour->vertices.get((j + 1) % n);
            const double dx = b.x - a.x;
            const double dy = b.y - a.y;
            const double length2 = dx*dx + dy*dy;
            double t = length2 > 0 ? ((x - a.x)*dx + (y - a.y)*dy)/length2 : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const double ex = a.x + t*dx - x;
            const double ey = a.y + t*dy - y;
            const double d = sqrt(ex*ex + ey*ey);
            best = d < best ? d : best;
        }
    }
    return best;
}

static double sideOf(const Vertex2D &a, const Vertex2D &b, const Vertex2D &c)
{
    return (b.x - a.x)*(c.y - a.y) - (b.y - a.y)*(c.x - a.x);
}

// Edges that cross at a point inside both; collinear ones do not count
static int countCrossings(const Polygon2D &polygon)
{
    java::ArrayList<Vertex2D> starts;
    java::ArrayList<Vertex2D> ends;
    for ( long int i = 0; i < polygon.loops.size(); i++ ) {
        const _Polygon2DContour *contour = polygon.loops.get(i);
        const long int n = contour->vertices.size();
        for ( long int j = 0; j < n; j++ ) {
            starts.add(contour->vertices.get(j));
            ends.add(contour->vertices.get((j + 1) % n));
        }
    }
    int crossings = 0;
    for ( long int i = 0; i < starts.size(); i++ ) {
        for ( long int j = i + 1; j < starts.size(); j++ ) {
            const Vertex2D &a = starts.get(i);
            const Vertex2D &b = ends.get(i);
            const Vertex2D &c = starts.get(j);
            const Vertex2D &d = ends.get(j);
            const double tolerance = 1.0e-12*sqrt((b.x - a.x)*(b.x - a.x) + (b.y - a.y)*(b.y - a.y))*
                sqrt((d.x - c.x)*(d.x - c.x) + (d.y - c.y)*(d.y - c.y));
            const double s1 = sideOf(c, d, a);
            const double s2 = sideOf(c, d, b);
            const double s3 = sideOf(a, b, c);
            const double s4 = sideOf(a, b, d);
            if ( fabs(s1) <= tolerance || fabs(s2) <= tolerance || fabs(s3) <= tolerance || fabs(s4) <= tolerance ) {
                continue;
            }
            if ( (s1 < 0) != (s2 < 0) && (s3 < 0) != (s4 < 0) ) {
                crossings++;
            }
        }
    }
    return crossings;
}

/**
Clips and joins two operands, and compares the results with the operands at
points of a grid over them, away from their borders (at three times the
contact distance of the clipper). Also checks that no traversal was
abandoned and that the edges of the results do not cross.
@return the number of points with a wrong result
*/
static int checkOperations(Polygon2D &clip, Polygon2D &subject, int samples)
{
    Polygon2D inner;
    Polygon2D outer;
    Polygon2D both;
    WeilerAthertonPolygonClipper clipper;
    clipper.clipPolygons(&clip, &subject, &inner, &outer);
    EXPECT_FALSE(clipper.isLastClipAbandoned());
    clipper.unionPolygons(&clip, &subject, &both);
    EXPECT_FALSE(clipper.isLastClipAbandoned());
    EXPECT_EQ(0, countCrossings(inner));
    EXPECT_EQ(0, countCrossings(outer));
    EXPECT_EQ(0, countCrossings(both));

    double minX = 1e300, maxX = -1e300, minY = 1e300, maxY = -1e300;
    const Polygon2D *polygons[] = {&clip, &subject};
    for ( int p = 0; p < 2; p++ ) {
        for ( long int i = 0; i < polygons[p]->loops.size(); i++ ) {
            const _Polygon2DContour *contour = polygons[p]->loops.get(i);
            for ( long int j = 0; j < contour->vertices.size(); j++ ) {
                const Vertex2D v = contour->vertices.get(j);
                minX = v.x < minX ? v.x : minX;
                maxX = v.x > maxX ? v.x : maxX;
                minY = v.y < minY ? v.y : minY;
                maxY = v.y > maxY ? v.y : maxY;
            }
        }
    }
    const double margin = 3.0e-4*diagonalOf(clip, subject);
    int errors = 0;
    for ( int i = 0; i < samples*samples; i++ ) {
        const double x = minX + (maxX - minX)*((i % samples) + 0.37)/samples;
        const double y = minY + (maxY - minY)*((i/samples) + 0.41)/samples;
        if ( distanceToBorder(clip, x, y) < margin || distanceToBorder(subject, x, y) < margin ) {
            continue;
        }
        const bool inClip = contains(clip, x, y);
        const bool inSubject = contains(subject, x, y);
        if ( contains(inner, x, y) != (inClip && inSubject) ||
             contains(outer, x, y) != (inSubject && !inClip) ||
             contains(both, x, y) != (inClip || inSubject) ) {
            errors++;
        }
    }
    return errors;
}

static void addContours(Polygon2D &polygon, const double *values)
{
    // Number of contours, then for each one its number of vertices and them
    const int contours = (int)values[0];
    int k = 1;
    for ( int c = 0; c < contours; c++ ) {
        if ( c > 0 ) {
            polygon.nextLoop();
        }
        const int n = (int)values[k++];
        for ( int i = 0; i < n; i++, k += 2 ) {
            polygon.addVertex(values[k], values[k + 1]);
        }
    }
}

// Operands of discontinuity meshing in RenderPark (scene 02, corridor) that
// the previous traversal abandoned: shadow pieces clipped to the same thin
// receiver, with collinear edges over each other and vertices at 1e-10
TEST(WeilerAthertonPolygonClipperTest, GivesTheRegionsOfShadowPiecesOverAReceiver)
{
    // A union: a contour of the first operand and the second one are almost
    // the same thin quadrilateral
    const double union1A[] = {2,
        4, 13.23529411764706, 6.6176470588235299, 19.565217391304351, 0,
           20, -8.0401842229833529e-17, 20, 10,
        4, 11.274999999999999, 5.6375000000000002, 15.462857142857143, 0,
           16.60481045691995, 0, 11.850701008533974, 5.9253505042669872};
    const double union1B[] = {1,
        4, 11.849303907179213, 5.9246519535896063, 16.601979240245075, 0,
           16.606205029733246, 0, 11.851389124902715, 5.9256945624513566};
    // A penumbra: two pieces that share a vertex, clipped by the receiver
    const double penumbraClip[] = {2,
        5, 5.0997893132930967, 0.026171632396127898, 5.0621900819361976, 0.026171632396128075,
           5.0516543854003322, 0.0056749455833029153, 5.0275790533050895, 0,
           5.086767760052207, 0,
        5, 4.9111456795362756, -2.3283064365386963e-10, 5.0275790533050895, 0,
           5.0409751804716398, 0.026171632396128075, 4.9670771575390766, 0.026171632396128075,
           4.9148238300230469, 0.0076580450345596828};
    const double penumbraSubject[] = {1,
        4, 5.4063120032422374, 0, 5.4207213055786676, 0.026171632396127898,
           4.5627573418771092, 0.026171632396127898, 4.5511124186450616, 0};
    // A union with an operand whose contours touch themselves
    const double union2A[] = {2,
        10, 4.901870291472294, 0, 4.8912032572703446, 0.023248075305974666,
            4.9020162654764583, 8.8817841970012523e-16, 5.0359059195921985, 0,
            5.0344799226633699, 0.0030291741003480128, 5.0360926106325401, 8.8817841970012523e-16,
            5.3280472185684209, 0, 5.3148121591368414, 0.026171632387076739,
            4.8002613793853168, 0.026171632387076649, 4.8122102534063664, 0,
        9, 4.507670302356221, 0.026171632387076649, 4.5102685401482692, 0.01985899723513276,
           4.7917836216883973, 3.0814879110195774e-33, 4.8121419033451893, 0,
           4.8002613793853168, 0.026171632387076649, 4.5110052024449292, 0.026171632387076649,
           4.5126102193714139, 0.022275005745202872, 4.7917836216883973, 0,
           4.7798856793327307, 0.026171632387076739};
    const double union2B[] = {1,
        4, 4.50629110040627, 0.026171632387076649, 4.5099382592829285, 0.017307831959653273,
           4.7890963851751174, 0, 4.7772051431620621, 0.026171632387076739};
    // A union where a vertex of the second operand, moved onto an edge of the
    // first one, would be next to the end of that edge
    const double union3A[] = {2,
        3, 13.492063492063492, 6.746031746031746, 20, 0.68181818181818343, 20, 10,
        4, 17.425152250914834, 0, 12.05270701943032, 6.0263535097151593,
           11.311252087548819, 5.6556260437744097, 15.869906097789734, 0};
    const double union3B[] = {1,
        4, 11.310486944371176, 5.6552434721855889, 15.868348642683014, 1.7763568394002505e-15,
           15.872467031818815, 0, 11.312510116230175, 5.6562550581150877};
    const double *cases[][2] = {{union1A, union1B}, {penumbraClip, penumbraSubject}, {union2A, union2B},
                                {union3A, union3B}};
    for ( int i = 0; i < 4; i++ ) {
        Polygon2D clip;
        Polygon2D subject;
        addContours(clip, cases[i][0]);
        addContours(subject, cases[i][1]);
        EXPECT_EQ(0, checkOperations(clip, subject, 200)) << "case " << i;
    }
}

// Vertices of a grid, with noise from none to the contact distance of the
// clipper: collinear edges over each other, shared vertices, contours that
// cross themselves and each other, at three scales
static void addGridOperand(Polygon2D &polygon, TestRandom &random, int kind, double scale, double noise)
{
    const int contours = kind == 1 ? 1 + random.next(3) : 1;
    for ( int c = 0; c < contours; c++ ) {
        if ( c > 0 ) {
            polygon.nextLoop();
        }
        if ( kind == 2 ) {
            const double x0 = random.next(4);
            const double y0 = random.next(4);
            const double x1 = x0 + 1 + random.next(3);
            const double y1 = y0 + 1 + random.next(3);
            const double nx = noise*(random.next() - 0.5);
            const double ny = noise*(random.next() - 0.5);
            polygon.addVertex(scale*(x0 + nx), scale*(y0 + ny));
            polygon.addVertex(scale*(x1 + nx), scale*y0);
            polygon.addVertex(scale*x1, scale*(y1 + ny));
            polygon.addVertex(scale*x0, scale*y1);
            continue;
        }
        const int n = 3 + random.next(6);
        for ( int i = 0; i < n; i++ ) {
            const double x = random.next(5) + noise*(random.next() - 0.5);
            const double y = random.next(5) + noise*(random.next() - 0.5);
            polygon.addVertex(scale*x, scale*y);
        }
    }
}

TEST(WeilerAthertonPolygonClipperTest, GivesTheRegionsOfDegeneratePolygons)
{
    const double scales[] = {1.0e-6, 1.0, 1.0e6};
    const double noises[] = {0, 1.0e-12, 1.0e-6, 5.0e-5, 3.0e-4};
    TestRandom random(41);
    for ( int k = 0; k < 900; k++ ) {
        Polygon2D clip;
        Polygon2D subject;
        const double scale = scales[k % 3];
        const double noise = noises[(k/3) % 5];
        addGridOperand(clip, random, (k/15) % 3, scale, noise);
        addGridOperand(subject, random, (k/45) % 3, scale, noise);
        EXPECT_EQ(0, checkOperations(clip, subject, 40)) << "case " << k;
    }
}

// As discontinuity meshing: trapezoids over a thin strip, some with vertices
// off its sides by 1e-10, joined one by one
TEST(WeilerAthertonPolygonClipperTest, JoinsPiecesOverAThinStrip)
{
    TestRandom random(7);
    const double width = 20;
    const double height = 0.026;
    java::ArrayList<Polygon2D*> pieces;
    Polygon2D accumulated;
    WeilerAthertonPolygonClipper clipper;
    for ( int p = 0; p < 30; p++ ) {
        const double xa = width*random.next(40)/40.0;
        const double xb = xa + width*(1 + random.next(6))/40.0;
        const double shift = width*(random.next(3) - 1)/80.0;
        Polygon2D *piece = new Polygon2D();
        const double low = p % 2 == 0 ? 0 : -2.3e-10;
        piece->addVertex(xa, low);
        piece->addVertex(xb, 0);
        piece->addVertex(xb + shift, height);
        piece->addVertex(xa + shift, p % 3 == 0 ? height*(1 - 1.0e-12) : height);
        pieces.add(piece);
        Polygon2D joined;
        clipper.unionPolygons(&accumulated, piece, &joined);
        EXPECT_FALSE(clipper.isLastClipAbandoned());
        EXPECT_EQ(0, countCrossings(joined));
        for ( long int i = 0; i < accumulated.loops.size(); i++ ) {
            delete accumulated.loops.get(i);
        }
        accumulated.loops.clear();
        for ( long int i = 0; i < joined.loops.size(); i++ ) {
            accumulated.nextLoop();
            const _Polygon2DContour *contour = joined.loops.get(i);
            for ( long int j = 0; j < contour->vertices.size(); j++ ) {
                accumulated.addVertex(contour->vertices.get(j).x, contour->vertices.get(j).y);
            }
        }
    }
    int errors = 0;
    for ( int i = 0; i < 2000; i++ ) {
        for ( int j = 0; j < 7; j++ ) {
            const double x = -1 + 23*(i + 0.37)/2000;
            const double y = height*(j + 0.5)/7;
            bool near = false;
            bool covered = false;
            for ( long int p = 0; p < pieces.size(); p++ ) {
                near = near || distanceToBorder(*pieces.get(p), x, y) < 3.0e-4*width;
                covered = covered || contains(*pieces.get(p), x, y);
            }
            if ( !near && contains(accumulated, x, y) != covered ) {
                errors++;
            }
        }
    }
    EXPECT_EQ(0, errors);
    for ( long int p = 0; p < pieces.size(); p++ ) {
        delete pieces.get(p);
    }
}

// The traversal used to stop after 5000 vertices
TEST(WeilerAthertonPolygonClipperTest, ClipsContoursOfMoreThanFiveThousandVertices)
{
    // 1. Arrange
    const int n = 20000;
    Polygon2D first;
    Polygon2D second;
    Polygon2D half;
    Polygon2D inner;
    Polygon2D outer;
    Polygon2D both;
    WeilerAthertonPolygonClipper clipper;
    for ( int i = 0; i < n; i++ ) {
        first.addVertex(cos((i + 0.5)*2*PI/n), sin((i + 0.5)*2*PI/n));
        second.addVertex(1 + cos((i + 0.25)*2*PI/n), sin((i + 0.25)*2*PI/n));
    }
    addRectangle(half, 0, -2, 2, 2);

    // Action and assert
    clipper.clipPolygons(&half, &first, &inner, &outer);
    EXPECT_FALSE(clipper.isLastClipAbandoned());
    EXPECT_NEAR(PI/2, areaOf(inner), 1.0e-6);
    EXPECT_NEAR(PI/2, areaOf(outer), 1.0e-6);
    // Two circles of radius 1 at a distance 1: lens of 2 pi/3 - sqrt(3)/2
    const double lens = 2*PI/3 - sqrt(3.0)/2;
    clipper.clipPolygons(&second, &first, &inner, &outer);
    EXPECT_FALSE(clipper.isLastClipAbandoned());
    EXPECT_NEAR(lens, areaOf(inner), 1.0e-6);
    EXPECT_NEAR(PI - lens, areaOf(outer), 1.0e-6);
    clipper.unionPolygons(&first, &second, &both);
    EXPECT_FALSE(clipper.isLastClipAbandoned());
    EXPECT_NEAR(2*PI - lens, areaOf(both), 1.0e-6);
}

// The contours of the result do not cross where they touch
TEST(WeilerAthertonPolygonClipperTest, SeparatesContoursTouchingAtAVertex)
{
    // 1. Arrange
    Polygon2D a;
    Polygon2D b;
    Polygon2D both;
    WeilerAthertonPolygonClipper clipper;
    addRectangle(a, 0, 0, 1, 1);
    addRectangle(b, 1, 1, 2, 2);

    // Action
    clipper.unionPolygons(&a, &b, &both);

    // Assert
    ASSERT_EQ(2, both.loops.size());
    EXPECT_EQ(4, both.loops.get(0)->vertices.size());
    EXPECT_EQ(4, both.loops.get(1)->vertices.size());
    EXPECT_NEAR(2.0, areaOf(both), 1.0e-12);
}

// A point is inside an operand when it is inside an odd number of contours
TEST(WeilerAthertonPolygonClipperTest, ClipsAContourThatCrossesItself)
{
    // 1. Arrange: a bow tie, clipped by its left half
    Polygon2D bowTie;
    Polygon2D left;
    Polygon2D inner;
    Polygon2D outer;
    WeilerAthertonPolygonClipper clipper;
    bowTie.addVertex(0, 0);
    bowTie.addVertex(2, 2);
    bowTie.addVertex(2, 0);
    bowTie.addVertex(0, 2);
    addRectangle(left, -1, -1, 1, 3);

    // Action
    clipper.clipPolygons(&left, &bowTie, &inner, &outer);

    // Assert: each half is a triangle, counterclockwise
    EXPECT_FALSE(clipper.isLastClipAbandoned());
    EXPECT_NEAR(1.0, areaOf(inner), 1.0e-12);
    EXPECT_NEAR(1.0, areaOf(outer), 1.0e-12);
    EXPECT_TRUE(contains(inner, 0.3, 1.0));
    EXPECT_TRUE(contains(outer, 1.7, 1.0));
    EXPECT_FALSE(contains(inner, 1.0, 0.3));
}
