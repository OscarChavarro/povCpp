#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
C++ counterpart of Java's `CsgKurlanderBowlFirstStarRegressionTest`. C++ ownership:
the operands of a set operation stay owned by the test, which releases them
after the operation.
*/

namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidNumericPolicy::ToleranceContext ToleranceContext;
const int STAR_VERTEX_COUNT = 10;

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

void expectNonEmptyAndIntermediateValid(PolyhedralBoundedSolid* result)
{
    ASSERT_NE((PolyhedralBoundedSolid*)0, result);
    EXPECT_GT(result->getPolygonsList().size(), 0);
    EXPECT_GT(result->getEdgesList().size(), 0);
    EXPECT_GT(result->getVerticesList().size(), 0);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(result));
}

//= First star helpers ==============================================
java::ArrayList<Vector3Dd> createStarPoints()
{
    java::ArrayList<Vector3Dd> points;
    double outerRadius = 2.0;
    double innerRadius = 0.77;
    double start = java::Math::toRadians(-90.0);

    for ( int i = 0; i < STAR_VERTEX_COUNT; i++ ) {
        double angle = start + i * M_PI / 5.0;
        double radius = (i % 2 == 0) ? outerRadius : innerRadius;
        points.add(Vector3Dd(radius * std::cos(angle),
            radius * std::sin(angle), 0.0));
    }
    return points;
}

PolyhedralBoundedSolid* createClosedDoubleWalkStarLamina()
{
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();
    java::ArrayList<Vector3Dd> starPoints = createStarPoints();
    int vertexId = 1;
    int i;

    PolyhedralBoundedSolidEulerOperators::mvfs(solid, starPoints.get(0), 1, 1);
    for ( i = 1; i < (int)starPoints.size(); i++ ) {
        vertexId++;
        PolyhedralBoundedSolidEulerOperators::smev(solid, 1, vertexId - 1,
            vertexId, starPoints.get(i));
    }
    for ( i = (int)starPoints.size() - 2; i >= 1; i-- ) {
        vertexId++;
        PolyhedralBoundedSolidEulerOperators::smev(solid, 1, vertexId - 1,
            vertexId, starPoints.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(solid, 1, vertexId, 1, 2);
    return solid;
}

double loopAreaMagnitude(_PolyhedralBoundedSolidLoop* loop)
{
    _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;
    _PolyhedralBoundedSolidHalfEdge* start = he;
    Vector3Dd normalAccumulator;

    do {
        Vector3Dd p = he->startingVertex->position;
        Vector3Dd q = he->next()->startingVertex->position;
        normalAccumulator = normalAccumulator.add(Vector3Dd(
            (p.y() - q.y()) * (p.z() + q.z()),
            (p.z() - q.z()) * (p.x() + q.x()),
            (p.x() - q.x()) * (p.y() + q.y())));
        he = he->next();
    } while ( he != start );
    return normalAccumulator.length();
}

bool hasPreviousMatchingPosition(_PolyhedralBoundedSolidLoop* loop,
    long currentIndex, _PolyhedralBoundedSolidHalfEdge* current,
    const ToleranceContext& numericContext)
{
    for ( long i = 0; i < currentIndex; i++ ) {
        _PolyhedralBoundedSolidHalfEdge* previous = loop->halfEdgesList.get(i);
        if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                 previous->startingVertex->position,
                 current->startingVertex->position, numericContext) ) {
            return true;
        }
    }
    return false;
}

int countUniqueLoopPositions(_PolyhedralBoundedSolidLoop* loop,
    const ToleranceContext& numericContext)
{
    int uniqueCount = 0;
    for ( long i = 0; i < loop->halfEdgesList.size(); i++ ) {
        if ( !hasPreviousMatchingPosition(loop, i, loop->halfEdgesList.get(i),
                 numericContext) ) {
            uniqueCount++;
        }
    }
    return uniqueCount;
}

bool isZeroAreaClosedStarDoubleWalkLoop(_PolyhedralBoundedSolidLoop* loop,
    const ToleranceContext& numericContext)
{
    if ( loop == 0 || loop->boundaryStartHalfEdge == 0 ||
         loop->halfEdgesList.size() < (STAR_VERTEX_COUNT - 1) * 2 ) {
        return false;
    }
    if ( loopAreaMagnitude(loop) > numericContext.bigEpsilon() ) {
        return false;
    }
    return countUniqueLoopPositions(loop, numericContext) <= STAR_VERTEX_COUNT;
}

int countZeroAreaClosedStarDoubleWalkLoops(PolyhedralBoundedSolid* solid,
    const ToleranceContext& numericContext)
{
    int count = 0;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            if ( isZeroAreaClosedStarDoubleWalkLoop(face->boundariesList.get(j),
                     numericContext) ) {
                count++;
            }
        }
    }
    return count;
}

}

//= CsgKurlanderBowlFirstStarRegressionTest ===========================
TEST(CsgKurlanderBowlFirstStarRegressionTest, SingleMotifSelectorPutsStarsBeforeMoonsAndWraps) {
    // 1. Arrange
    int starCount = CsgKurlanderBowlFixture::getSingleMotifStarCount();
    int moonCount = CsgKurlanderBowlFixture::getSingleMotifMoonCount();
    int motifCount = CsgKurlanderBowlFixture::getSingleMotifCount();

    // Action
    const int normalizedIndex1 = CsgKurlanderBowlFixture::normalizeSingleMotifIndex(0);
    const int normalizedIndex2 = CsgKurlanderBowlFixture::normalizeSingleMotifIndex(motifCount);
    const int normalizedIndex3 = CsgKurlanderBowlFixture::normalizeSingleMotifIndex(-1);
    const java::String description1 = CsgKurlanderBowlFixture::describeSingleMotif(0);
    const java::String description2 = CsgKurlanderBowlFixture::describeSingleMotif(starCount);

    // Assert
    EXPECT_EQ(20, starCount);
    EXPECT_EQ(20, moonCount);
    EXPECT_EQ(40, motifCount);
    EXPECT_EQ(0, normalizedIndex1);
    EXPECT_EQ(0, normalizedIndex2);
    EXPECT_EQ(motifCount - 1, normalizedIndex3);
    EXPECT_EQ(0, java::String(description1.c_str())
        .indexOf("STAR 1/20"));
    EXPECT_EQ(0, java::String(description2.c_str())
        .indexOf("MOON 1/20"));
}

TEST(CsgKurlanderBowlFirstStarRegressionTest, BowlMinusFirstStarStaysNonEmptyAndIntermediateValid) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(0);

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, true);

    // Assert
    expectNonEmptyAndIntermediateValid(result);
    delete result;
}

TEST(CsgKurlanderBowlFirstStarRegressionTest, BowlMinusFirstStarConnectClosesAllStarEdges) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands();

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, true);

    // Assert
    ASSERT_NE((PolyhedralBoundedSolid*)0, result);
    EXPECT_EQ(0, _PolyhedralBoundedSolidSetNullEdgesConnector::getLastLooseACount());
    EXPECT_EQ(0, _PolyhedralBoundedSolidSetNullEdgesConnector::getLastLooseBCount());
    delete result;
}

TEST(CsgKurlanderBowlFirstStarRegressionTest, BowlMinusFirstStarHasNoZeroAreaDoubleWalkLoop) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands();

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, true);
    ToleranceContext numericContext = PolyhedralBoundedSolidNumericPolicy::forSolid(result);
    const int degenerateLoopCount = countZeroAreaClosedStarDoubleWalkLoops(result, numericContext);

    // Assert
    EXPECT_EQ(0, degenerateLoopCount);
    delete result;
}

TEST(CsgKurlanderBowlFirstStarRegressionTest, BowlMinusFifthStarIsValidAndPairIndexMatchingSucceeds) {
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(4);

    // Action
    PolyhedralBoundedSolid* result = setOpAndRelease(operands,
        Modeler::SUBTRACT, true);

    // Assert
    ASSERT_NE((PolyhedralBoundedSolid*)0, result);
    EXPECT_GT(result->getPolygonsList().size(), 0);
    EXPECT_GT(result->getEdgesList().size(), 0);
    EXPECT_GT(result->getVerticesList().size(), 0);

    // Action
    // Section 9.1: pairIndex matching worked for the curved-surface case;
    // otherwise finish would have thrown SolidOperationFailedException.
    const bool intermediatelyValid =
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(result);

    // Assert
    EXPECT_TRUE(intermediatelyValid)
        << "result of bowl minus star 5 must pass intermediate validation";
    delete result;
}

TEST(CsgKurlanderBowlFirstStarRegressionTest, ClosedStarLoopWalkedForwardAndBackwardIsDetected) {
    // 1. Arrange
    PolyhedralBoundedSolid* solid = createClosedDoubleWalkStarLamina();
    ToleranceContext numericContext = PolyhedralBoundedSolidNumericPolicy::forSolid(solid);

    // Action
    const int degenerateLoopCount = countZeroAreaClosedStarDoubleWalkLoops(solid, numericContext);

    // Assert
    EXPECT_GT(degenerateLoopCount, 0);
    delete solid;
}
