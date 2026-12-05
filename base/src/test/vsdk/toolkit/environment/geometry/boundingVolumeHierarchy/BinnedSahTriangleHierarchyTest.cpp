#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

namespace {

// Deterministic pseudo random numbers in [0, 1) (no platform rand()).
class TriangleAccelerationTestRandom {
  private:
    unsigned long state;
  public:
    explicit TriangleAccelerationTestRandom(unsigned long seed) : state(seed) {}
    double next()
    {
        state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
        return (double)state / 2147483648.0;
    }
};

}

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

// Triangle soup: overlapping triangles of mixed sizes in [-1, 1]^3.
static void buildSoup(int triangleCount, java::ArrayList<double> &positions,
    java::ArrayList<int> &indexes)
{
    TriangleAccelerationTestRandom random(7);
    for (int i = 0; i < triangleCount; i++) {
        const double cx = random.next() * 2 - 1;
        const double cy = random.next() * 2 - 1;
        const double cz = random.next() * 2 - 1;
        const double size = random.next() < 0.1 ? 0.8 : 0.08;
        for (int k = 0; k < 3; k++) {
            addVertex(positions, cx + (random.next() - 0.5) * size,
                cy + (random.next() - 0.5) * size, cz + (random.next() - 0.5) * size);
        }
        addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
    }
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

static Ray randomRay(TriangleAccelerationTestRandom &random, int k)
{
    const Vector3Dd origin(random.next() * 6 - 3, random.next() * 6 - 3, random.next() * 6 - 3);
    Vector3Dd target(random.next() * 2 - 1, random.next() * 2 - 1, random.next() * 2 - 1);
    Vector3Dd direction = target.subtract(origin).normalized();
    // Some rays exactly parallel to the axes, through vertices and edges.
    if (k % 7 == 0) direction = Vector3Dd(0, 0, k % 2 == 0 ? -1 : 1);
    if (k % 11 == 0) return Ray(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, -1));
    if (k % 13 == 0) return Ray(Vector3Dd(-0.5, 0.25, 2), Vector3Dd(0, 0, -1));
    return Ray(origin, direction);
}

static void expectSameAsBruteForce(TriangleAccelerationStructure &hierarchy,
    const java::ArrayList<double> &positions, const java::ArrayList<int> &indexes, int rayCount)
{
    hierarchy.build(positions, indexes);
    TriangleAccelerationTestRandom random(11);
    int hits = 0;
    for (int k = 0; k < rayCount; k++) {
        const Ray ray = randomRay(random, k);
        double t0 = 0, u0 = 0, v0 = 0, t1 = 0, u1 = 0, v1 = 0;
        int tri0 = -1, tri1 = -1;
        const bool hit0 = TriangleAccelerationStructure::firstHitBruteForce(
            ray, positions, indexes, t0, u0, v0, tri0);
        const bool hit1 = hierarchy.firstHit(ray, positions, indexes, t1, u1, v1, tri1);
        ASSERT_EQ(hit0, hit1) << "ray " << k;
        if (hit0) {
            hits++;
            EXPECT_EQ(tri0, tri1) << "ray " << k;
            EXPECT_EQ(t0, t1) << "ray " << k;
            EXPECT_EQ(u0, u1) << "ray " << k;
            EXPECT_EQ(v0, v1) << "ray " << k;
        }
    }
    EXPECT_GT(hits, rayCount / 10);
}

static void expectSameAsBruteForce(const java::ArrayList<double> &positions,
    const java::ArrayList<int> &indexes, int rayCount)
{
    BinnedSahTriangleHierarchy hierarchy;
    expectSameAsBruteForce(hierarchy, positions, indexes, rayCount);
}

TEST(BinnedSahTriangleHierarchyTest, SoupHitsMatchBruteForceExactly) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildSoup(3000, positions, indexes);

    // Action / Assert
    expectSameAsBruteForce(positions, indexes, 4000);
}

TEST(BinnedSahTriangleHierarchyTest, SharedEdgeGridHitsMatchBruteForceExactly) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(40, positions, indexes);

    // Action / Assert
    expectSameAsBruteForce(positions, indexes, 4000);
}

TEST(BinnedSahTriangleHierarchyTest, BuildIsDeterministicAndBounded) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildSoup(2000, positions, indexes);
    BinnedSahTriangleHierarchy a;
    BinnedSahTriangleHierarchy b;
    java::ArrayList<int> seen;

    // Action
    a.build(positions, indexes);
    b.build(positions, indexes);

    // Assert
    ASSERT_EQ(a.getNodeCount(), b.getNodeCount());
    const java::ArrayList<int> &orderA = a.getHierarchy().getPrimitiveOrder();
    const BinnedSahHierarchy &hierarchyA = a.getHierarchy();
    const java::ArrayList<int> &orderB = b.getHierarchy().getPrimitiveOrder();
    for (long int i = 0; i < orderA.size(); i++) {
        EXPECT_EQ(orderA.get(i), orderB.get(i));
    }
    EXPECT_LE(a.getDepth(), BinnedSahHierarchy::MAXIMUM_DEPTH);
    EXPECT_LE(a.getNodeCount(), 2L * 2000 - 1);
    EXPECT_GT(a.getDepth(), 5);
    // Every triangle appears exactly once in the leaves.
    for (int i = 0; i < 2000; i++) seen.add(0);
    for (long int i = 0; i < hierarchyA.getNodeCount(); i++) {
        for (int k = 0; k < hierarchyA.getCount((int)i); k++) {
            seen.get(orderA.get(hierarchyA.getLeftOrFirst((int)i) + k))++;
        }
    }
    for (int i = 0; i < 2000; i++) EXPECT_EQ(1, seen.get(i)) << i;
}

TEST(BinnedSahTriangleHierarchyTest, CoincidentCentroidsStillSplit) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    for (int i = 0; i < 100; i++) {
        addVertex(positions, -1, -1, 0);
        addVertex(positions, 1, -1, 0);
        addVertex(positions, 0, 2, 0);
        addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
    }
    BinnedSahTriangleHierarchy hierarchy;
    hierarchy.build(positions, indexes);
    double t = 0, u = 0, v = 0;
    int triangle = -1;

    // Action
    const bool hitFound = hierarchy.firstHit(Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1)),
        positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_GT(hierarchy.getNodeCount(), 1);
    ASSERT_TRUE(hitFound);
    EXPECT_EQ(0, triangle); // ties go to the lowest index, as brute force
    EXPECT_DOUBLE_EQ(1.0, t);
}

TEST(BinnedSahTriangleHierarchyTest, EmptyMeshMisses) {
    // 1. Arrange
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    BinnedSahTriangleHierarchy hierarchy;
    hierarchy.build(positions, indexes);
    double t = 0, u = 0, v = 0;
    int triangle = -1;

    // Action
    const bool hitFound = hierarchy.firstHit(Ray(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, -1)),
        positions, indexes, t, u, v, triangle);

    // Assert
    EXPECT_FALSE(hitFound);
}
