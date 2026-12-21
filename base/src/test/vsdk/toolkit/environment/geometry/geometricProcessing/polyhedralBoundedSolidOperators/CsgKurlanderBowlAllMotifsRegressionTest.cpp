#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
C++ counterpart of Java's `CsgKurlanderBowlAllMotifsRegressionTest`. C++ ownership:
the operands of a set operation stay owned by the test, which releases them
after the operation.
*/

namespace {

typedef PolyhedralBoundedSolidModeler Modeler;

const double GEOMETRY_TOLERANCE = 1.0e-9;
const double TOP_MOUTH_TOLERANCE = 1.0e-7;
const int FIRST_MOON_MOTIF_INDEX = 20;
const int THIRD_MOON_MOTIF_INDEX = 22;

/** Runs `setOp` and releases the operands. */
PolyhedralBoundedSolid* setOpAndRelease(java::ArrayList<PolyhedralBoundedSolid*>& operands,
    int op, bool maximizeResultFaces)
{
    PolyhedralBoundedSolid* result = Modeler::setOp(operands.get(0), operands.get(1),
        op, false, maximizeResultFaces);
    delete operands.get(0);
    delete operands.get(1);
    operands.clear();
    return result;
}

double maxZ(PolyhedralBoundedSolid* solid)
{
    double* minMax = solid->getMinMax();
    double value = minMax[5];
    delete[] minMax;
    return value;
}

void expectVectorClose(const Vector3Dd& actual, const Vector3Dd& expected)
{
    EXPECT_NEAR(expected.x(), actual.x(), GEOMETRY_TOLERANCE);
    EXPECT_NEAR(expected.y(), actual.y(), GEOMETRY_TOLERANCE);
    EXPECT_NEAR(expected.z(), actual.z(), GEOMETRY_TOLERANCE);
}

bool loopStaysOnZ(_PolyhedralBoundedSolidLoop* loop, double z)
{
    _PolyhedralBoundedSolidHalfEdge* halfEdge = loop->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidHalfEdge* start = halfEdge;

    do {
        if ( std::fabs(halfEdge->startingVertex->position.z() - z) >
             TOP_MOUTH_TOLERANCE ) {
            return false;
        }
        halfEdge = halfEdge->next();
    } while ( halfEdge != start );
    return true;
}

bool isTopFace(_PolyhedralBoundedSolidFace* face, double topZ)
{
    if ( face == 0 || face->boundariesList.size() < 1 ) {
        return false;
    }
    for ( long i = 0; i < face->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        if ( loop == 0 || loop->boundaryStartHalfEdge == 0 ||
             !loopStaysOnZ(loop, topZ) ) {
            return false;
        }
    }
    return true;
}

double findExtremeRadius(_PolyhedralBoundedSolidFace* face, bool minimum)
{
    double radius = minimum ? java::Double::POSITIVE_INFINITY :
        -java::Double::POSITIVE_INFINITY;

    for ( long i = 0; i < face->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        _PolyhedralBoundedSolidHalfEdge* halfEdge = loop->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* start = halfEdge;

        do {
            double currentRadius = std::hypot(
                halfEdge->startingVertex->position.x(),
                halfEdge->startingVertex->position.y());
            radius = minimum ? std::fmin(radius, currentRadius) :
                std::fmax(radius, currentRadius);
            halfEdge = halfEdge->next();
        } while ( halfEdge != start );
    }
    return radius;
}

int countHalfEdges(_PolyhedralBoundedSolidFace* face)
{
    int count = 0;
    for ( long i = 0; i < face->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        if ( loop != 0 ) {
            count += (int)loop->halfEdgesList.size();
        }
    }
    return count;
}

double findReferenceTopInnerMouthRadius(PolyhedralBoundedSolid* referenceBowl,
    double topZ)
{
    double innerRadius = java::Double::POSITIVE_INFINITY;

    for ( long i = 0; i < referenceBowl->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = referenceBowl->getPolygonsList().get(i);
        if ( isTopFace(face, topZ) && face->boundariesList.size() > 1 ) {
            innerRadius = std::fmin(innerRadius, findExtremeRadius(face, true));
        }
    }
    if ( std::isinf(innerRadius) ) {
        throw java::RuntimeException(
            "Expected reference bowl to expose an open top annulus");
    }
    return innerRadius;
}

bool isTopMouthCapFace(_PolyhedralBoundedSolidFace* face, double topZ,
    double innerMouthRadius)
{
    return isTopFace(face, topZ) &&
           face->boundariesList.size() == 1 &&
           countHalfEdges(face) >= 3 &&
           findExtremeRadius(face, false) <= innerMouthRadius +
               TOP_MOUTH_TOLERANCE;
}

int countTopMouthCapFaces(PolyhedralBoundedSolid* result, double topZ,
    double innerMouthRadius)
{
    int count = 0;
    for ( long i = 0; i < result->getPolygonsList().size(); i++ ) {
        if ( isTopMouthCapFace(result->getPolygonsList().get(i), topZ,
                 innerMouthRadius) ) {
            count++;
        }
    }
    return count;
}

bool hasSameBounds(const double* actual, const double* expected)
{
    for ( int i = 0; i < 6; i++ ) {
        if ( std::fabs(actual[i] - expected[i]) > GEOMETRY_TOLERANCE ) {
            return false;
        }
    }
    return true;
}

void expectNonEmptyAndIntermediateValid(PolyhedralBoundedSolid* result)
{
    ASSERT_NE((PolyhedralBoundedSolid*)0, result);
    EXPECT_GT(result->getPolygonsList().size(), 0);
    EXPECT_GT(result->getEdgesList().size(), 0);
    EXPECT_GT(result->getVerticesList().size(), 0);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(result, false));
}

}

//= CsgKurlanderBowlAllMotifsRegressionTest ===========================
TEST(CsgKurlanderBowlAllMotifsRegressionTest, BowlMinusFirstMoonStaysNonEmptyAndKeepsMouthOpen) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(FIRST_MOON_MOTIF_INDEX);
    double topZ = maxZ(operands.get(0));
    double innerMouthRadius = findReferenceTopInnerMouthRadius(operands.get(0), topZ);

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, true);

    // Assert
    expectNonEmptyAndIntermediateValid(result);

    // Action
    const int topMouthCapFaceCount = countTopMouthCapFaces(result, topZ, innerMouthRadius);

    // Assert
    EXPECT_EQ(0, topMouthCapFaceCount)
        << "Subtracting the moon must keep the bowl mouth open; "
           "no planar cap should be created over the inner top rim";
    delete result;
}

TEST(CsgKurlanderBowlAllMotifsRegressionTest, BowlMinusThirdMoonModifiesTheBowl) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(THIRD_MOON_MOTIF_INDEX);
    long originalFaces = operands.get(0)->getPolygonsList().size();
    long originalEdges = operands.get(0)->getEdgesList().size();
    long originalVertices = operands.get(0)->getVerticesList().size();
    double* originalBounds = operands.get(0)->getMinMax();

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, true);

    // Assert
    expectNonEmptyAndIntermediateValid(result);
    double* resultBounds = result->getMinMax();
    bool sameShape = result->getPolygonsList().size() == originalFaces &&
        result->getEdgesList().size() == originalEdges &&
        result->getVerticesList().size() == originalVertices &&
        hasSameBounds(resultBounds, originalBounds);
    EXPECT_FALSE(sameShape)
        << "Subtracting the third moon must actually modify the bowl; "
           "returning the unmodified operand A hides the failed cut";
    delete[] resultBounds;
    delete[] originalBounds;
    delete result;
}

TEST(CsgKurlanderBowlAllMotifsRegressionTest, ShellMinusFirstMoonStaysValid) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createShellAndFirstMoonOperands();

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, false);

    // Assert
    expectNonEmptyAndIntermediateValid(result);
    delete result;
}

TEST(CsgKurlanderBowlAllMotifsRegressionTest, FirstStarPlacementKeepsTopTipUprightAgainstZ) {
    // Action
    Matrix4x4d placement =
        CsgKurlanderBowlFixture::createStarPlacementTransformation(9.0, -90.0);
    Vector3Dd origin = placement.multiply(Vector3Dd());
    Vector3Dd extrusionAxis = placement.multiply(
        Vector3Dd(0.0, 0.0, 0.55)).subtract(origin);
    Vector3Dd topTip = placement.multiply(
        Vector3Dd(0.0, -0.2, 0.0)).subtract(origin);

    // Assert
    expectVectorClose(origin, Vector3Dd(0.0, -0.6, 0.9));
    expectVectorClose(extrusionAxis, Vector3Dd(0.0, -0.55, 0.0));
    expectVectorClose(topTip, Vector3Dd(0.0, 0.0, 0.2));
}

TEST(CsgKurlanderBowlAllMotifsRegressionTest, FirstMoonOperandIsRolledAndInsetIntoBowl) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(FIRST_MOON_MOTIF_INDEX);
    PolyhedralBoundedSolid* moon = operands.get(1);
    Matrix4x4d placement =
        CsgKurlanderBowlFixture::createMoonPlacementTransformation(4.0, -90.0);
    Vector3Dd origin = placement.multiply(Vector3Dd());
    Vector3Dd cylinderAxis = placement.multiply(
        Vector3Dd(0.0, 0.0, 0.5)).subtract(origin);
    Vector3Dd crescentOffset = placement.multiply(
        Vector3Dd(0.11, 0.0, 0.06)).subtract(origin);

    // Action
    double* minMax = moon->getMinMax();

    // Assert
    EXPECT_GT(moon->getVerticesList().size(), 0);
    EXPECT_NEAR(-1.04, minMax[1], GEOMETRY_TOLERANCE);
    EXPECT_NEAR(-0.49, minMax[4], GEOMETRY_TOLERANCE);
    expectVectorClose(origin, Vector3Dd(0.0, -0.49, 0.4));
    expectVectorClose(cylinderAxis, Vector3Dd(0.0, -0.5, 0.0));
    expectVectorClose(crescentOffset, Vector3Dd(0.11, -0.06, 0.0));
    delete[] minMax;
    delete operands.get(0);
    delete operands.get(1);
}
