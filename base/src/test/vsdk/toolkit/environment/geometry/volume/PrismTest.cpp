#include <cmath>
#include <cstdlib>
#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/EntityControlAccessor.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

/*
Exercises the parametric `Prism` (base polygon on z = 0, swept along +Z):
ray intersection and [ROTH1982] ray classification against convex and
concave bases (compared with `Box` for a rectangular base), CSG with the
Roth evaluator, point containment, the boundary representation and the
parameters exposed to generic editors.
*/
namespace {

const double EPS = 1e-9;

Ray ray(double ox, double oy, double oz, double dx, double dy, double dz)
{
    return Ray(Vector3Dd(ox, oy, oz), Vector3Dd(dx, dy, dz));
}

java::ArrayList<Vector2Dd> square(double half)
{
    java::ArrayList<Vector2Dd> polygon;
    polygon.add(Vector2Dd(-half, -half));
    polygon.add(Vector2Dd(half, -half));
    polygon.add(Vector2Dd(half, half));
    polygon.add(Vector2Dd(-half, half));
    return polygon;
}

/** "U" shape: x in [0, 3], y in [0, 2], with the notch x in [1, 2], y > 1 */
java::ArrayList<Vector2Dd> uShape()
{
    java::ArrayList<Vector2Dd> polygon;
    polygon.add(Vector2Dd(0, 0));
    polygon.add(Vector2Dd(3, 0));
    polygon.add(Vector2Dd(3, 2));
    polygon.add(Vector2Dd(2, 2));
    polygon.add(Vector2Dd(2, 1));
    polygon.add(Vector2Dd(1, 1));
    polygon.add(Vector2Dd(1, 2));
    polygon.add(Vector2Dd(0, 2));
    return polygon;
}

java::ArrayList<Vector2Dd> star(int points, double outer, double inner)
{
    java::ArrayList<Vector2Dd> polygon;
    for ( int i = 0; i < 2 * points; i++ ) {
        double a = M_PI * i / points;
        double r = i % 2 == 0 ? outer : inner;
        polygon.add(Vector2Dd(r * std::cos(a), r * std::sin(a)));
    }
    return polygon;
}

double random(double low, double high)
{
    return low + (high - low) * (std::rand() / (double)RAND_MAX);
}

}

TEST(PrismTest, given_squarePrism_when_randomRaysClassified_then_matchesBox)
{
    // 1. Arrange
    Prism prism(square(1.0), 2.0);
    Box box(Vector3Dd(-1, -1, 0), Vector3Dd(1, 1, 2));
    std::srand(12345);
    int compared = 0;

    // Action / Assert
    for ( int i = 0; i < 2000; i++ ) {
        Vector3Dd origin(random(-4, 4), random(-4, 4), random(-3, 5));
        Vector3Dd direction(random(-1, 1), random(-1, 1), random(-1, 1));
        if ( direction.length() < 0.1 ) {
            continue;
        }
        Ray r(origin, direction);
        RayCrossingQuery query(0.0, 100.0);
        RaySolidClassification fromPrism;
        RaySolidClassification fromBox;
        ASSERT_EQ(prism.classifyRay(r, query, fromPrism),
            RaySolidQueryStatus::Supported);
        ASSERT_EQ(box.classifyRay(r, query, fromBox),
            RaySolidQueryStatus::Supported);
        ASSERT_EQ(fromPrism.boundaries.size(), fromBox.boundaries.size());
        ASSERT_EQ(fromPrism.insideSegments.size(), fromBox.insideSegments.size());
        for ( long j = 0; j < fromBox.boundaries.size(); j++ ) {
            EXPECT_NEAR(fromPrism.boundaries.get(j).t, fromBox.boundaries.get(j).t, 1e-9);
        }
        for ( long j = 0; j < fromBox.insideSegments.size(); j++ ) {
            EXPECT_EQ(fromPrism.insideSegments.get(j), fromBox.insideSegments.get(j));
        }

        RayHit prismHit(RayHit::DETAIL_ALL, true);
        RayHit boxHit(RayHit::DETAIL_ALL, true);
        RayFirstHitStatus prismStatus = prism.queryFirstHit(r, query, &prismHit);
        RayFirstHitStatus boxStatus = box.queryFirstHit(r, query, &boxHit);
        ASSERT_EQ(prismStatus, boxStatus);
        if ( prismStatus == RayFirstHitStatus::Hit ) {
            EXPECT_NEAR(prismHit.getHitDistance(), boxHit.getHitDistance(), 1e-9);
            EXPECT_NEAR(prismHit.normal.dotProduct(boxHit.normal), 1.0, 1e-9);
            compared++;
        }
    }

    // Assert
    EXPECT_GT(compared, 100);
}

TEST(PrismTest, given_concavePrism_when_rayCrossesNotch_then_twoInteriorIntervals)
{
    // 1. Arrange
    Prism prism(uShape(), 1.0);
    RaySolidClassification result;
    RayHit hit(RayHit::DETAIL_ALL, true);

    // Action
    // Along x at y = 1.5, z = 0.5: inside [0,1] and [2,3]
    const RaySolidQueryStatus status1 = prism.classifyRay(ray(-1, 1.5, 0.5, 1, 0, 0),
        RayCrossingQuery(-10, 10), result);
    // The first hit from inside the notch is the inner wall of the right arm
    const RayFirstHitStatus status2 = prism.queryFirstHit(ray(1.5, 1.5, 0.5, 1, 0, 0),
        RayCrossingQuery(0, 10), &hit);

    // Assert
    ASSERT_EQ(status1, RaySolidQueryStatus::Supported);
    ASSERT_EQ(result.boundaries.size(), 4);
    EXPECT_NEAR(result.boundaries.get(0).t, 1.0, EPS);
    EXPECT_NEAR(result.boundaries.get(1).t, 2.0, EPS);
    EXPECT_NEAR(result.boundaries.get(2).t, 3.0, EPS);
    EXPECT_NEAR(result.boundaries.get(3).t, 4.0, EPS);
    EXPECT_FALSE(result.insideSegments.get(0));
    EXPECT_TRUE(result.insideSegments.get(1));
    EXPECT_FALSE(result.insideSegments.get(2));
    EXPECT_TRUE(result.insideSegments.get(3));
    EXPECT_FALSE(result.insideSegments.get(4));
    ASSERT_EQ(status2, RayFirstHitStatus::Hit);
    EXPECT_NEAR(hit.getHitDistance(), 0.5, EPS);
    EXPECT_NEAR(hit.normal.x(), -1.0, EPS);
}

TEST(PrismTest, given_concavePrism_when_rayPassesThroughVertices_then_intervalsAreConsistent)
{
    // 1. Arrange
    Prism prism(uShape(), 1.0);
    RaySolidClassification result;

    // Action
    // Line x + y = 2: enters at the convex corner (0,2), goes through the
    // reflex corner (1,1) without leaving the base, and leaves at (2,0)
    const RaySolidQueryStatus status1 = prism.classifyRay(ray(-1, 3, 0.5, 1, -1, 0),
        RayCrossingQuery(-10, 10), result);

    // Assert
    ASSERT_EQ(status1, RaySolidQueryStatus::Supported);
    ASSERT_EQ(result.boundaries.size(), 2);
    // (Ray normalizes its direction: t is a distance)
    EXPECT_NEAR(result.boundaries.get(0).t, 1.0 * std::sqrt(2.0), EPS);
    EXPECT_NEAR(result.boundaries.get(1).t, 3.0 * std::sqrt(2.0), EPS);

    // Action
    // Line y = x: inside from the corner (0,0) to the reflex corner (1,1),
    // where it enters the notch; it touches the corner (2,2) of the right arm
    const RaySolidQueryStatus status2 = prism.classifyRay(ray(-1, -1, 0.5, 1, 1, 0),
        RayCrossingQuery(-10, 10), result);

    // Assert
    ASSERT_EQ(status2, RaySolidQueryStatus::Supported);
    ASSERT_EQ(result.boundaries.size(), 2);
    EXPECT_NEAR(result.boundaries.get(0).t, 1.0 * std::sqrt(2.0), EPS);
    EXPECT_NEAR(result.boundaries.get(1).t, 2.0 * std::sqrt(2.0), EPS);

    // Action
    // Line touching the convex corner (3,0) only: no interior
    const RaySolidQueryStatus status3 = prism.classifyRay(ray(2, -1, 0.5, 1, 1, 0),
        RayCrossingQuery(-10, 10), result);

    // Assert
    ASSERT_EQ(status3, RaySolidQueryStatus::Supported);
    EXPECT_EQ(result.boundaries.size(), 0);
    ASSERT_EQ(result.insideSegments.size(), 1);
    EXPECT_FALSE(result.insideSegments.get(0));
}

TEST(PrismTest, given_prism_when_rayRunsAlongAFace_then_isIndeterminate)
{
    // 1. Arrange
    Prism prism(square(1.0), 2.0);
    RaySolidClassification result;

    // Action
    // On the wall x = 1
    const RaySolidQueryStatus status1 = prism.classifyRay(ray(1, -5, 1, 0, 1, 0),
        RayCrossingQuery(0, 10), result);
    // On the top cap plane, over the base
    const RaySolidQueryStatus status2 = prism.classifyRay(ray(-5, 0, 2, 1, 0, 0),
        RayCrossingQuery(0, 10), result);
    // On the plane of the top cap, but away from the base: a miss
    const RaySolidQueryStatus status3 = prism.classifyRay(ray(-5, 3, 2, 1, 0, 0),
        RayCrossingQuery(0, 10), result);

    // Assert
    EXPECT_EQ(status1, RaySolidQueryStatus::Indeterminate);
    EXPECT_EQ(status2, RaySolidQueryStatus::Indeterminate);
    EXPECT_EQ(status3, RaySolidQueryStatus::Supported);
    EXPECT_EQ(result.boundaries.size(), 0);
}

TEST(PrismTest, given_prism_when_verticalRays_then_capsOrNothingAreHit)
{
    // 1. Arrange
    Prism prism(uShape(), 1.0);
    RayHit hit(RayHit::DETAIL_ALL, true);

    // Action
    const RayFirstHitStatus status1 = prism.queryFirstHit(ray(0.5, 1.5, 5, 0, 0, -1),
        RayCrossingQuery(0, 10), &hit);

    // Assert
    ASSERT_EQ(status1, RayFirstHitStatus::Hit);
    EXPECT_NEAR(hit.getHitDistance(), 4.0, EPS);
    EXPECT_NEAR(hit.normal.z(), 1.0, EPS);

    // Action
    // Over the notch
    const RayFirstHitStatus status2 = prism.queryFirstHit(ray(1.5, 1.5, 5, 0, 0, -1),
        RayCrossingQuery(0, 10), &hit);
    // From below, the bottom cap
    const RayFirstHitStatus status3 = prism.queryFirstHit(ray(2.5, 0.5, -1, 0, 0, 1),
        RayCrossingQuery(0, 10), &hit);

    // Assert
    EXPECT_EQ(status2, RayFirstHitStatus::Miss);
    ASSERT_EQ(status3, RayFirstHitStatus::Hit);
    EXPECT_NEAR(hit.getHitDistance(), 1.0, EPS);
    EXPECT_NEAR(hit.normal.z(), -1.0, EPS);
}

TEST(PrismTest, given_clockwiseBase_when_constructed_then_isStoredCounterclockwiseWithOutwardWalls)
{
    // 1. Arrange
    java::ArrayList<Vector2Dd> clockwise;
    java::ArrayList<Vector2Dd> counterclockwise = square(1.0);
    for ( long i = counterclockwise.size() - 1; i >= 0; i-- ) {
        clockwise.add(counterclockwise.get(i));
    }
    Prism prism(clockwise, 1.0);
    ASSERT_TRUE(prism.hasValidParameters());

    RayHit hit(RayHit::DETAIL_ALL, true);

    // Action
    const bool intersects = prism.doIntersectionFirstHit(ray(5, 0, 0.5, -1, 0, 0), &hit);

    // Assert
    ASSERT_TRUE(intersects);
    EXPECT_NEAR(hit.getHitDistance(), 4.0, EPS);
    EXPECT_NEAR(hit.normal.x(), 1.0, EPS);
}

TEST(PrismTest, given_invalidBases_when_constructed_then_haveNoValidParameters)
{
    // 1. Arrange
    java::ArrayList<Vector2Dd> bowtie;
    bowtie.add(Vector2Dd(0, 0));
    bowtie.add(Vector2Dd(1, 1));
    bowtie.add(Vector2Dd(1, 0));
    bowtie.add(Vector2Dd(0, 1));
    java::ArrayList<Vector2Dd> collinear;
    collinear.add(Vector2Dd(0, 0));
    collinear.add(Vector2Dd(1, 0));
    collinear.add(Vector2Dd(2, 0));
    RayHit hit(RayHit::DETAIL_ALL, true);

    // Action
    const RayFirstHitStatus status = Prism(bowtie, 1.0).queryFirstHit(ray(-5, 0.5, 0.5, 1, 0, 0),
        RayCrossingQuery(0, 10), &hit);

    // Assert
    EXPECT_FALSE(Prism(bowtie, 1.0).hasValidParameters());
    EXPECT_FALSE(Prism(collinear, 1.0).hasValidParameters());

    EXPECT_FALSE(Prism(square(1.0), 0.0).hasValidParameters());
    EXPECT_EQ(status, RayFirstHitStatus::InvalidInput);
}

TEST(PrismTest, given_concavePrism_when_pointsClassified_then_notchAndCapsAreRespected)
{
    // 1. Arrange
    Prism prism(uShape(), 1.0);
    const double tol = 0.01;
    GeometryBounds bounds;
    prism.getBounds(bounds);

    // Action
    const int containment1 = prism.doContainmentTest(Vector3Dd(0.5, 1.5, 0.5), tol);
    const int containment2 = prism.doContainmentTest(Vector3Dd(1.5, 1.5, 0.5), tol);
    const int containment3 = prism.doContainmentTest(Vector3Dd(1.0, 1.5, 0.5), tol);
    const int containment4 = prism.doContainmentTest(Vector3Dd(2.5, 0.5, 1.0), tol);
    const int containment5 = prism.doContainmentTest(Vector3Dd(2.5, 0.5, 1.5), tol);
    const GeometryContainment containment6 = prism.classifyPoint(Vector3Dd(2.5, 0.5, 0.5), tol);

    // Assert
    EXPECT_EQ(containment1, Geometry::INSIDE);
    EXPECT_EQ(containment2, Geometry::OUTSIDE);
    EXPECT_EQ(containment3, Geometry::LIMIT);
    EXPECT_EQ(containment4, Geometry::LIMIT);
    EXPECT_EQ(containment5, Geometry::OUTSIDE);
    EXPECT_EQ(containment6, GeometryContainment::Inside);
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_EQ(bounds.getMinimum().x(), 0.0);
    EXPECT_EQ(bounds.getMaximum().x(), 3.0);
    EXPECT_EQ(bounds.getMaximum().y(), 2.0);
    EXPECT_EQ(bounds.getMaximum().z(), 1.0);
}

TEST(PrismTest, given_prismsAsCsgOperands_when_rothEvaluated_then_differenceHasTheNotch)
{
    // 1. Arrange
    // A square slab minus a smaller square prism through it
    CsgBody body(CsgOperation::DIFFERENCE, CsgBodyEvaluator::ROTH);
    SimpleBody* outer = new SimpleBody();
    outer->setGeometry(new Prism(square(2.0), 1.0));
    SimpleBody* inner = new SimpleBody();
    inner->setGeometry(new Prism(4, 1.0, 3.0));
    inner->setPosition(Vector3Dd(0, 0, -1));
    ASSERT_TRUE(body.addLeaf(0, outer));
    ASSERT_TRUE(body.addLeaf(0, inner));

    RaySolidClassification result;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);

    // Action
    // Along x at z = 0.5, y = 0: the inner prism is a diamond of
    // circumradius 1, so the solid is [-2, -1] U [1, 2]
    const RaySolidQueryStatus status = body.classifyRay(ray(-5, 0, 0.5, 1, 0, 0),
        RayCrossingQuery(0, 20), result);
    // From the hole, the first hit is the diamond wall, facing the hole
    const bool intersects = body.doIntersectionFirstHit(ray(0, 0, 0.5, 1, 0, 0), &hit);

    // Assert
    ASSERT_EQ(status, RaySolidQueryStatus::Supported);
    ASSERT_EQ(result.boundaries.size(), 4);
    EXPECT_NEAR(result.boundaries.get(0).t, 3.0, EPS);
    EXPECT_NEAR(result.boundaries.get(1).t, 4.0, EPS);
    EXPECT_NEAR(result.boundaries.get(2).t, 6.0, EPS);
    EXPECT_NEAR(result.boundaries.get(3).t, 7.0, EPS);
    ASSERT_TRUE(intersects);
    EXPECT_NEAR(hit.getHitDistance(), 1.0, EPS);
    EXPECT_LT(hit.normal.x(), 0.0);
}

TEST(PrismTest, given_starPrism_when_exportedToBrep_then_isValidSolid)
{
    // 1. Arrange
    int points = 5;
    Prism prism(star(points, 2.0, 0.8), 1.5);
    PolyhedralBoundedSolid* solid = prism.exportToPolyhedralBoundedSolid();
    int n = 2 * points;
    java::String msg;

    // Action
    PolyhedralBoundedSolidTopologySummary topology =
        PolyhedralBoundedSolidTopologySummary::from(solid);

    // Assert
    EXPECT_EQ(topology.getVertexCount(), 2 * n);
    EXPECT_EQ(topology.getEdgeCount(), 3 * n);
    EXPECT_EQ(topology.getFaceCount(), n + 2);
    EXPECT_EQ(topology.getShellCount(), 1);

    // Action
    const bool strictlyValid = PolyhedralBoundedSolidValidationEngine::validateStrict(solid,
        &msg);

    // Assert
    EXPECT_TRUE(strictlyValid) << msg.c_str();
    delete solid;
}

TEST(PrismTest, given_concaveBase_when_triangulated_then_trianglesCoverTheBase)
{
    // 1. Arrange
    Prism prism(star(6, 2.0, 0.7), 1.0);
    java::ArrayList<int> triangles;
    double polygonArea = 0;
    const java::ArrayList<Vector2Dd>& base = prism.getBase();
    for ( long i = 0; i < base.size(); i++ ) {
        const Vector2Dd& a = base.get(i);
        const Vector2Dd& b = base.get((i + 1) % base.size());
        polygonArea += 0.5 * (a.x * b.y - b.x * a.y);
    }
    double trianglesArea = 0;

    // Action
    const int baseTriangulation = prism.triangulateBase(triangles);

    // Assert
    ASSERT_EQ(baseTriangulation, 10);
    ASSERT_EQ(triangles.size(), 30);
    for ( long i = 0; i < triangles.size(); i += 3 ) {
        const Vector2Dd& a = base.get(triangles.get(i));
        const Vector2Dd& b = base.get(triangles.get(i + 1));
        const Vector2Dd& c = base.get(triangles.get(i + 2));
        double area = 0.5 * ((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y));
        EXPECT_GT(area, 0.0);
        trianglesArea += area;
    }
    EXPECT_NEAR(trianglesArea, polygonArea, 1e-12);
}

TEST(PrismTest, given_prism_when_editedThroughControlAccessors_then_parametersChange)
{
    // 1. Arrange
    Prism prism(6, 1.0, 2.0);
    const java::ArrayList<java::String>& specifications =
        prism.getControlSpecifications();
    ASSERT_EQ(specifications.size(), 3);

    const EntityControlAccessor* sides = prism.getControlAccessor("numberOfSides");
    const EntityControlAccessor* radius = prism.getControlAccessor("circumradius");
    const EntityControlAccessor* height = prism.getControlAccessor("height");
    ASSERT_NE(sides, nullptr);
    ASSERT_NE(radius, nullptr);
    ASSERT_NE(height, nullptr);
    java::String text;

    // Action
    const bool valueRead = sides->readValue(prism, text);

    // Assert
    EXPECT_STREQ(sides->getType(), "int");
    ASSERT_TRUE(valueRead);
    EXPECT_STREQ(text.c_str(), "6");

    // Action
    const bool valueWritten1 = sides->writeValue(prism, "8");

    // Assert
    ASSERT_TRUE(valueWritten1);
    EXPECT_EQ(prism.getNumberOfSides(), 8);
    EXPECT_NEAR(prism.getCircumradius(), 1.0, EPS);

    // Action
    const bool valueWritten2 = radius->writeValue(prism, "2.5");

    // Assert
    ASSERT_TRUE(valueWritten2);
    EXPECT_NEAR(prism.getCircumradius(), 2.5, EPS);
    EXPECT_EQ(prism.getNumberOfSides(), 8);

    // Action
    const bool valueWritten3 = height->writeValue(prism, "4");

    // Assert
    ASSERT_TRUE(valueWritten3);
    EXPECT_EQ(prism.getHeight(), 4.0);

    // Action
    Geometry* copy = prism.copyGeometry();

    // Assert
    ASSERT_NE(copy, nullptr);
    EXPECT_EQ(dynamic_cast<Prism*>(copy)->getNumberOfSides(), 8);
    delete copy;
}
