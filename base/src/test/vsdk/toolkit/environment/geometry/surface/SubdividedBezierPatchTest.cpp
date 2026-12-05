#include <cmath>
#include <string>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"

// Control net over x = i, y = j, so the patch's x and y are 3u and 3v.
static void curvedNet(Vector3Dd (&net)[4][4])
{
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) net[i][j] = Vector3Dd(i, j, 0.6*std::sin(1.3*i + 0.8*j));
    }
}

TEST(SubdividedBezierPatchTest, EverySubdivisionApproachesTheBezierSurface) {
    // 1. Arrange
    Vector3Dd net[4][4];
    const BezierPatchSubdivision kinds[5] = {BezierPatchSubdivision::UniformGrid,
        BezierPatchSubdivision::PrecomputedGrid, BezierPatchSubdivision::Adaptive,
        BezierPatchSubdivision::AdaptiveTree, BezierPatchSubdivision::SmoothGrid};
    const int steps[5] = {16, 16, 4, 4, 16};

    // Action
    curvedNet(net);

    // Action / Assert
    for (int k = 0; k < 5; ++k) {
        const SubdividedBezierPatch patch(kinds[k], steps[k], steps[k], 0.001, net);
        for (int s = 0; s < 25; ++s) {
            const double x = 0.3 + 0.1*s, y = 2.7 - 0.09*s;
            const Ray ray = Ray::fromAffine(Vector3Dd(x, y, 5), Vector3Dd(0, 0, -1));
            RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
            ASSERT_EQ(patch.queryFirstHit(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &hit),
                RayFirstHitStatus::Hit) << k << " " << s;
            const double exact = patch.evaluate(x/3, y/3).z();
            EXPECT_NEAR(hit.point.z(), exact, 0.02) << k << " " << s;
            // Normals face the u x v side, here +z; the PovRay smooth
            // interpolation can tilt them far from the surface normal.
            EXPECT_GT(hit.normal.z(), kinds[k] == BezierPatchSubdivision::SmoothGrid ? 0.0 : 0.5) << k << " " << s;
            EXPECT_NEAR(hit.normal.length(), 1, 1e-9);
        }
    }
}

TEST(SubdividedBezierPatchTest, OpenSurfaceCrossingsBoundsAndBudget) {
    // 1. Arrange
    Vector3Dd net[4][4];
    const Ray ray = Ray::fromAffine(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1));
    RayCrossingTestCollector crossings;
    RaySolidClassification classification;
    RayHit hit(RayHit::DETAIL_POINT, false);
    GeometryBounds bounds;
    // A spent budget stops the search.
    double depths[SubdividedBezierPatch::MAXIMUM_HITS];
    Vector3Dd points[SubdividedBezierPatch::MAXIMUM_HITS];
    Vector3Dd normals[SubdividedBezierPatch::MAXIMUM_HITS];
    RayHit copied(RayHit::DETAIL_POINT, false);
    RayHit original(RayHit::DETAIL_POINT, false);

    // Action
    curvedNet(net);
    const SubdividedBezierPatch patch(BezierPatchSubdivision::PrecomputedGrid, 8, 8, 0.1, net);
    const RayCrossingSupport support =
        patch.emitRayCrossings(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), crossings);
    const RaySolidQueryStatus status1 =
        patch.classifyRay(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), classification);
    const GeometryContainment containment = patch.classifyPoint(Vector3Dd(1, 1, 0), 0);
    const RayFirstHitStatus status2 =
        patch.queryFirstHit(ray, RayCrossingQuery(-1, java::Double::POSITIVE_INFINITY), &hit);
    const RayFirstHitStatus status3 = patch.queryFirstHit(ray, RayCrossingQuery(0, 1), &hit);
    patch.getBounds(bounds);
    const int intersects1 =
        patch.intersect(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1), 0.001, 0, 32, depths, points, normals);
    const int intersects2 =
        patch.intersect(Vector3Dd(1.4, 1.1, 5), Vector3Dd(0, 0, -1), 0.001, 32, 32, depths, points, normals);
    Geometry* copy = patch.copyGeometry();
    const RayFirstHitStatus status4 =
        copy->queryFirstHit(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &copied);
    const RayFirstHitStatus status5 =
        patch.queryFirstHit(ray, RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), &original);

    // Assert
    ASSERT_EQ(support, RayCrossingSupport::Supported);
    ASSERT_EQ(crossings.roots.size(), 1);
    EXPECT_EQ(status1, RaySolidQueryStatus::Unsupported);
    EXPECT_EQ(containment, GeometryContainment::Unsupported);
    EXPECT_EQ(status2, RayFirstHitStatus::Unsupported);
    EXPECT_EQ(status3, RayFirstHitStatus::Miss);
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_DOUBLE_EQ(bounds.getMaximum().x(), 3);
    EXPECT_DOUBLE_EQ(bounds.getMinimum().y(), 0);
    EXPECT_EQ(intersects1, 1);
    EXPECT_EQ(intersects2, 0);
    ASSERT_EQ(status4, RayFirstHitStatus::Hit);
    ASSERT_EQ(status5, RayFirstHitStatus::Hit);
    EXPECT_EQ(copied.getHitDistance(), original.getHitDistance());
    delete copy;

    // Action / Assert
    EXPECT_THROW(SubdividedBezierPatch(BezierPatchSubdivision::UniformGrid, 0, 4, 0.1, net), java::IllegalArgumentException);

    net[2][1] = Vector3Dd(java::Double::NaN, 0, 0);
    EXPECT_THROW(SubdividedBezierPatch(BezierPatchSubdivision::Adaptive, 2, 2, 0.1, net), java::IllegalArgumentException);
}
