#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

static void addVertex(java::ArrayList<double> &positions, double x, double y, double z)
{
    positions.add(x);
    positions.add(y);
    positions.add(z);
}

static void addTriangle(java::ArrayList<int> &indexes, int a, int b, int c)
{
    indexes.add(a);
    indexes.add(b);
    indexes.add(c);
}

// Closed height field with shared vertices and edges, and an axis aligned
// flat part (zero thickness boxes) to exercise ties and degenerate slabs.
static void buildGrid(int n, java::ArrayList<double> &positions, java::ArrayList<int> &indexes)
{
    for (int j = 0; j <= n; j++) {
        for (int i = 0; i <= n; i++) {
            const double x = (double)i / n * 2 - 1;
            const double y = (double)j / n * 2 - 1;
            const double z = x < 0 ? 0.0 : 0.3 * x * y;
            addVertex(positions, x, y, z);
        }
    }
    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            const int a = j * (n + 1) + i;
            addTriangle(indexes, a, a + 1, a + n + 2);
            addTriangle(indexes, a, a + n + 2, a + n + 1);
        }
    }
}

TEST(RaytraceStatisticsTest, CountsHierarchyWork) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(20, positions, indexes);
    BinnedSahTriangleHierarchy hierarchy;
    hierarchy.build(positions, indexes);
    const Ray ray(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    double t, u, v;
    int triangle;

    RaytraceStatistics::setEnabled(false);
    RaytraceStatistics::reset();

    // Action
    const bool hitFound1 = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

    // Assert
    ASSERT_TRUE(hitFound1);
    EXPECT_EQ(0, RaytraceStatistics::getPrimitiveLevelTraversals());

    // Action
    RaytraceStatistics::setEnabled(true);
    const bool hitFound2 = hierarchy.firstHit(ray, positions, indexes, t, u, v, triangle);

    // Assert
    ASSERT_TRUE(hitFound2);
    EXPECT_EQ(1, RaytraceStatistics::getPrimitiveLevelTraversals());
    const long long visits = RaytraceStatistics::getPrimitiveLevelNodeVisits();
    const long long tests = RaytraceStatistics::getPrimitiveLevelPrimitiveTests();
    EXPECT_GT(visits, 0);
    EXPECT_GT(tests, 0);
    EXPECT_LT(tests, (long long)(indexes.size() / 3));
    EXPECT_LE(visits, hierarchy.getNodeCount());

    // Action
    TriangleAccelerationStructure::firstHitBruteForce(ray, positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_EQ(2, RaytraceStatistics::getPrimitiveLevelTraversals());
    EXPECT_EQ(tests + (long long)(indexes.size() / 3),
        RaytraceStatistics::getPrimitiveLevelPrimitiveTests());
    EXPECT_EQ(visits, RaytraceStatistics::getPrimitiveLevelNodeVisits());

    RaytraceStatistics::setEnabled(false);
    RaytraceStatistics::reset();
}
