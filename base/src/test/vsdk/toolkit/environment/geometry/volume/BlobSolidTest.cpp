#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"

TEST(BlobSolidTest, SingleComponentIsTheThresholdSphere) {
    // 1. Arrange
    // (1 - d^2/4)^2 > 0.5 inside d^2 < 4 (1 - sqrt(0.5)).
    const double radius = std::sqrt(4.0*(1.0 - std::sqrt(0.5)));

    // Action / Assert
    for (int sturm = 0; sturm < 2; ++sturm) {
        BlobSolid blob(0.5, sturm != 0);
        blob.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 2.0, 1.0));
        const Ray ray = Ray::fromAffine(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0));
        RaySolidClassification classification;
        ASSERT_EQ(blob.classifyRay(ray, RayCrossingQuery(0, 20), classification), RaySolidQueryStatus::Supported);
        ASSERT_EQ(classification.boundaries.size(), 2);
        EXPECT_NEAR(classification.boundaries.get(0).t, 5 - radius, 1e-9);
        EXPECT_NEAR(classification.boundaries.get(1).t, 5 + radius, 1e-9);
        EXPECT_FALSE(classification.insideSegments.get(0));
        EXPECT_TRUE(classification.insideSegments.get(1));
        RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL, false);
        ASSERT_TRUE(blob.doIntersectionFirstHit(ray, &hit));
        EXPECT_NEAR(hit.normal.x(), -1, 1e-12);
        EXPECT_EQ(blob.classifyPointCertified(Vector3Dd(0, 0, 0), 0.1), GeometryContainment::Inside);
        EXPECT_EQ(blob.classifyPointCertified(Vector3Dd(3, 0, 0), 0.5), GeometryContainment::Outside);
        EXPECT_EQ(blob.classifyPointCertified(Vector3Dd(0, radius, 0), 0.01), GeometryContainment::Boundary);
    }
}

TEST(BlobSolidTest, OverlappingComponentsMergeAndBoundsFollowStrengthSigns) {
    // 1. Arrange
    BlobSolid blob(0.6, false);
    blob.addComponent(BlobComponent(Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
    blob.addComponent(BlobComponent(Vector3Dd(0.8, 0, 0), 1.5, 1.0));
    RayCrossingTestCollector crossings;
    GeometryBounds bounds;
    blob.getBounds(bounds);
    BlobSolid everywhere(-0.1, false);
    everywhere.addComponent(BlobComponent(Vector3Dd(0, 0, 0), 1.0, 1.0));

    // Action
    const RayCrossingSupport support = blob.emitRayCrossings(Ray::fromAffine(Vector3Dd(-5, 0, 0), Vector3Dd(1, 0, 0)),
        RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), crossings);
    const GeometryContainment containment = blob.classifyPoint(Vector3Dd(0, 0, 0), 0);

    // Assert
    ASSERT_EQ(support, RayCrossingSupport::Supported);
    ASSERT_EQ(crossings.roots.size(), 2);
    EXPECT_EQ(crossings.kinds.get(0), RayCrossingKind::Entering);
    EXPECT_EQ(crossings.kinds.get(1), RayCrossingKind::Leaving);
    EXPECT_EQ(containment, GeometryContainment::Inside);
    ASSERT_EQ(bounds.getKind(), GeometryBounds::Kind::Finite);
    EXPECT_LE(bounds.getMinimum().x(), -2.3);
    EXPECT_GE(bounds.getMaximum().x(), 2.3);
    EXPECT_LE(bounds.getMaximum().x(), 2.3 + 1e-12);

    // Action
    blob.addComponent(BlobComponent(Vector3Dd(10, 0, 0), 1.0, -1.0));
    blob.getBounds(bounds);

    // Assert
    EXPECT_LE(bounds.getMaximum().x(), 2.3 + 1e-12);

    // Action
    everywhere.getBounds(bounds);

    // Assert
    EXPECT_EQ(bounds.getKind(), GeometryBounds::Kind::Unbounded);
    EXPECT_TRUE(BlobComponent(Vector3Dd(0, 0, 0), 1e-6, 1.0).isDegenerate());
}
