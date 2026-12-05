#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

TEST(InfinitePlaneTest, SurfaceQueryPreservesAffineParameterAndDetail) {
    // 1. Arrange
    InfinitePlane plane(2,0,0,-2);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector crossings;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;
    RaySolidClassification solid;

    // Action
    const RayCrossingSupport support =
        plane.emitRayCrossings(ray, RayCrossingQuery(0,4), crossings);
    const RayFirstHitStatus status1 =
        plane.queryFirstHit(ray, RayCrossingQuery(2,2), &hit, &boundary);
    const RaySolidQueryStatus status2 = plane.classifyRay(ray, RayCrossingQuery(0,4), solid);
    const GeometryContainment containment = plane.classifyPoint(Vector3Dd(), 0);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_DOUBLE_EQ(2, crossings.roots.get(0));
    EXPECT_EQ(RayCrossing::Kind::Unclassified, crossings.kinds.get(0));
    EXPECT_EQ(&plane, crossings.geometries.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.point.x());
    EXPECT_DOUBLE_EQ(1, hit.normal.x());
    EXPECT_EQ(&plane, boundary.geometry);
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, hit.getAvailableDetailMask());

    // Action
    const RayFirstHitStatus status3 = plane.queryFirstHit(ray, RayCrossingQuery(0,1), &hit);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, status3);
    EXPECT_FALSE(hit.hasHitDistance());
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, status2);
    EXPECT_EQ(GeometryContainment::Unsupported, containment);
}

TEST(InfinitePlaneTest, ParallelCoincidentDegenerateAndBoundsAreExplicit) {
    // 1. Arrange
    InfinitePlane plane(1,0,0,0);
    RayCrossingTestCollector events;
    const Ray parallel = Ray::fromAffine(Vector3Dd(1,0,0), Vector3Dd(0,1,0));
    const Ray coincident = Ray::fromAffine(Vector3Dd(), Vector3Dd(0,1,0));
    InfinitePlane invalid(0,0,0,1);
    InfinitePlane tiny(1e-200,0,0,0);
    InfinitePlane shallow(1e-100,0,0,1);
    GeometryBounds bounds;
    plane.getBounds(bounds);
    Geometry* copy = plane.copyGeometry();
    double depth = 0;

    // Action
    const RayCrossingSupport support1 =
        plane.emitRayCrossings(parallel, RayCrossingQuery(0,4), events);
    const RayFirstHitStatus status1 =
        invalid.queryFirstHit(parallel, RayCrossingQuery(0,4), nullptr);
    const RayFirstHitStatus status2 = tiny.queryFirstHit(parallel, RayCrossingQuery(0,4), nullptr);
    const RayFirstHitStatus status3 = shallow.queryFirstHit(
        Ray::fromAffine(Vector3Dd(), Vector3Dd(1e-250,1,0)), RayCrossingQuery(0,4), nullptr);
    const RayFirstHitStatus status4 =
        InfinitePlane::intersectionDepth(0.001, 0.0005, 0.001, 0, 10, false, depth);
    const RayFirstHitStatus status5 =
        InfinitePlane::intersectionDepth(0.001, 0.001, 0.001, 0, 10, false, depth);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Supported, support1);
    EXPECT_TRUE(events.roots.isEmpty());

    // Action
    const RayCrossingSupport support2 =
        plane.emitRayCrossings(coincident, RayCrossingQuery(0,4), events);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, support2);
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status1);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, status2);
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, status3);
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, bounds.getKind());

    // Action
    invalid.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
    ASSERT_NE(nullptr, copy);

    // Action
    plane.setD(-5);
    const RayFirstHitStatus status6 = copy->queryFirstHit(
        Ray::fromAffine(Vector3Dd(-2,0,0), Vector3Dd(1,0,0)), RayCrossingQuery(2,2), nullptr);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, status6);
    delete copy;
    EXPECT_EQ(RayFirstHitStatus::Miss, status4);
    ASSERT_EQ(RayFirstHitStatus::Hit, status5);
    EXPECT_DOUBLE_EQ(1, depth);
}
