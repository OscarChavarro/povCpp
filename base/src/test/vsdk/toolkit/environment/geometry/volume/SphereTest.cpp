#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

TEST(SphereTest, FirstHitCrossingsAndDetailUseSameParameter) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);
    RayCrossingTestCollector crossings;

    // Action
    const bool intersects = sphere.doIntersectionFirstHit(ray, &hit);
    sphere.emitRayCrossings(ray, RayCrossingQuery(0,10), crossings);
    Ray* pointerHit = sphere.doIntersectionFirstHit(ray);

    // Assert
    ASSERT_TRUE(intersects);
    EXPECT_DOUBLE_EQ(1, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(-1, hit.point.x());
    EXPECT_DOUBLE_EQ(-1, hit.normal.x());
    ASSERT_NE(nullptr, hit.getRay());
    EXPECT_DOUBLE_EQ(2, hit.getRay()->getDirection().x());
    ASSERT_EQ(2L, crossings.roots.size());
    EXPECT_DOUBLE_EQ(crossings.roots.get(0), hit.getHitDistance());
    ASSERT_NE(nullptr, pointerHit);
    EXPECT_DOUBLE_EQ(hit.getHitDistance(), pointerHit->getT());
    EXPECT_DOUBLE_EQ(2, pointerHit->getDirection().x());
    delete pointerHit;
}

TEST(SphereTest, InteriorExitAndClippedFarRoot) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);

    // Action
    const bool intersects1 = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_DOUBLE_EQ(0.5, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.point.x());
    EXPECT_DOUBLE_EQ(1, hit.normal.x());

    // Action
    ray = ray.withOrigin(Vector3Dd(-3,0,0));
    const bool intersects2 = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(2,2), nullptr);
    const bool intersects3 = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(1.25,2), &hit);

    // Assert
    EXPECT_TRUE(intersects2);
    ASSERT_TRUE(intersects3);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(1, hit.point.x());

    // Action
    const bool intersects4 = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(1.25,1.75), &hit);
    const bool intersects5 = sphere.doIntersectionFirstHit(ray, RayCrossingQuery(3,2), &hit);

    // Assert
    EXPECT_FALSE(intersects4);
    EXPECT_FALSE(intersects5);
}

TEST(SphereTest, TangencyAndDistanceOnly) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray = Ray::fromAffine(Vector3Dd(-2,1,0), Vector3Dd(1,0,0));
    RayHit hit(RayHit::DETAIL_NONE, false);
    Sphere oblique(java::Math::sqrt(5.0));

    // Action
    const bool intersects1 = sphere.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_EQ(nullptr, hit.getRay());

    // Action
    ray.setDirection(Vector3Dd());
    const bool intersects2 = sphere.doIntersectionFirstHit(ray, &hit);
    ray = Ray::fromAffine(Vector3Dd(-6,-3,0), Vector3Dd(2,1,0));
    const bool intersects3 = oblique.doIntersectionFirstHit(ray, &hit);

    // Assert
    EXPECT_FALSE(intersects2);
    ASSERT_TRUE(intersects3);
    EXPECT_NEAR(2, hit.getHitDistance(), 1e-12);
}

TEST(SphereTest, SceneFastPathAndDetailAgreeForAffineRay) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    Ray ray = Ray::fromAffine(Vector3Dd(7,0,0), Vector3Dd(2,0,0));
    RayHit distance(RayHit::DETAIL_NONE, false);
    RayHit detail(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);

    // Action
    const bool intersects1 = body.doIntersectionFirstHit(ray, &distance);
    const bool intersects2 = body.doIntersectionFirstHit(ray, &detail);

    // Assert
    ASSERT_TRUE(intersects1);
    ASSERT_TRUE(intersects2);
    EXPECT_DOUBLE_EQ(1, distance.getHitDistance());
    EXPECT_DOUBLE_EQ(distance.getHitDistance(), detail.getHitDistance());
    EXPECT_DOUBLE_EQ(9, detail.point.x());
    EXPECT_DOUBLE_EQ(-1, detail.normal.x());
    ASSERT_NE(nullptr, detail.getRay());
    EXPECT_DOUBLE_EQ(2, detail.getRay()->getDirection().x());

    // Action
    ray = ray.withOrigin(Vector3Dd(10,0,0));
    const bool intersects3 = body.doIntersectionFirstHit(ray, &distance);
    const bool intersects4 = body.doIntersectionFirstHit(ray, &detail);

    // Assert
    ASSERT_TRUE(intersects3);
    ASSERT_TRUE(intersects4);
    EXPECT_DOUBLE_EQ(0.5, distance.getHitDistance());
    EXPECT_DOUBLE_EQ(distance.getHitDistance(), detail.getHitDistance());
    EXPECT_DOUBLE_EQ(11, detail.point.x());
}

TEST(SphereTest, NegativeNonuniformScalePreservesWorldParameter) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    body.setPosition(Vector3Dd(10,0,0));
    body.setScale(Vector3Dd(-2,3,1));
    Ray ray = Ray::fromAffine(Vector3Dd(4,0,0), Vector3Dd(2,0,0));
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL);

    // Action
    const bool intersects1 = body.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(8, hit.point.x());
    EXPECT_DOUBLE_EQ(-1, hit.normal.x());
    ASSERT_NE(nullptr, hit.getRay());
    EXPECT_DOUBLE_EQ(2, hit.getRay()->getDirection().x());

    // Action
    ray = ray.withOrigin(Vector3Dd(10,0,0));
    const bool intersects2 = body.doIntersectionFirstHit(ray, &hit);

    // Assert
    ASSERT_TRUE(intersects2);
    EXPECT_DOUBLE_EQ(1, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(12, hit.point.x());
    EXPECT_DOUBLE_EQ(1, hit.normal.x());
}

TEST(SphereTest, InwardShadowBiasFindsTheAnalyticExit) {
    // 1. Arrange
    Sphere sphere(1);
    SimpleBody body;
    body.setGeometryReference(&sphere);
    const Vector3Dd surfacePoint(1,0,0);
    const Vector3Dd lightDirection = Vector3Dd(-0.1,1,0).normalized();
    const double bias = 1e-6;
    Ray shadowRay = Ray::fromAffine(surfacePoint.add(lightDirection.multiply(bias)),
        lightDirection);
    RayHit hit(RayHit::DETAIL_NONE, false);
    // On the unit sphere, the other chord endpoint lies at -2*(p dot d).
    const double expectedExit = -2 * surfacePoint.dotProduct(lightDirection) - bias;

    // Action
    const int containment = sphere.doContainmentTest(shadowRay.getOrigin(), 0);
    const bool intersects = body.doIntersectionFirstHit(shadowRay, &hit);

    // Assert
    EXPECT_EQ(Geometry::INSIDE, containment);
    ASSERT_TRUE(intersects);
    EXPECT_NEAR(expectedExit, hit.getHitDistance(), 1e-12);
    EXPECT_GT(hit.getHitDistance(), bias);
}

TEST(SphereTest, RequestedAndAvailableAreDistinctAndResettable) {
    // 1. Arrange
    Sphere sphere(1);
    RayHit hit(RayHit::DETAIL_ALL);
    Ray ray = Ray::fromAffine(Vector3Dd(0,0,2), Vector3Dd(0,0,-1));

    // Action
    const bool knownBefore = hit.isDetailAvailabilityKnown();
    const bool intersects = sphere.doIntersectionFirstHit(ray, &hit);
    RayHit copied(hit);

    // Assert
    EXPECT_FALSE(knownBefore);
    ASSERT_TRUE(intersects);
    EXPECT_TRUE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, hit.getAvailableDetailMask());
    EXPECT_EQ(static_cast<int>(RayHit::DETAIL_ALL), hit.getRequiredDetailMask());
    EXPECT_TRUE(copied.isDetailAvailabilityKnown());
    EXPECT_EQ(hit.getAvailableDetailMask(), copied.getAvailableDetailMask());

    // Action
    hit.resetForDistanceOnly();

    // Assert
    EXPECT_FALSE(hit.isDetailAvailabilityKnown());
    EXPECT_EQ(static_cast<int>(RayHit::DETAIL_NONE), hit.getAvailableDetailMask());
    EXPECT_TRUE(copied.isDetailAvailabilityKnown());
}

namespace {

/// The hit of a ray from outside along -direction with the unit sphere, asking for its UV
RayHit sphereHitToward(const Vector3Dd& direction) {
    Sphere sphere(1.0);
    RayHit hit(RayHit::DETAIL_UV, false);
    EXPECT_TRUE(sphere.doIntersectionFirstHit(Ray::fromAffine(direction.multiply(5.0), direction.multiply(-1.0)), &hit));
    return hit;
}

/// u (taken modulo 1) and v of that hit
void sphereUvToward(const Vector3Dd& direction, double* u, double* v) {
    RayHit hit = sphereHitToward(direction);
    ASSERT_NE(hit.getAvailableDetailMask() & RayHit::DETAIL_UV, 0);
    *u = hit.u - java::Math::floor(hit.u);
    *v = hit.v;
}

}

/// u grows counterclockwise about +Z from the +X meridian, also on the meridian x = 0 and near it
TEST(SphereTest, TextureLongitudeIsContinuousAcrossTheYMeridian) {
    const double expected[4][4] = {
        { 1, 0, 0, 0.0 }, { 0, 1, 0, 0.25 }, { -1, 0, 0, 0.5 }, { 0, -1, 0, 0.75 }
    };
    for (int i = 0; i < 4; ++i) {
        double u = 0.0;
        double v = 0.0;
        sphereUvToward(Vector3Dd(expected[i][0], expected[i][1], expected[i][2]), &u, &v);
        EXPECT_NEAR(u, expected[i][3], 1e-12) << "axis " << i;
        EXPECT_NEAR(v, 0.5, 1e-12) << "axis " << i;
    }
    // Inside the old [0, EPSILON] strip of x, on both sides of +Y and -Y
    const double xs[3] = { 1e-14, 0.0, -1e-14 };
    for (int i = 0; i < 3; ++i) {
        double u = 0.0;
        double v = 0.0;
        sphereUvToward(Vector3Dd(xs[i], 1, 0).normalized(), &u, &v);
        EXPECT_NEAR(u, 0.25, 1e-9) << "x " << xs[i];
        sphereUvToward(Vector3Dd(xs[i], -1, 0).normalized(), &u, &v);
        EXPECT_NEAR(u, 0.75, 1e-9) << "x " << xs[i];
    }
}

/// The poles have no longitude: their UV is not available
TEST(SphereTest, PolesHaveNoTextureCoordinates) {
    EXPECT_EQ(sphereHitToward(Vector3Dd(0, 0, 1)).getAvailableDetailMask() & RayHit::DETAIL_UV, 0);
    EXPECT_EQ(sphereHitToward(Vector3Dd(0, 0, -1)).getAvailableDetailMask() & RayHit::DETAIL_UV, 0);
}
