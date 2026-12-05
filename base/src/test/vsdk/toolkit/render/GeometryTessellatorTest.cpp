#include <cmath>
#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Tube.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"

/*
C++ counterpart of Java's `GeometryTessellatorTest`. The arrays returned by
`GeometryTessellator` are owned by the test.
*/
namespace {

const double EPS = 1.0e-6;

}

TEST(GeometryTessellatorTest, given_equalCones_when_keysComputed_then_areEqualAndDifferFromOtherCones)
{
    // 1. Arrange
    Cone a(1, 0.5, 2);
    Cone b(1, 0.5, 2);
    Cone c(1, 0.25, 2);

    // Action
    java::String ka = GeometryTessellator::meshKey(&a);

    // Assert
    EXPECT_TRUE(ka.equals(java::String("cone/1.0/0.5/2.0")));
    EXPECT_TRUE(GeometryTessellator::meshKey(&b).equals(ka));
    EXPECT_FALSE(GeometryTessellator::meshKey(&c).equals(ka));
}

TEST(GeometryTessellatorTest, given_unsupportedGeometry_when_tessellated_then_isNull)
{
    // 1. Arrange
    Sphere sphere(1);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(&sphere, true);

    // Assert
    EXPECT_EQ(arrays, nullptr);
    EXPECT_TRUE(GeometryTessellator::meshKey(&sphere).isEmpty());
}

TEST(GeometryTessellatorTest, given_cone_when_tessellated_then_sideAndBothCaps)
{
    // 1. Arrange
    Cone cone(1, 0.5, 2);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(&cone, false);

    // Assert
    ASSERT_NE(arrays, nullptr);
    int slices = GeometryTessellator::SLICES;
    EXPECT_EQ(arrays->getVertexCount(), (2 * slices + 2 * slices) * 3);
    EXPECT_EQ(arrays->getTangents().size(), 0);
    delete arrays;
}

TEST(GeometryTessellatorTest, given_arrow_when_tessellatedWithSlices_then_shaftCapHeadAndRing)
{
    // 1. Arrange
    Arrow arrow(1.0, 0.5, 0.1, 0.2);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellateArrow(&arrow, 16, true);

    // Assert
    ASSERT_NE(arrays, nullptr);
    // Shaft side (2 per slice), bottom cap (1), head cone (1), ring (2)
    EXPECT_EQ(arrays->getVertexCount(), 16 * 6 * 3);
    EXPECT_GT(arrays->getTangents().size(), 0);
    float maxZ = 0;
    for ( long i = 2; i < arrays->getPositions().size(); i += 3 ) {
        maxZ = java::Math::max(maxZ, arrays->getPositions().get(i));
    }
    EXPECT_NEAR((double)maxZ, 1.5, EPS);
    EXPECT_TRUE(GeometryTessellator::meshKey(&arrow).equals(
        java::String("arrow/1.0/0.5/0.1/0.2")));
    delete arrays;
}

TEST(GeometryTessellatorTest, given_box_when_tessellated_then_sixFacesLookOutside)
{
    // 1. Arrange
    Box box(2, 4, 6);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(&box, false);

    // Assert
    ASSERT_NE(arrays, nullptr);
    EXPECT_EQ(arrays->getVertexCount(), 6 * 2 * 3);
    const java::ArrayList<float>& p = arrays->getPositions();
    const java::ArrayList<float>& n = arrays->getNormals();
    for ( int t = 0; t < arrays->getVertexCount(); t += 3 ) {
        Vector3Dd a(p.get(3 * t), p.get(3 * t + 1), p.get(3 * t + 2));
        Vector3Dd b(p.get(3 * t + 3), p.get(3 * t + 4), p.get(3 * t + 5));
        Vector3Dd c(p.get(3 * t + 6), p.get(3 * t + 7), p.get(3 * t + 8));
        Vector3Dd normal(n.get(3 * t), n.get(3 * t + 1), n.get(3 * t + 2));
        EXPECT_GT(b.subtract(a).crossProduct(c.subtract(a))
            .dotProduct(normal), 0);
    }
    EXPECT_NEAR(arrays->getCharacteristicSize(), 6, EPS);
    delete arrays;
}

TEST(GeometryTessellatorTest, given_torus_when_tessellated_then_pointsAreOnItsSurface)
{
    // 1. Arrange
    Torus torus(2, 0.5);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(&torus, false);

    // Assert
    ASSERT_NE(arrays, nullptr);
    EXPECT_EQ(arrays->getVertexCount(),
        GeometryTessellator::TORUS_MAJOR_SEGMENTS *
        GeometryTessellator::TORUS_MINOR_SEGMENTS * 6);
    const java::ArrayList<float>& p = arrays->getPositions();
    for ( long i = 0; i < p.size(); i += 3 ) {
        double ring = std::sqrt(p.get(i) * p.get(i) +
            p.get(i + 1) * p.get(i + 1)) - 2;
        EXPECT_NEAR(std::sqrt(ring * ring + p.get(i + 2) * p.get(i + 2)),
            0.5, EPS);
    }
    delete arrays;
}

TEST(GeometryTessellatorTest, given_torusSegments_when_tessellated_then_gridOfThoseQuads)
{
    // 1. Arrange
    Torus torus(2, 0.5);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellateTorus(&torus, 10, 6, false);

    // Assert
    ASSERT_NE(arrays, nullptr);
    EXPECT_EQ(arrays->getVertexCount(), 10 * 6 * 6);
    const java::ArrayList<float>& n = arrays->getNormals();
    EXPECT_NEAR((double)n.get(0), 1, EPS);
    EXPECT_NEAR((double)n.get(2), 0, EPS);
    delete arrays;
}

TEST(GeometryTessellatorTest, given_washer_when_tessellated_then_isADoubleSidedRing)
{
    // 1. Arrange
    Tube washer(0.5, 1, 0);
    Tube tube(0.5, 1, 2);

    // Action
    TriangleArrayBuilder::TriangleArrays* ring =
        GeometryTessellator::tessellate(&washer, false);
    TriangleArrayBuilder::TriangleArrays* walls =
        GeometryTessellator::tessellate(&tube, false);

    // Assert
    ASSERT_NE(ring, nullptr);
    ASSERT_NE(walls, nullptr);
    int slices = GeometryTessellator::SLICES;
    EXPECT_TRUE(washer.isWasher());
    EXPECT_EQ(ring->getFrontVertexCount(), slices * 2 * 3);
    EXPECT_EQ(ring->getVertexCount(), 2 * slices * 2 * 3);
    // External and internal walls, and two rings
    EXPECT_EQ(walls->getVertexCount(), 4 * slices * 2 * 3);
    delete ring;
    delete walls;
}

TEST(GeometryTessellatorTest, given_squarePrism_when_tessellated_then_wallsAndCaps)
{
    // 1. Arrange
    Prism prism(4, 1, 2);

    // Action
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(&prism, false);

    // Assert
    ASSERT_NE(arrays, nullptr);
    // 4 walls of 2 triangles, and 2 caps of 2 triangles
    EXPECT_EQ(arrays->getVertexCount(), (4 * 2 + 2 * 2) * 3);
    EXPECT_TRUE(GeometryTessellator::meshKey(&prism).startsWith("prism/2.0/4/"));
    delete arrays;
}

TEST(GeometryTessellatorTest, given_plane_when_shownMinMaxComputed_then_isASquareAroundTheClosestPoint)
{
    // 1. Arrange
    InfinitePlane plane(0, 0, 2, -6);
    double minmax[6];

    // Action
    GeometryTessellator::calculateInfinitePlaneShownMinMax(&plane, minmax);
    TriangleArrayBuilder::TriangleArrays* arrays =
        GeometryTessellator::tessellate(&plane, false);

    // Assert
    ASSERT_NE(arrays, nullptr);
    double h = GeometryTessellator::INFINITE_PLANE_SIZE / 2;
    EXPECT_NEAR(minmax[0], -h, EPS);
    EXPECT_NEAR(minmax[4], h, EPS);
    EXPECT_NEAR(minmax[2], 3, EPS);
    EXPECT_NEAR(minmax[5], 3, EPS);
    int tiles = GeometryTessellator::INFINITE_PLANE_TILES;
    EXPECT_EQ(arrays->getFrontVertexCount(), tiles * tiles * 6);
    EXPECT_EQ(arrays->getVertexCount(), 2 * tiles * tiles * 6);
    delete arrays;
}
