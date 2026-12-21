#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "java/io/ByteArrayInputStream.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/stl/StlWriter.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/io/geometry/stl/StlWriterTest.java`.
*/
namespace {

const double EPSILON = 1.0e-5;

struct Facet {
    Vector3Dd normal;
    Vector3Dd vertex0;
    Vector3Dd vertex1;
    Vector3Dd vertex2;
    int attributeByteCount;
};

struct ParsedStl {
    std::string header;
    long triangleCount;
    std::vector<Facet> facets;
};

Vector3Dd readVector(java::ByteArrayInputStream& input)
{
    double x = FilePersistenceElement::readFloatLE(input);
    double y = FilePersistenceElement::readFloatLE(input);
    double z = FilePersistenceElement::readFloatLE(input);
    return Vector3Dd(x, y, z);
}

ParsedStl parseBinaryStl(const java::ByteArrayOutputStream& output)
{
    java::ByteArrayInputStream input(output.toByteArray(), output.size());
    unsigned char headerBytes[80];
    FilePersistenceElement::readBytes(input, headerBytes, 80);
    ParsedStl stl;
    stl.header = std::string((const char*)headerBytes, 80);
    stl.triangleCount = FilePersistenceElement::readLongLE(input);

    long i;
    for ( i = 0; i < stl.triangleCount; i++ ) {
        Facet facet;
        facet.normal = readVector(input);
        facet.vertex0 = readVector(input);
        facet.vertex1 = readVector(input);
        facet.vertex2 = readVector(input);
        facet.attributeByteCount = FilePersistenceElement::readSignedShortLE(input);
        stl.facets.push_back(facet);
    }
    return stl;
}

void expectVectorClose(const Vector3Dd& actual, const Vector3Dd& expected,
                       double epsilon)
{
    EXPECT_NEAR(actual.x(), expected.x(), epsilon);
    EXPECT_NEAR(actual.y(), expected.y(), epsilon);
    EXPECT_NEAR(actual.z(), expected.z(), epsilon);
}

/// Java `Float.floatToIntBits`
int32_t floatToIntBits(double value)
{
    float f = (float)value;
    int32_t bits;
    std::memcpy(&bits, &f, sizeof(bits));
    return bits;
}

std::string asFloatKey(const Vector3Dd& vector)
{
    return std::to_string(floatToIntBits(vector.x())) + ","
        + std::to_string(floatToIntBits(vector.y())) + ","
        + std::to_string(floatToIntBits(vector.z()));
}

std::string edgeKey(const Vector3Dd& a, const Vector3Dd& b)
{
    std::string aKey = asFloatKey(a);
    std::string bKey = asFloatKey(b);
    if ( aKey.compare(bKey) <= 0 ) {
        return aKey + "|" + bKey;
    }
    return bKey + "|" + aKey;
}

int countBoundaryEdges(const ParsedStl& stl)
{
    std::map<std::string, int> edgeCounts;
    size_t i;
    for ( i = 0; i < stl.facets.size(); i++ ) {
        const Facet& facet = stl.facets[i];
        edgeCounts[edgeKey(facet.vertex0, facet.vertex1)]++;
        edgeCounts[edgeKey(facet.vertex1, facet.vertex2)]++;
        edgeCounts[edgeKey(facet.vertex2, facet.vertex0)]++;
    }

    int boundaryEdges = 0;
    std::map<std::string, int>::const_iterator it;
    for ( it = edgeCounts.begin(); it != edgeCounts.end(); ++it ) {
        if ( it->second == 1 ) {
            boundaryEdges++;
        }
    }
    return boundaryEdges;
}

/// Java `assertThatThrownBy(...).isInstanceOf(C).hasMessageContaining(...)`
template <typename E>
void expectExportRejected(PolyhedralBoundedSolid* solid,
                          java::ByteArrayOutputStream* output,
                          double scaleFactor,
                          const char* text1,
                          const char* text2 = 0)
{
    try {
        StlWriter::exportSolid(solid, output, scaleFactor);
        ADD_FAILURE() << "the export was not rejected";
    }
    catch ( const E& e ) {
        EXPECT_TRUE(e.getMessage().contains(text1)) << e.getMessage().c_str();
        if ( text2 != 0 ) {
            EXPECT_TRUE(e.getMessage().contains(text2)) << e.getMessage().c_str();
        }
    }
}

PolyhedralBoundedSolid* createUnitBox()
{
    return PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 1.0,
        0.0, 0.0, 0.0);
}

} // namespace

TEST(StlWriterTest, given_boxSolid_when_exporting_then_writesBinaryStlWithTwelveFacets)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    java::ByteArrayOutputStream output;

    // Action
    StlWriter::exportSolid(solid, &output);

    // Assert
    EXPECT_EQ(output.size(), 84 + 12 * 50);

    ParsedStl stl = parseBinaryStl(output);
    EXPECT_EQ(stl.triangleCount, 12);
    ASSERT_EQ(stl.facets.size(), 12u);
    EXPECT_NE(stl.header.find("Vitral"), std::string::npos);

    size_t i;
    for ( i = 0; i < stl.facets.size(); i++ ) {
        const Facet& facet = stl.facets[i];
        EXPECT_EQ(facet.attributeByteCount, 0);
        EXPECT_NEAR(facet.normal.length(), 1.0, 1.0e-4);

        Vector3Dd cross = facet.vertex1.subtract(facet.vertex0)
            .crossProduct(facet.vertex2.subtract(facet.vertex0));
        EXPECT_GT(cross.length(), 0.0);
        EXPECT_GT(cross.normalized().dotProduct(facet.normal), 0.999);
    }
    delete solid;
}

TEST(StlWriterTest, given_sameSolid_when_exportingWithScaleFactor_then_verticesScaleAndNormalsStayEqual)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    java::ByteArrayOutputStream unscaledOutput;
    java::ByteArrayOutputStream scaledOutput;

    // Action
    StlWriter::exportSolid(solid, &unscaledOutput, 1.0);
    StlWriter::exportSolid(solid, &scaledOutput, 1000.0);

    // Assert
    ParsedStl unscaled = parseBinaryStl(unscaledOutput);
    ParsedStl scaled = parseBinaryStl(scaledOutput);

    EXPECT_EQ(scaled.triangleCount, unscaled.triangleCount);
    size_t i;
    for ( i = 0; i < unscaled.facets.size(); i++ ) {
        const Facet& a = unscaled.facets[i];
        const Facet& b = scaled.facets[i];
        expectVectorClose(b.normal, a.normal, EPSILON);
        expectVectorClose(b.vertex0, a.vertex0.multiply(1000.0), 1.0e-3);
        expectVectorClose(b.vertex1, a.vertex1.multiply(1000.0), 1.0e-3);
        expectVectorClose(b.vertex2, a.vertex2.multiply(1000.0), 1.0e-3);
    }
    delete solid;
}

TEST(StlWriterTest, given_rotatedSolid_when_exporting_then_preservesOriginalVertexPositionsAndClosedEdges)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    Matrix4x4d rotation;
    rotation = rotation.eulerAnglesRotation(0.37, 0.41, 0.19);
    PolyhedralBoundedSolidModeler::applyTransformation(solid, rotation);
    ASSERT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false));

    java::ByteArrayOutputStream output;

    // Action
    StlWriter::exportSolid(solid, &output);

    // Assert
    ParsedStl stl = parseBinaryStl(output);
    std::set<std::string> expectedVertices;
    int i;
    for ( i = 0; i < solid->getVerticesList().size(); i++ ) {
        expectedVertices.insert(asFloatKey(solid->getVerticesList().get(i)->position));
    }

    size_t j;
    for ( j = 0; j < stl.facets.size(); j++ ) {
        const Facet& facet = stl.facets[j];
        EXPECT_EQ(expectedVertices.count(asFloatKey(facet.vertex0)), 1u);
        EXPECT_EQ(expectedVertices.count(asFloatKey(facet.vertex1)), 1u);
        EXPECT_EQ(expectedVertices.count(asFloatKey(facet.vertex2)), 1u);
    }
    EXPECT_EQ(countBoundaryEdges(stl), 0);
    delete solid;
}

TEST(StlWriterTest, given_boxWithThroughHole_when_exporting_then_triangulatesFacesWithHolesAndStaysClosed)
{
    // 1. Arrange
    // The top and bottom faces have an inner loop, the square of the hole
    PolyhedralBoundedSolid* box =
        PolyhedralBoundedSolidTestFixtures::createBoxSolid(2.0, 2.0, 2.0,
            0.0, 0.0, 0.0);
    PolyhedralBoundedSolid* hole =
        PolyhedralBoundedSolidTestFixtures::createBoxSolid(1.0, 1.0, 3.0,
            0.0, 0.0, 0.0);
    int subtract = PolyhedralBoundedSolidModeler::SUBTRACT;
    PolyhedralBoundedSolid* solid =
        PolyhedralBoundedSolidModeler::setOp(box, hole, subtract);
    java::ByteArrayOutputStream output;

    // Action
    StlWriter::exportSolid(solid, &output);

    // Assert
    // 8 triangles on each face with a hole, 2 on each of the 8 walls
    ParsedStl stl = parseBinaryStl(output);
    EXPECT_EQ(stl.triangleCount, 32);
    EXPECT_EQ(countBoundaryEdges(stl), 0);
    size_t i;
    for ( i = 0; i < stl.facets.size(); i++ ) {
        const Facet& facet = stl.facets[i];
        Vector3Dd cross = facet.vertex1.subtract(facet.vertex0)
            .crossProduct(facet.vertex2.subtract(facet.vertex0));
        EXPECT_GT(cross.normalized().dotProduct(facet.normal), 0.999);
        Vector3Dd center = facet.vertex0.add(facet.vertex1)
            .add(facet.vertex2).multiply(1.0 / 3.0);
        bool insideHole = std::fabs(center.x()) < 0.5 - EPSILON &&
            std::fabs(center.y()) < 0.5 - EPSILON;
        EXPECT_FALSE(insideHole) << "facet " << i << " covers the hole";
    }
    delete solid;
    delete box;
    delete hole;
}

TEST(StlWriterTest, given_invalidScaleFactor_when_exporting_then_rejectsArgument)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalArgumentException>(solid, &output, 0.0,
        "scaleFactor");
    delete solid;
}

TEST(StlWriterTest, given_nullSolidOrStream_when_exporting_then_rejectsArgument)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalArgumentException>(0, &output, 1.0,
        "solid");
    expectExportRejected<java::IllegalArgumentException>(solid, 0, 1.0,
        "outputStream");
    delete solid;
}

TEST(StlWriterTest, given_scaleFactorBeyondTheFloatRange_when_exporting_then_rejectsWithoutWriting)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalStateException>(solid, &output, 1.0e300,
        "32-bit float");
    EXPECT_EQ(output.size(), 0);
    delete solid;
}

TEST(StlWriterTest, given_solidWithCollapsedEdge_when_exporting_then_reportsDegenerateEdge)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(0);
    _PolyhedralBoundedSolidVertex* start = edge->rightHalf->startingVertex;
    _PolyhedralBoundedSolidVertex* end = edge->leftHalf->startingVertex;
    end->position = start->position;
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalStateException>(solid, &output, 1.0,
        "edge", "degenerate");
    delete solid;
}

TEST(StlWriterTest, given_solidWithNonPlanarFace_when_exporting_then_reportsFaceCoplanarityFailure)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidHalfEdge* halfEdge =
        face->boundariesList.get(0)->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidVertex* vertex = halfEdge->startingVertex;
    vertex->position = vertex->position.withZ(vertex->position.z() + 0.25);
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalStateException>(solid, &output, 1.0,
        "not coplanar");
    delete solid;
}

TEST(StlWriterTest, given_faceWithTwoLoopsOnTheSameBoundary_when_exporting_then_reportsInvalidLoops)
{
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createUnitBox();
    _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(0);
    _PolyhedralBoundedSolidLoop* copy = new _PolyhedralBoundedSolidLoop(face);
    copy->boundaryStartHalfEdge = face->boundariesList.get(0)->boundaryStartHalfEdge;
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalStateException>(solid, &output, 1.0,
        "invalid face loop geometry");
    EXPECT_EQ(output.size(), 0);
    delete solid;
}

TEST(StlWriterTest, given_solidThatIsNotClosed_when_exporting_then_reportsNonManifoldSolid)
{
    // 1. Arrange
    // A face is removed, and an edge loses one of its half edges
    PolyhedralBoundedSolid* withoutFace = createUnitBox();
    int last = withoutFace->getPolygonsList().size() - 1;
    _PolyhedralBoundedSolidFace* removed = withoutFace->getPolygonsList().get(last);
    withoutFace->getPolygonsList().remove(last);
    PolyhedralBoundedSolid* withoutHalfEdge = createUnitBox();
    withoutHalfEdge->getEdgesList().get(0)->leftHalf = 0;
    java::ByteArrayOutputStream output;

    // Action / Assert
    expectExportRejected<java::IllegalStateException>(withoutFace, &output, 1.0,
        "validateIntermediate");
    expectExportRejected<java::IllegalStateException>(withoutHalfEdge, &output,
        1.0, "validateIntermediate");
    EXPECT_EQ(output.size(), 0);
    delete withoutFace;
    delete removed;
    delete withoutHalfEdge;
}
