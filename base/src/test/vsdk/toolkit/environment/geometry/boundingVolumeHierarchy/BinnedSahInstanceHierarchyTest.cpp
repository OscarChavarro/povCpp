#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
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

// Closest hit over transformed copies of meshes: the visitor of the
// instance hierarchy tests one mesh hierarchy in object space.
class _InstanceTestClosestHit : public BinnedSahInstanceVisitor {
  public:
    const java::ArrayList<BinnedSahTriangleHierarchy *> &meshes;
    const java::ArrayList<int> &meshOfInstance;
    const java::ArrayList<java::ArrayList<double> > &positions;
    const java::ArrayList<java::ArrayList<int> > &indexes;
    int bestInstance;
    int bestTriangle;
    _InstanceTestClosestHit(const java::ArrayList<BinnedSahTriangleHierarchy *> &inMeshes,
        const java::ArrayList<int> &inMeshOfInstance,
        const java::ArrayList<java::ArrayList<double> > &inPositions,
        const java::ArrayList<java::ArrayList<int> > &inIndexes)
        : meshes(inMeshes), meshOfInstance(inMeshOfInstance), positions(inPositions),
          indexes(inIndexes), bestInstance(-1), bestTriangle(-1) {}
    void visit(int instance, const Ray &objectRay, double &inOutBestT)
    {
        const int m = meshOfInstance.get(instance);
        double t, u, v;
        int triangle;
        if (!meshes.get(m)->firstHit(objectRay, positions.get(m), indexes.get(m), t, u, v, triangle)) return;
        if (t < inOutBestT || (t == inOutBestT && instance < bestInstance)) {
            inOutBestT = t;
            bestInstance = instance;
            bestTriangle = triangle;
        }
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

static Matrix4x4d instanceTransform(int k)
{
    const Matrix4x4d identity;
    const Matrix4x4d rotation = identity.axisRotation(0.3 + 0.7 * k, 1.0, 0.5 * k, 0.25);
    const Matrix4x4d scale = identity.scale(0.2 + 0.05 * (k % 3), 0.25, 0.15 + 0.05 * (k % 2));
    const Matrix4x4d translation = identity.translation(
        (k % 5) * 0.6 - 1.2, ((k / 5) % 5) * 0.6 - 1.2, (k % 3) * 0.4 - 0.4);
    return translation.multiply(rotation.multiply(scale));
}

TEST(BinnedSahInstanceHierarchyTest, TransformedInstancesMatchLinearLoop) {
    // 1. Arrange
    java::ArrayList<java::ArrayList<double> > positions;
    java::ArrayList<java::ArrayList<int> > indexes;
    java::ArrayList<BinnedSahTriangleHierarchy *> meshes;
    for (int m = 0; m < 3; m++) {
        java::ArrayList<double> p;
        java::ArrayList<int> i;
        if (m == 1) buildGrid(6, p, i); else buildSoup(60 + 40 * m, p, i);
        positions.add(p);
        indexes.add(i);
    }
    // Built after the arrays stop moving (the hierarchies keep no pointers,
    // the arrays are passed again on each query).
    for (int m = 0; m < 3; m++) {
        BinnedSahTriangleHierarchy *h = new BinnedSahTriangleHierarchy();
        h->build(positions.get(m), indexes.get(m));
        meshes.add(h);
    }
    java::ArrayList<double> objectBoxes;
    java::ArrayList<Matrix4x4d> transforms;
    java::ArrayList<int> meshOfInstance;
    BinnedSahInstanceHierarchy instances;
    TriangleAccelerationTestRandom random(23);
    int hits = 0;
    for (int k = 0; k < 40; k++) {
        const int m = k % 3;
        double bounds[6];
        meshes.get(m)->getVertexBounds(bounds);
        for (int c = 0; c < 6; c++) objectBoxes.add(bounds[c]);
        transforms.add(instanceTransform(k));
        meshOfInstance.add(m);
    }
    // One empty instance: never reached.
    for (int c = 0; c < 3; c++) objectBoxes.add(1.0);
    for (int c = 0; c < 3; c++) objectBoxes.add(-1.0);
    transforms.add(Matrix4x4d());
    meshOfInstance.add(0);

    // Action
    instances.build(objectBoxes, transforms);

    // Assert
    ASSERT_EQ(41, instances.getInstanceCount());
    EXPECT_LE(instances.getHierarchy().getDepth(), BinnedSahHierarchy::MAXIMUM_DEPTH);

    // Action / Assert
    for (int k = 0; k < 2000; k++) {
        const Ray ray = randomRay(random, k);
        _InstanceTestClosestHit linear(meshes, meshOfInstance, positions, indexes);
        double linearT = 1e308;
        for (int i = 0; i < 40; i++) {
            linear.visit(i, instances.toObjectSpace(i, ray), linearT);
        }
        _InstanceTestClosestHit accelerated(meshes, meshOfInstance, positions, indexes);
        double acceleratedT = 1e308;
        instances.traverseClosest(ray, accelerated, acceleratedT);
        ASSERT_EQ(linear.bestInstance, accelerated.bestInstance) << "ray " << k;
        EXPECT_EQ(linear.bestTriangle, accelerated.bestTriangle) << "ray " << k;
        EXPECT_EQ(linearT, acceleratedT) << "ray " << k;
        if (linear.bestInstance >= 0) hits++;
    }

    // Assert
    EXPECT_GT(hits, 200);

    for (long int m = 0; m < meshes.size(); m++) delete meshes.get(m);
}

TEST(BinnedSahInstanceHierarchyTest, ObjectRayKeepsWorldParameter) {
    // 1. Arrange
    java::ArrayList<double> objectBoxes;
    for (int c = 0; c < 3; c++) objectBoxes.add(-1.0);
    for (int c = 0; c < 3; c++) objectBoxes.add(1.0);
    java::ArrayList<Matrix4x4d> transforms;
    transforms.add(instanceTransform(7));
    BinnedSahInstanceHierarchy instances;
    instances.build(objectBoxes, transforms);
    const Ray world(Vector3Dd(0.3, -2, 0.7), Vector3Dd(0.1, 1, -0.2));
    const Ray object = instances.toObjectSpace(0, world);
    // The point at t in object space, taken back, is the world point at t.
    const double t = 1.7;
    const Vector3Dd objectPoint = object.getOrigin().add(object.getDirection().multiply(t));
    const Vector3Dd expected = world.getOrigin().add(world.getDirection().multiply(t));

    // Action
    const Vector3Dd back = BinnedSahInstanceHierarchy::transformPoint(
        instances.getObjectToWorld(0), objectPoint);

    // Assert
    EXPECT_NEAR(expected.x(), back.x(), 1e-12);
    EXPECT_NEAR(expected.y(), back.y(), 1e-12);
    EXPECT_NEAR(expected.z(), back.z(), 1e-12);
}
