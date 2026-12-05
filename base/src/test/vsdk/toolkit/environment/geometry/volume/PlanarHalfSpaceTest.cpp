#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(PlanarHalfSpaceTest, ReflectedInstanceKeepsBoundaryAndInterior) {
    // 1. Arrange
    PlanarHalfSpace half(1,0,0,-1);
    SimpleBody body;
    body.setGeometryReference(&half);
    body.setScale(Vector3Dd(-2,3,1));
    const Ray ray = Ray::fromAffine(Vector3Dd(-4,0,0), Vector3Dd(1,0,0));
    GeometryQueryWorkspace workspace;
    RayInstanceStep step;

    // Action
    const RaySolidQueryStatus status =
        body.classifyRay(ray, RayCrossingQuery(0,5), workspace.solidResult());

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(1, workspace.solidResult().boundaries.size());
    EXPECT_DOUBLE_EQ(2, workspace.solidResult().boundaries.get(0).t);
    EXPECT_EQ(&half, workspace.solidResult().boundaries.get(0).geometry);
    ASSERT_EQ(2, workspace.solidResult().insideSegments.size());
    EXPECT_FALSE(workspace.solidResult().insideSegments.get(0));
    EXPECT_TRUE(workspace.solidResult().insideSegments.get(1));
    ASSERT_TRUE(workspace.solidResult().boundaries.get(0).getInstance(0, step));
    EXPECT_EQ(&body, step.instance);
}

TEST(PlanarHalfSpaceTest, DeferredDetailPreservesLeafAndOrientation) {
    // 1. Arrange
    PlanarHalfSpace solid(2,0,0,-4);
    const Ray ray=Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    RayBoundary boundary;
    RayHit detail(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL,false);

    // Action
    const RayFirstHitStatus status1 =
        solid.queryFirstHit(ray,RayCrossingQuery(0,10),nullptr,&boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,status1);
    EXPECT_EQ(&solid,boundary.geometry); EXPECT_DOUBLE_EQ(5,boundary.t);

    // Action
    boundary.normalReversed=true;
    const RayFirstHitStatus status2 = solid.querySurfaceDetail(ray,boundary,&detail);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit,status2);
    EXPECT_DOUBLE_EQ(2,detail.point.x()); EXPECT_DOUBLE_EQ(-1,detail.normal.x());
}

TEST(PlanarHalfSpaceTest, ContainmentBoundsAndIndependentCopy) {
    // 1. Arrange
    PlanarHalfSpace half(2,0,0,-2);
    PlanarHalfSpace invalid(0,0,0,1);
    PlanarHalfSpace tiny(1e-200,0,0,0);
    PlanarHalfSpace shallow(1e-100,0,0,0);
    GeometryBounds bounds;
    half.getBounds(bounds);

    // Action
    const GeometryContainment containment1 = half.classifyPoint(Vector3Dd(0,0,0), 0);
    const GeometryContainment containment2 = half.classifyPoint(Vector3Dd(1,0,0), 0);
    const GeometryContainment containment3 = half.classifyPoint(Vector3Dd(1.05,0,0), 0.1);
    const GeometryContainment containment4 = half.classifyPoint(Vector3Dd(1.2,0,0), 0.1);
    const GeometryContainment containment5 = half.classifyPoint(Vector3Dd(), -1);
    const GeometryContainment containment6 = invalid.classifyPoint(Vector3Dd(), 0);
    const GeometryContainment containment7 = tiny.classifyPoint(Vector3Dd(), 0);
    const GeometryContainment containment8 = shallow.classifyPoint(Vector3Dd(1e-250,0,0), 0);
    Geometry* copy = half.copyGeometry();

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment1);
    EXPECT_EQ(GeometryContainment::Boundary, containment2);
    EXPECT_EQ(GeometryContainment::Boundary, containment3);
    EXPECT_EQ(GeometryContainment::Outside, containment4);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment5);
    EXPECT_EQ(GeometryContainment::InvalidInput, containment6);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment7);
    EXPECT_EQ(GeometryContainment::Indeterminate, containment8);
    EXPECT_EQ(GeometryBounds::Kind::Unbounded, bounds.getKind());
    ASSERT_NE(nullptr, copy);

    // Action
    const GeometryContainment containment9 = copy->classifyPoint(Vector3Dd(), 0);

    // Assert
    EXPECT_EQ(GeometryContainment::Inside, containment9);
    delete copy;
}

TEST(PlanarHalfSpaceTest, OrderedCrossingAndEndpointStates) {
    // 1. Arrange
    PlanarHalfSpace half(2,0,0,-2);
    const Ray leaving = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayCrossingTestCollector crossings;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;
    RaySolidClassification solid;
    const Ray entering = Ray::fromAffine(Vector3Dd(3,0,0), Vector3Dd(-2,0,0));
    RayCrossingTestCollector opposite;

    // Action
    const RayCrossingSupport support1 =
        half.emitRayCrossings(leaving, RayCrossingQuery(0,4), crossings);
    const RayFirstHitStatus status1 =
        half.queryFirstHit(leaving, RayCrossingQuery(2,2), &hit, &boundary);
    const RaySolidQueryStatus status2 = half.classifyRay(leaving, RayCrossingQuery(2,4), solid);
    const RayCrossingSupport support2 =
        half.emitRayCrossings(entering, RayCrossingQuery(0,4), opposite);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support1);
    ASSERT_EQ(1, crossings.roots.size());
    EXPECT_DOUBLE_EQ(2, crossings.roots.get(0));
    EXPECT_EQ(RayCrossing::Kind::Leaving, crossings.kinds.get(0));
    EXPECT_EQ(&half, crossings.geometries.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_EQ(&half, boundary.geometry);
    EXPECT_DOUBLE_EQ(1, hit.point.x());
    EXPECT_DOUBLE_EQ(1, hit.normal.x());
    ASSERT_EQ(RaySolidQueryStatus::Supported, status2);
    ASSERT_EQ(1, solid.boundaries.size());
    ASSERT_EQ(2, solid.insideSegments.size());
    EXPECT_TRUE(solid.insideSegments.get(0));
    EXPECT_FALSE(solid.insideSegments.get(1));
    ASSERT_EQ(RayCrossingSupport::Supported, support2);
    ASSERT_EQ(1, opposite.roots.size());
    EXPECT_DOUBLE_EQ(1, opposite.roots.get(0));
    EXPECT_EQ(RayCrossing::Kind::Entering, opposite.kinds.get(0));

    // Action
    const RaySolidQueryStatus status3 = half.classifyRay(entering, RayCrossingQuery(1,4), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status3);
    ASSERT_EQ(2, solid.insideSegments.size());
    EXPECT_FALSE(solid.insideSegments.get(0));
    EXPECT_TRUE(solid.insideSegments.get(1));
}

TEST(PlanarHalfSpaceTest, ParallelAndClippedIntervalsRemainDistinct) {
    // 1. Arrange
    PlanarHalfSpace half(1,0,0,0);
    RaySolidClassification solid;

    // Action
    const RaySolidQueryStatus status1 = half.classifyRay(
        Ray::fromAffine(Vector3Dd(-1,0,0), Vector3Dd(0,1,0)), RayCrossingQuery(0,4), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status1);
    ASSERT_EQ(1, solid.insideSegments.size());
    EXPECT_TRUE(solid.insideSegments.get(0));

    // Action
    const RaySolidQueryStatus status2 = half.classifyRay(
        Ray::fromAffine(Vector3Dd(1,0,0), Vector3Dd(0,1,0)), RayCrossingQuery(0,4), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status2);
    ASSERT_EQ(1, solid.insideSegments.size());
    EXPECT_FALSE(solid.insideSegments.get(0));

    // Action
    const RaySolidQueryStatus status3 = half.classifyRay(
        Ray::fromAffine(Vector3Dd(), Vector3Dd(0,1,0)), RayCrossingQuery(0,4), solid);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status3);
    EXPECT_TRUE(solid.insideSegments.isEmpty());

    // Action
    const RaySolidQueryStatus status4 = half.classifyRay(
        Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(1,0,0)), RayCrossingQuery(0,2), solid);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status4);
    ASSERT_EQ(1, solid.insideSegments.size());
    EXPECT_TRUE(solid.insideSegments.get(0));
    EXPECT_TRUE(solid.boundaries.isEmpty());
}
