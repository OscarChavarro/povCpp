#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"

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

// The identity of a hit (P1 of the shared memory plan): the hit carries its
// triangle, so two queries over one mesh never see each other's result.
TEST(RayHitTest, CarriesTheHitPrimitive) {
    // 1. Arrange
    TriangleMesh mesh;
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(10, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    RayHit fresh;
    const Ray first(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    const Ray second(Vector3Dd(-0.83, 0.71, 2), Vector3Dd(0, 0, -1));
    RayHit firstHit;
    RayHit secondHit;
    RayHit again;
    RayHit copy;
    const Ray miss(Vector3Dd(50, 50, 2), Vector3Dd(0, 0, -1));

    // Action
    const bool intersects1 = mesh.doIntersectionFirstHit(first, &firstHit);
    const bool intersects2 = mesh.doIntersectionFirstHit(second, &secondHit);
    const bool intersects3 = mesh.doIntersectionFirstHit(first, &again);
    copy.clone(firstHit);

    // Assert
    EXPECT_EQ(-1, fresh.getMeshIndex());
    EXPECT_EQ(-1, fresh.getTriangleIndex());
    ASSERT_TRUE(intersects1);
    ASSERT_TRUE(intersects2);
    EXPECT_GE(firstHit.getTriangleIndex(), 0);
    EXPECT_GE(secondHit.getTriangleIndex(), 0);
    EXPECT_NE(firstHit.getTriangleIndex(), secondHit.getTriangleIndex());
    EXPECT_EQ(-1, firstHit.getMeshIndex()); // a mesh is not a group member
    ASSERT_TRUE(intersects3);
    // The second query left the first result as it was
    EXPECT_EQ(firstHit.getTriangleIndex(), again.getTriangleIndex());
    EXPECT_EQ(firstHit.getTriangleIndex(), copy.getTriangleIndex());

    // Action
    copy.resetForDistanceOnly();
    again.clear();

    // Assert
    EXPECT_EQ(-1, copy.getTriangleIndex());
    EXPECT_EQ(-1, again.getTriangleIndex());

    // Action
    const bool intersects4 = mesh.doIntersectionFirstHit(miss, &firstHit);

    // Assert
    ASSERT_FALSE(intersects4);
    EXPECT_EQ(-1, firstHit.getTriangleIndex());
}

// Leaf size parameter: leaves never exceed twice the requested size (they
// may keep up to that when a split is not cheaper), and size 1 gives one
// primitive per leaf on boxes that never share a centroid.
// P1b of the shared memory plan: with the primitive of the first-hit query in
// the RayHit, doExtraInformation tests only that triangle of that mesh and
// gives the data of the full search, bit for bit; a primitive it can not use
// (out of range) makes it search again.
TEST(RayHitTest, KnownPrimitiveGivesTheSameSurfaceData) {
    // 1. Arrange
    TriangleMeshGroup group;
    for (int m = 0; m < 60; m++) {
        java::ArrayList<double> positions;
        java::ArrayList<int> indexes;
        if (m % 3 == 0) {
            buildGrid(4, positions, indexes);
            for (long int i = 0; i < positions.size(); i += 3) {
                positions.get(i) = positions.get(i) * 0.2 + (m % 6) * 0.3 - 0.9;
                positions.get(i + 1) = positions.get(i + 1) * 0.2 + (m / 6) * 0.2 - 0.9;
            }
        }
        else {
            buildSoup(40, positions, indexes);
        }
        TriangleMesh mesh;
        mesh.getVertexPositions() = positions;
        mesh.getTriangleIndexes() = indexes;
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
        group.addMesh(mesh);
    }
    group.prepareAccelerationStructures(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    TriangleAccelerationTestRandom random(11);
    int hits = 0;

    // Action / Assert
    for (int k = 0; k < 2000; k++) {
        const Ray ray = randomRay(random, k);
        RayHit first;
        if (!group.doIntersectionFirstHit(ray, &first)) continue;
        ASSERT_TRUE(first.getRay() != 0);
        const double t = first.getRay()->getT();

        RayHit searched;
        group.doExtraInformation(ray, t, &searched);
        RayHit known;
        known.setMeshIndex(first.getMeshIndex());
        known.setTriangleIndex(first.getTriangleIndex());
        group.doExtraInformation(ray, t, &known);
        RayHit unusable;
        unusable.setMeshIndex(first.getMeshIndex());
        unusable.setTriangleIndex(1000000);
        group.doExtraInformation(ray, t, &unusable);

        ASSERT_TRUE(searched.getRay() != 0);
        hits++;
        const RayHit* others[2] = { &known, &unusable };
        for (int o = 0; o < 2; o++) {
            const RayHit& other = *others[o];
            ASSERT_TRUE(other.getRay() != 0);
            EXPECT_EQ(searched.getMeshIndex(), other.getMeshIndex());
            EXPECT_EQ(searched.getTriangleIndex(), other.getTriangleIndex());
            EXPECT_EQ(searched.getRay()->getT(), other.getRay()->getT());
            EXPECT_EQ(searched.point, other.point);
            EXPECT_EQ(searched.normal, other.normal);
            EXPECT_EQ(searched.tangent, other.tangent);
            EXPECT_EQ(searched.u, other.u);
            EXPECT_EQ(searched.v, other.v);
            EXPECT_EQ(searched.material, other.material);
        }
        EXPECT_EQ(first.getMeshIndex(), searched.getMeshIndex());
        EXPECT_EQ(first.getTriangleIndex(), searched.getTriangleIndex());
    }

    // Assert
    EXPECT_GT(hits, 300);
}
