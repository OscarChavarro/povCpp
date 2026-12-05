#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"

TEST(TriangleTest, SharedKernelPreservesAffineRayAndBarycentrics) {
    // 1. Arrange
    const Vector3Dd a(0,0,0), b(2,0,0), c(0,2,0);
    const Ray ray = Ray::fromAffine(Vector3Dd(0.5,0.5,4), Vector3Dd(0,0,-2));
    double t = 0, u = 0, v = 0;

    // Action
    const bool intersects1 = Triangle::intersectRay(ray, a, b, c, t, u, v);
    Intersection* hit = Triangle::doIntersectionWithTriangle(ray, a, b, c);

    // Assert
    ASSERT_TRUE(intersects1);
    EXPECT_DOUBLE_EQ(2, t);
    EXPECT_DOUBLE_EQ(0.25, u);
    EXPECT_DOUBLE_EQ(0.25, v);
    ASSERT_NE(nullptr, hit);
    EXPECT_DOUBLE_EQ(t, hit->t);
    delete hit;

    // Action
    const bool intersects2 = Triangle::intersectRay(ray, a, c, b, t, u, v);
    const bool intersects3 = Triangle::intersectRay(Ray::fromAffine(Vector3Dd(3,3,1), Vector3Dd(0,0,-1)),
        a, b, c, t, u, v);
    const bool intersects4 = Triangle::intersectRay(Ray::fromAffine(Vector3Dd(0.5,0.5,1), Vector3Dd(1,0,0)),
        a, b, c, t, u, v);
    const bool intersects5 = Triangle::intersectRay(ray, a, a, c, t, u, v);

    // Assert
    EXPECT_TRUE(intersects2);
    EXPECT_FALSE(intersects3);
    EXPECT_FALSE(intersects4);
    EXPECT_FALSE(intersects5);
}

TEST(TriangleTest, ProjectedContainmentAndWindingWorkOnEveryAxis) {
    // 1. Arrange
    const Vector3Dd first(0,0,0);
    const Vector3Dd second[] = {Vector3Dd(0,2,0), Vector3Dd(2,0,0), Vector3Dd(2,0,0)};
    const Vector3Dd third[] = {Vector3Dd(0,0,2), Vector3Dd(0,0,2), Vector3Dd(0,2,0)};
    const Vector3Dd inside[] = {Vector3Dd(0,0.5,0.5), Vector3Dd(0.5,0,0.5), Vector3Dd(0.5,0.5,0)};
    const Vector3Dd outside[] = {Vector3Dd(0,2,2), Vector3Dd(2,0,2), Vector3Dd(2,2,0)};
    Vector3Dd normal;
    double distance = 0;

    // Action / Assert
    for (int i = 0; i < 3; ++i) {
        for (int reversed = 0; reversed < 2; ++reversed) {
            Vector3Dd a = first, b = reversed ? third[i] : second[i];
            const Vector3Dd c = reversed ? second[i] : third[i];
            Vector3Dd normal;
            double distance = 0;
            ASSERT_TRUE(Triangle::supportingPlane(a, b, c, 1e-9, normal, distance));
            const Triangle::ProjectionAxis axis = Triangle::dominantProjection(normal);
            EXPECT_EQ(i, static_cast<int>(axis));
            if (Triangle::requiresProjectionSwap(a, b, c, axis)) {
                const Vector3Dd temporary = a; a = b; b = temporary;
            }
            EXPECT_TRUE(Triangle::containsProjected(a, b, c, inside[i], axis));
            EXPECT_FALSE(Triangle::containsProjected(a, b, c, outside[i], axis));
            EXPECT_TRUE(Triangle::containsProjected(a, b, c, a, axis));
        }
    }

    // Action
    const bool planeFound1 = Triangle::supportingPlane(first, first, first, 1e-9, normal, distance);
    const bool planeFound2 = Triangle::supportingPlane(first, first, first, 0, normal, distance);

    // Assert
    EXPECT_FALSE(planeFound1);
    EXPECT_FALSE(planeFound2);
}
