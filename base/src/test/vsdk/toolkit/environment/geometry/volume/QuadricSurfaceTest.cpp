#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"

TEST(QuadricSurfaceTest, EllipsoidAndParaboloidUseAffineRoots) {
    // 1. Arrange
    QuadricSurface ellipsoid(Vector3Dd(1,4,9), Vector3Dd(), Vector3Dd(), -1);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
    RayBoundary boundary;
    RayHit deferred(RayHit::DETAIL_NORMAL, false);
    RayCrossingTestCollector events;
    QuadricSurface paraboloid(Vector3Dd(1,1,0), Vector3Dd(), Vector3Dd(0,0,-1), 0);
    const Ray vertical=Ray::fromAffine(Vector3Dd(1,0,3), Vector3Dd(0,0,-2));
    RayCrossingTestCollector verticalEvents;
    QuadricSurface plane(Vector3Dd(), Vector3Dd(), Vector3Dd(0,0,1), 0);

    // Action
    const RayFirstHitStatus status1 =
        ellipsoid.queryFirstHit(ray, RayCrossingQuery(0,10), &hit, &boundary);
    const RayCrossingSupport support1 =
        ellipsoid.emitRayCrossings(ray, RayCrossingQuery(0,10), events);
    const GeometryContainment containment = ellipsoid.classifyPoint(Vector3Dd(),0);
    const RayCrossingSupport support2 =
        paraboloid.emitRayCrossings(vertical, RayCrossingQuery(0,10), verticalEvents);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_DOUBLE_EQ(1, boundary.t);
    EXPECT_EQ(&ellipsoid, boundary.geometry);
    EXPECT_DOUBLE_EQ(-1, hit.point.x());
    EXPECT_DOUBLE_EQ(-1, hit.normal.x());

    // Action
    boundary.normalReversed = true;
    const RayFirstHitStatus status2 = ellipsoid.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status2);
    EXPECT_DOUBLE_EQ(1, deferred.normal.x());
    ASSERT_EQ(RayCrossingSupport::Supported, support1);
    ASSERT_EQ(2, events.roots.size());
    EXPECT_DOUBLE_EQ(1, events.roots.get(0));
    EXPECT_DOUBLE_EQ(2, events.roots.get(1));
    EXPECT_EQ(GeometryContainment::Inside, containment);

    // Action
    const RayFirstHitStatus status3 =
        paraboloid.queryFirstHit(vertical,RayCrossingQuery(0,10),&hit,&boundary);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status3);
    EXPECT_DOUBLE_EQ(1, boundary.t);
    ASSERT_EQ(RayCrossingSupport::Supported, support2);
    ASSERT_EQ(1, verticalEvents.roots.size());
    EXPECT_EQ(RayCrossingKind::Leaving, verticalEvents.kinds.get(0));

    // Action
    const RayFirstHitStatus status4 = plane.queryFirstHit(
        Ray::fromAffine(Vector3Dd(),Vector3Dd(1,0,0)), RayCrossingQuery(0,10), &hit, &boundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, status4);
}

TEST(QuadricSurfaceTest, SolidIntervalsHandleEllipsoidsComplementsAndClipping) {
    // 1. Arrange
    QuadricSurface solid(Vector3Dd(1,1,1), Vector3Dd(), Vector3Dd(), -1);
    QuadricSurface complement(Vector3Dd(-1,-1,-1), Vector3Dd(), Vector3Dd(), 1);
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus status1 = solid.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status1);
    ASSERT_EQ(2, result.boundaries.size());
    ASSERT_EQ(3, result.insideSegments.size());
    EXPECT_DOUBLE_EQ(2, result.boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(4, result.boundaries.get(1).t);
    EXPECT_EQ(&solid, result.boundaries.get(0).geometry);
    EXPECT_FALSE(result.insideSegments.get(0)); EXPECT_TRUE(result.insideSegments.get(1));
    EXPECT_FALSE(result.insideSegments.get(2));

    // Action
    const RaySolidQueryStatus status2 = complement.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status2);
    ASSERT_EQ(3, result.insideSegments.size());
    EXPECT_TRUE(result.insideSegments.get(0)); EXPECT_FALSE(result.insideSegments.get(1));
    EXPECT_TRUE(result.insideSegments.get(2));

    // Action
    const RaySolidQueryStatus status3 = solid.classifyRay(ray,RayCrossingQuery(2.5,3.5),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status3);
    EXPECT_EQ(0, result.boundaries.size()); ASSERT_EQ(1, result.insideSegments.size());
    EXPECT_TRUE(result.insideSegments.get(0));

    // Action
    const RaySolidQueryStatus status4 = solid.classifyRay(ray,RayCrossingQuery(2,4),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status4);
    ASSERT_EQ(3, result.insideSegments.size());
    EXPECT_FALSE(result.insideSegments.get(0)); EXPECT_TRUE(result.insideSegments.get(1));
    EXPECT_FALSE(result.insideSegments.get(2));
}

TEST(QuadricSurfaceTest, SolidIntervalsHandleLinearTangencyAndCoincidence) {
    // 1. Arrange
    QuadricSurface paraboloid(Vector3Dd(1,1,0), Vector3Dd(), Vector3Dd(0,0,-1), 0);
    RaySolidClassification result;
    const Ray vertical=Ray::fromAffine(Vector3Dd(1,0,3),Vector3Dd(0,0,-2));
    QuadricSurface sphere(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface inverse(Vector3Dd(-1,-1,-1),Vector3Dd(),Vector3Dd(),1);
    const Ray tangent=Ray::fromAffine(Vector3Dd(-3,1,0),Vector3Dd(1,0,0));
    QuadricSurface plane(Vector3Dd(),Vector3Dd(),Vector3Dd(0,0,1),0);

    // Action
    const RaySolidQueryStatus status1 =
        paraboloid.classifyRay(vertical,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status1);
    ASSERT_EQ(1, result.boundaries.size()); ASSERT_EQ(2, result.insideSegments.size());
    EXPECT_DOUBLE_EQ(1, result.boundaries.get(0).t);
    EXPECT_TRUE(result.insideSegments.get(0)); EXPECT_FALSE(result.insideSegments.get(1));

    // Action
    const RaySolidQueryStatus status2 = sphere.classifyRay(tangent,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status2);
    EXPECT_EQ(0, result.boundaries.size()); ASSERT_EQ(1, result.insideSegments.size());
    EXPECT_FALSE(result.insideSegments.get(0));

    // Action
    const RaySolidQueryStatus status3 = inverse.classifyRay(tangent,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status3);
    ASSERT_EQ(1, result.insideSegments.size()); EXPECT_TRUE(result.insideSegments.get(0));

    // Action
    const RaySolidQueryStatus status4 = plane.classifyRay(
        Ray::fromAffine(Vector3Dd(),Vector3Dd(1,0,0)),RayCrossingQuery(0,10),result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status4);
    EXPECT_EQ(0, result.insideSegments.size()); EXPECT_EQ(0, result.boundaries.size());
}

TEST(QuadricSurfaceTest, SolidIntervalsPreserveAffineInstanceProvenance) {
    // 1. Arrange
    SimpleBody body;
    QuadricSurface* quadric = new QuadricSurface(Vector3Dd(1,1,1),Vector3Dd(),Vector3Dd(),-1);
    body.setGeometry(quadric);
    body.setPosition(Vector3Dd(3,0,0));
    body.setScale(Vector3Dd(2,1,1));
    const Ray ray = Ray::fromAffine(Vector3Dd(-1,0,0),Vector3Dd(2,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus status = body.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported, status);
    ASSERT_EQ(2, result.boundaries.size());
    EXPECT_DOUBLE_EQ(1, result.boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(3, result.boundaries.get(1).t);
    EXPECT_EQ(quadric, result.boundaries.get(0).geometry);
    EXPECT_EQ(1, result.boundaries.get(0).getInstanceCount());
}

TEST(QuadricSurfaceTest, FiniteBoundsEncloseShiftedMixedEllipsoid) {
    // 1. Arrange
    QuadricSurface quadric(Vector3Dd(2,2,4),Vector3Dd(2,0,0),Vector3Dd(0,6,-4),-2);
    GeometryBounds bounds;
    quadric.getBounds(bounds);
    const double extent=java::Math::sqrt(6.0);
    SimpleBody body;
    body.setGeometryReference(&quadric);
    body.setPosition(Vector3Dd(4,0,0));
    body.setScale(Vector3Dd(-2,1,1));

    // Action
    double* legacy=quadric.getMinMax();

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite, bounds.getKind());
    EXPECT_NEAR(1-extent,bounds.getMinimum().x(),1e-12);
    EXPECT_NEAR(1+extent,bounds.getMaximum().x(),1e-12);
    EXPECT_NEAR(-2-extent,bounds.getMinimum().y(),1e-12);
    EXPECT_NEAR(-2+extent,bounds.getMaximum().y(),1e-12);
    EXPECT_NEAR(-1,bounds.getMinimum().z(),1e-12);
    EXPECT_NEAR(2,bounds.getMaximum().z(),1e-12);
    EXPECT_DOUBLE_EQ(bounds.getMinimum().x(),legacy[0]);
    EXPECT_DOUBLE_EQ(bounds.getMaximum().z(),legacy[5]);
    delete[] legacy;

    // Action
    body.getWorldBounds(bounds);

    // Assert
    ASSERT_EQ(GeometryBounds::Kind::Finite,bounds.getKind());
    EXPECT_NEAR(2-2*extent,bounds.getMinimum().x(),1e-11);
    EXPECT_NEAR(2+2*extent,bounds.getMaximum().x(),1e-11);
}

TEST(QuadricSurfaceTest, BoundsAreConservativeForUnboundedAndInvalidInputs) {
    // 1. Arrange
    GeometryBounds bounds;
    QuadricSurface inverse(Vector3Dd(-1,-1,-1),Vector3Dd(),Vector3Dd(),1);
    QuadricSurface cylinder(Vector3Dd(1,1,0),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface tiny(Vector3Dd(1e-15,1,1),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface invalid(Vector3Dd(java::Double::POSITIVE_INFINITY,1,1),Vector3Dd(),Vector3Dd(),-1);
    QuadricSurface overflow(Vector3Dd(1e200,1e200,1e200),Vector3Dd(),Vector3Dd(),-1);

    // Action
    inverse.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded,bounds.getKind());

    // Action
    cylinder.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded,bounds.getKind());

    // Action
    tiny.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Unbounded,bounds.getKind());

    // Action
    invalid.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate,bounds.getKind());

    // Action
    overflow.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate,bounds.getKind());
}

TEST(QuadricSurfaceTest, MixedTermSolidIntervalsAgreeWithAnalyticRoots) {
    // 1. Arrange
    QuadricSurface quadric(Vector3Dd(2,2,4),Vector3Dd(2,0,0),Vector3Dd(0,6,-4),-2);
    const Ray ray=Ray::fromAffine(Vector3Dd(-3,0,0),Vector3Dd(1,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus status = quadric.classifyRay(ray,RayCrossingQuery(0,10),result);

    // Assert
    ASSERT_EQ(RaySolidQueryStatus::Supported,status);
    ASSERT_EQ(2,result.boundaries.size()); ASSERT_EQ(3,result.insideSegments.size());
    EXPECT_DOUBLE_EQ(2,result.boundaries.get(0).t); EXPECT_DOUBLE_EQ(4,result.boundaries.get(1).t);
    EXPECT_FALSE(result.insideSegments.get(0)); EXPECT_TRUE(result.insideSegments.get(1));
    EXPECT_FALSE(result.insideSegments.get(2));
}
