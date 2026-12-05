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

// Many small meshes, as an OBJ file split in groups: the top level hierarchy
// must give the hit of the linear loop over the meshes (mesh, triangle,
// point, normal), including meshes sharing an edge.
TEST(TriangleMeshGroupTest, MeshHierarchyHitsMatchLinearLoop) {
    // 1. Arrange
    TriangleMeshGroup linear;
    TriangleMeshGroup accelerated;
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
        linear.addMesh(mesh);
        accelerated.addMesh(mesh);
    }
    accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    ASSERT_TRUE(accelerated.getMeshHierarchy() != 0);
    ASSERT_TRUE(linear.getMeshHierarchy() == 0);
    double preparedBounds[6];
    ASSERT_TRUE(accelerated.getPreparedMinMax(preparedBounds));
    TriangleAccelerationTestRandom random(5);
    int hits = 0;

    // Action
    double* walked = accelerated.getMinMax();

    // Assert
    for (int i = 0; i < 6; i++) EXPECT_EQ(walked[i], preparedBounds[i]) << i;
    delete [] walked;

    // Action / Assert
    for (int k = 0; k < 3000; k++) {
        const Ray ray = randomRay(random, k);
        RayHit hit0;
        RayHit hit1;
        const bool found0 = linear.doIntersectionFirstHit(ray, &hit0);
        const bool found1 = accelerated.doIntersectionFirstHit(ray, &hit1);
        ASSERT_EQ(found0, found1) << "ray " << k;
        // The identity of the hit travels in the hit, not in the group
        EXPECT_EQ(hit0.getMeshIndex(), hit1.getMeshIndex()) << "ray " << k;
        EXPECT_EQ(hit0.getTriangleIndex(), hit1.getTriangleIndex()) << "ray " << k;
        EXPECT_EQ(found0, hit0.getMeshIndex() >= 0) << "ray " << k;
        EXPECT_EQ(found0, hit0.getTriangleIndex() >= 0) << "ray " << k;
        if (found0) {
            hits++;
            EXPECT_EQ(hit0.point, hit1.point) << "ray " << k;
            EXPECT_EQ(hit0.normal, hit1.normal) << "ray " << k;
        }
    }

    // Assert
    EXPECT_GT(hits, 300);

    // Action
    accelerated.addMesh(TriangleMesh()); // drops the top level

    // Assert
    EXPECT_TRUE(accelerated.getMeshHierarchy() == 0);

    // Action
    accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod::BRUTE_FORCE);

    // Assert
    EXPECT_TRUE(accelerated.getMeshHierarchy() == 0);
}
