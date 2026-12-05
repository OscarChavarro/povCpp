#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RaySolidClassification.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"

TEST(RaySolidClassificationTest, NonunitRayAndClippedInterior) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray;
    ray.setOriginAndDirection(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus status1 = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Supported, status1);
    ASSERT_EQ(2u, result.boundaries.size());
    EXPECT_DOUBLE_EQ(1, result.boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(2, result.boundaries.get(1).t);
    EXPECT_EQ(&sphere, result.boundaries.get(0).geometry);
    EXPECT_FALSE(result.boundaries.get(0).normalReversed);
    ASSERT_EQ(3L, result.insideSegments.size());
    EXPECT_EQ(false, result.insideSegments.get(0));
    EXPECT_EQ(true, result.insideSegments.get(1));
    EXPECT_EQ(false, result.insideSegments.get(2));

    // Action
    const RaySolidQueryStatus status2 =
        sphere.classifyRay(ray, RayCrossingQuery(1.25,1.75), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Supported, status2);
    EXPECT_TRUE(result.boundaries.isEmpty());
    ASSERT_EQ(1L, result.insideSegments.size());
    EXPECT_EQ(true, result.insideSegments.get(0));
}

TEST(RaySolidClassificationTest, InteriorStartAndEndpointLimitingStates) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray;
    ray.setOriginAndDirection(Vector3Dd(0,0,0), Vector3Dd(2,0,0));
    RaySolidClassification result;

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(0,2), result);

    // Assert
    ASSERT_EQ(1u, result.boundaries.size());
    EXPECT_DOUBLE_EQ(0.5, result.boundaries.get(0).t);
    ASSERT_EQ(2L, result.insideSegments.size());
    EXPECT_EQ(true, result.insideSegments.get(0));
    EXPECT_EQ(false, result.insideSegments.get(1));

    // Action
    ray.setOrigin(Vector3Dd(-3,0,0));
    sphere.classifyRay(ray, RayCrossingQuery(1,2), result);

    // Assert
    EXPECT_EQ(2u, result.boundaries.size());
    ASSERT_EQ(3L, result.insideSegments.size());
    EXPECT_EQ(false, result.insideSegments.get(0));
    EXPECT_EQ(true, result.insideSegments.get(1));
    EXPECT_EQ(false, result.insideSegments.get(2));

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(2,3), result);

    // Assert
    ASSERT_EQ(1u, result.boundaries.size());
    EXPECT_DOUBLE_EQ(2, result.boundaries.get(0).t);
    ASSERT_EQ(2L, result.insideSegments.size());
    EXPECT_EQ(true, result.insideSegments.get(0));
    EXPECT_EQ(false, result.insideSegments.get(1));
}

TEST(RaySolidClassificationTest, TangencyIsASurfaceEventButNotAnInterior) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray(Vector3Dd(-2,1,0), Vector3Dd(1,0,0));
    RayCrossingTestCollector crossings;
    RaySolidClassification result;

    // Action
    sphere.emitRayCrossings(ray, RayCrossingQuery(0,4), crossings);
    const RaySolidQueryStatus status = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    ASSERT_EQ(1u, crossings.roots.size());
    EXPECT_EQ(RayCrossingKind::Tangent, crossings.kinds.get(0));
    EXPECT_EQ(RaySolidQueryStatus::Supported, status);
    EXPECT_TRUE(result.boundaries.isEmpty());
    ASSERT_EQ(1L, result.insideSegments.size());
    EXPECT_EQ(false, result.insideSegments.get(0));
}

TEST(RaySolidClassificationTest, MissAndUnboundedInterval) {
    // 1. Arrange
    Sphere sphere(1);
    RaySolidClassification result;
    Ray ray(Vector3Dd(-3,2,0), Vector3Dd(1,0,0));
    const double inf = java::Double::POSITIVE_INFINITY;

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_TRUE(result.boundaries.isEmpty());
    ASSERT_EQ(1L, result.insideSegments.size());
    EXPECT_EQ(false, result.insideSegments.get(0));

    // Action
    ray.setOrigin(Vector3Dd(-3,0,0));
    sphere.classifyRay(ray, RayCrossingQuery(-inf,inf), result);

    // Assert
    ASSERT_EQ(2u, result.boundaries.size());
    EXPECT_DOUBLE_EQ(2, result.boundaries.get(0).t);
    EXPECT_DOUBLE_EQ(4, result.boundaries.get(1).t);
    ASSERT_EQ(3L, result.insideSegments.size());
    EXPECT_EQ(false, result.insideSegments.get(0));
    EXPECT_EQ(true, result.insideSegments.get(1));
    EXPECT_EQ(false, result.insideSegments.get(2));
}

TEST(RaySolidClassificationTest, InvalidUnsupportedAndIndeterminateClearReusedResult) {
    // 1. Arrange
    Sphere sphere(1);
    Torus unsupported(2,1);
    Ray ray(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));
    RaySolidClassification result;
    const RayCrossingQuery invalidQueries[] = {RayCrossingQuery(4,0), RayCrossingQuery(1,1),
            RayCrossingQuery(0,4,0.001), RayCrossingQuery(0,4,0,0.001),
            RayCrossingQuery(java::Double::NaN,4)};

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(0,4), result);
    const RaySolidQueryStatus status1 = unsupported.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Unsupported, status1);
    EXPECT_TRUE(result.boundaries.isEmpty());
    EXPECT_TRUE(result.insideSegments.isEmpty());

    // Action / Assert
    for (const RayCrossingQuery& query : invalidQueries) {
        sphere.classifyRay(ray, RayCrossingQuery(0,4), result);
        EXPECT_EQ(RaySolidQueryStatus::InvalidInput, sphere.classifyRay(ray, query, result));
        EXPECT_TRUE(result.boundaries.isEmpty());
        EXPECT_TRUE(result.insideSegments.isEmpty());
    }

    // Action
    ray.setDirection(Vector3Dd(0,0,0));
    const RaySolidQueryStatus status2 = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);
    ray.setDirection(Vector3Dd(1e300,0,0));
    const RaySolidQueryStatus status3 = sphere.classifyRay(ray, RayCrossingQuery(0,4), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::InvalidInput, status2);
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status3);
    EXPECT_TRUE(result.insideSegments.isEmpty());
}

TEST(RaySolidClassificationTest, UnrepresentableRadiusIsNotReportedAsEmpty) {
    // 1. Arrange
    Sphere tiny(1e-300);
    Ray ray(Vector3Dd(0,0,0), Vector3Dd(1,0,0));
    RaySolidClassification result;

    // Action
    const RaySolidQueryStatus status =
        tiny.classifyRay(ray, RayCrossingQuery(-1e-301,1e-301), result);

    // Assert
    EXPECT_EQ(RaySolidQueryStatus::Indeterminate, status);
    EXPECT_TRUE(result.boundaries.isEmpty());
    EXPECT_TRUE(result.insideSegments.isEmpty());
}

TEST(RaySolidClassificationTest, NativeListsRetainCapacityAndCopiesAreIndependent) {
    // 1. Arrange
    Sphere sphere(1);
    Ray ray(Vector3Dd(-3,0,0), Vector3Dd(1,0,0));
    RaySolidClassification result;
    RaySolidClassification assigned;

    // Action
    sphere.classifyRay(ray, RayCrossingQuery(0,5), result);

    // Assert
    ASSERT_EQ(2L, result.boundaries.size());

    // Action
    RaySolidBoundary* boundaryStorage = ArrayListStorage::data(result.boundaries);
    bool* segmentStorage = ArrayListStorage::data(result.insideSegments);
    RaySolidClassification copied(result);
    assigned = result;
    sphere.classifyRay(ray, RayCrossingQuery(2.5,3.5), result);

    // Assert
    EXPECT_TRUE(result.boundaries.isEmpty());
    EXPECT_EQ(segmentStorage, ArrayListStorage::data(result.insideSegments));
    ASSERT_EQ(2L, copied.boundaries.size());
    ASSERT_EQ(2L, assigned.boundaries.size());

    // Action
    copied.boundaries.get(0).t = 99;

    // Assert
    EXPECT_DOUBLE_EQ(2, assigned.boundaries.get(0).t);
    EXPECT_EQ(3L, copied.insideSegments.size());
    EXPECT_EQ(1L, result.insideSegments.size());
    EXPECT_TRUE(result.insideSegments.get(0));

    // Action
    // The emptied list kept its storage: refilling it does not reallocate
    sphere.classifyRay(ray, RayCrossingQuery(0,5), result);

    // Assert
    ASSERT_EQ(2L, result.boundaries.size());
    EXPECT_EQ(boundaryStorage, ArrayListStorage::data(result.boundaries));
}

TEST(RaySolidClassificationTest, JavaDoubleClassifiesSpecialValues) {
    // Action / Assert
    EXPECT_TRUE(java::Double::isNaN(java::Double::NaN));
    EXPECT_FALSE(java::Double::isFinite(java::Double::NaN));
    EXPECT_FALSE(java::Double::isFinite(java::Double::POSITIVE_INFINITY));
    EXPECT_FALSE(java::Double::isFinite(java::Double::NEGATIVE_INFINITY));
    EXPECT_TRUE(java::Double::isFinite(java::Double::MAX_VALUE));
    EXPECT_TRUE(java::Double::isFinite(java::Double::MIN_VALUE));
    EXPECT_FALSE(java::Double::isNaN(0));
}
