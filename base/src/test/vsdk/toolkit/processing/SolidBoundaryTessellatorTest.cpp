#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobComponent.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/processing/SolidBoundaryTessellator.h"
#include "vsdk/toolkit/processing/TessellationMeshCheck.h"

// A placed sphere: a closed, outward mesh of genus 0 whose vertices lie on the
// sphere, with the area and volume of the sphere within the resolution.
TEST(SolidBoundaryTessellatorTest, SphereMeshIsClosedOutwardAndOnTheSurface) {
    // 1. Arrange
    SimpleBody ball;
    ball.setGeometry(new Sphere(1.0));
    ball.setPosition(Vector3Dd(0.3, -0.2, 0.1));
    GeometryBounds region;
    ASSERT_TRUE(region.setFinite(Vector3Dd(-0.8, -1.3, -1.0), Vector3Dd(1.4, 0.9, 1.2)));
    SolidBoundaryTessellationReport report;
    int onSurface = 0;

    // Action
    TriangleMesh* mesh = SolidBoundaryTessellator::tessellate(ball, region, 32, report);

    // Assert
    ASSERT_NE(nullptr, mesh);
    EXPECT_TRUE(TessellationMeshCheck::isClosedAndOriented(*mesh));

    // Action
    const java::ArrayList<double>& normals = mesh->getVertexNormals();
    const long eulerCharacteristic = TessellationMeshCheck::eulerCharacteristic(*mesh);
    const double enclosedVolume = TessellationMeshCheck::enclosedVolume(*mesh);
    const double area = TessellationMeshCheck::area(*mesh);

    // Assert
    EXPECT_EQ(2, eulerCharacteristic);
    EXPECT_NEAR(4.0*M_PI/3.0, enclosedVolume, 0.03*4.0*M_PI/3.0);
    EXPECT_NEAR(4.0*M_PI, area, 0.05*4.0*M_PI);
    EXPECT_EQ(0, report.midpointCrossings);
    EXPECT_EQ(0, report.regionCrossings);
    EXPECT_EQ(0, report.pointClassifiedLines);
    EXPECT_EQ(report.triangles, mesh->getNumTriangles());
    EXPECT_EQ(report.boundaryVertices + report.cellVertices, mesh->getNumVertices());
    EXPECT_GT(report.boundaryVertices, 0.95*mesh->getNumVertices());

    // Action / Assert
    for (int v = 0; v < mesh->getNumVertices(); v++) {
        const Vector3Dd p = TessellationMeshCheck::vertex(*mesh, v).subtract(ball.getPosition());
        EXPECT_NEAR(1.0, p.length(), report.cellSize);
        if (std::fabs(p.length() - 1.0) < 1e-9) onSurface++;
        // Vertex normals are the sphere's outward normals.
        const Vector3Dd n(normals.get(v*3), normals.get(v*3 + 1), normals.get(v*3 + 2));
        EXPECT_GT(n.dotProduct(p.normalized()), 0.9);
    }

    // Assert
    EXPECT_EQ(report.boundaryVertices, onSurface);
    delete mesh;
}

// A CSG difference: the cavity is a second shell facing into it.
TEST(SolidBoundaryTessellatorTest, CsgDifferenceKeepsTheCavity) {
    // Action / Assert
    for (int e = 0; e < 2; e++) {
        CsgBody body(CsgOperation::DIFFERENCE, e == 0 ? CsgBodyEvaluator::ROTH : CsgBodyEvaluator::CROSSING_MEMBERSHIP);
        SimpleBody* outer = new SimpleBody();
        outer->setGeometry(new Box(2.0, 2.0, 2.0));
        SimpleBody* hole = new SimpleBody();
        hole->setGeometry(new Sphere(0.6));
        ASSERT_TRUE(body.addLeaf(0, outer));
        ASSERT_TRUE(body.addLeaf(0, hole));
        GeometryBounds region;
        ASSERT_TRUE(region.setFinite(Vector3Dd(-1.23, -1.23, -1.23), Vector3Dd(1.23, 1.23, 1.23)));
        SolidBoundaryTessellationReport report;
        TriangleMesh* mesh = SolidBoundaryTessellator::tessellate(body, region, 24, report);
        ASSERT_NE(nullptr, mesh);
        EXPECT_TRUE(TessellationMeshCheck::isClosedAndOriented(*mesh)) << e;
        // Two spheres' worth of Euler characteristic: the box shell and the cavity.
        EXPECT_EQ(4, TessellationMeshCheck::eulerCharacteristic(*mesh)) << e;
        const double expected = 8.0 - 4.0*M_PI*0.216/3.0;
        EXPECT_NEAR(expected, TessellationMeshCheck::enclosedVolume(*mesh), 0.04*expected) << e;
        EXPECT_EQ(0, report.regionCrossings) << e;
        EXPECT_GT(report.exactCrossings, 0) << e;
        delete mesh;
    }
}

// A blob of two merged components is one closed shell.
TEST(SolidBoundaryTessellatorTest, MergedBlobIsOneShell) {
    // 1. Arrange
    BlobSolid* blob = new BlobSolid(0.6, false);
    blob->addComponent(BlobComponent(Vector3Dd(-0.8, 0, 0), 1.5, 1.0));
    blob->addComponent(BlobComponent(Vector3Dd(0.8, 0, 0), 1.5, 1.0));
    SimpleBody body;
    body.setGeometry(blob);
    GeometryBounds region;
    body.getSolidWorldBounds(region);
    ASSERT_EQ(GeometryBounds::Kind::Finite, region.getKind());
    SolidBoundaryTessellationReport report;

    // Action
    TriangleMesh* mesh = SolidBoundaryTessellator::tessellate(body, region.inflated(0.1), 40, report);

    // Assert
    ASSERT_NE(nullptr, mesh);
    EXPECT_TRUE(TessellationMeshCheck::isClosedAndOriented(*mesh));

    // Action
    const long eulerCharacteristic = TessellationMeshCheck::eulerCharacteristic(*mesh);
    const double enclosedVolume = TessellationMeshCheck::enclosedVolume(*mesh);

    // Assert
    EXPECT_EQ(2, eulerCharacteristic);
    EXPECT_GT(enclosedVolume, 0);
    EXPECT_EQ(0, report.regionCrossings);

    // Action / Assert
    for (int v = 0; v < mesh->getNumVertices(); v++) {
        const Vector3Dd p = TessellationMeshCheck::vertex(*mesh, v);
        // Every vertex is within a cell of the threshold surface.
        EXPECT_LT(std::fabs(blob->evaluateField(p)), 1.0) << v;
    }
    delete mesh;
}

// A solid larger than the region is closed by the region's sides.
TEST(SolidBoundaryTessellatorTest, RegionClosesASolidThatLeavesIt) {
    // 1. Arrange
    SimpleBody ball;
    ball.setGeometry(new Sphere(3.0));
    GeometryBounds region;
    ASSERT_TRUE(region.setFinite(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1)));
    SolidBoundaryTessellationReport report;

    // Action
    TriangleMesh* mesh = SolidBoundaryTessellator::tessellate(ball, region, 8, report);

    // Assert
    ASSERT_NE(nullptr, mesh);
    EXPECT_TRUE(TessellationMeshCheck::isClosedAndOriented(*mesh));

    // Action
    const double enclosedVolume = TessellationMeshCheck::enclosedVolume(*mesh);

    // Assert
    EXPECT_NEAR(8.0, enclosedVolume, 1e-9);
    EXPECT_GT(report.regionCrossings, 0);
    EXPECT_EQ(0, report.exactCrossings);
    delete mesh;
}

TEST(SolidBoundaryTessellatorTest, InvalidRequestsAndEmptyResults) {
    // 1. Arrange
    SimpleBody ball;
    ball.setGeometry(new Sphere(1.0));
    SolidBoundaryTessellationReport report;
    GeometryBounds empty;
    GeometryBounds unbounded;
    unbounded.setUnbounded();
    GeometryBounds around;
    ASSERT_TRUE(around.setFinite(Vector3Dd(-1, -1, -1), Vector3Dd(1, 1, 1)));
    GeometryBounds away;
    ASSERT_TRUE(away.setFinite(Vector3Dd(5, 5, 5), Vector3Dd(6, 6, 6)));

    // Action
    TriangleMesh* ofEmptyRegion = SolidBoundaryTessellator::tessellate(ball, empty, 8, report);
    TriangleMesh* ofUnboundedRegion = SolidBoundaryTessellator::tessellate(ball, unbounded, 8, report);
    TriangleMesh* withoutResolution = SolidBoundaryTessellator::tessellate(ball, around, 0, report);
    TriangleMesh* beyondResolution = SolidBoundaryTessellator::tessellate(ball, around,
        SolidBoundaryTessellator::MAXIMUM_RESOLUTION + 1, report);
    // A region away from the solid gives an empty mesh.
    TriangleMesh* mesh = SolidBoundaryTessellator::tessellate(ball, away, 8, report);

    // Assert
    EXPECT_EQ(nullptr, ofEmptyRegion);
    EXPECT_EQ(nullptr, ofUnboundedRegion);
    EXPECT_EQ(nullptr, withoutResolution);
    EXPECT_EQ(nullptr, beyondResolution);
    ASSERT_NE(nullptr, mesh);
    EXPECT_EQ(0, mesh->getNumTriangles());
    delete mesh;
}
