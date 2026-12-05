#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Solids without real intersections ([MANT1988] table 15.1): containment and
overlap of their interiors, and the result of the operations between them.
*/
namespace {

typedef _PolyhedralBoundedSolidSetNonIntersectingClassifier Classifier;
typedef PolyhedralBoundedSolidModeler Modeler;

PolyhedralBoundedSolid* createBox(double size, double tx, double ty,
    double tz)
{
    return PolyhedralBoundedSolidTestFixtures::createBoxSolid(size, size,
        size, tx, ty, tz);
}

}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, ContainedBoxIsDetected) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(0.5, 0, 0, 0);
    PolyhedralBoundedSolid* b = createBox(2.0, 0, 0, 0);

    // Action
    const bool overlap = Classifier::interiorsOverlap(a, b);
    const bool aIsOutsideB = Classifier::hasBoundaryPointOutside(a, b);
    const bool bIsOutsideA = Classifier::hasBoundaryPointOutside(b, a);
    PolyhedralBoundedSolid* result = Modeler::setOp(a, b, Modeler::UNION);

    // Assert
    EXPECT_TRUE(overlap);
    EXPECT_FALSE(aIsOutsideB);
    EXPECT_TRUE(bIsOutsideA);
    EXPECT_EQ(6, result->getPolygonsList().size());
    EXPECT_EQ(8, result->getVerticesList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(
        result));
    delete result;
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, SubtractingInnerBoxMakesTwoShells) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(2.0, 0, 0, 0);
    PolyhedralBoundedSolid* b = createBox(0.5, 0.1, 0.2, 0.3);

    // Action
    PolyhedralBoundedSolid* result = Modeler::setOp(a, b, Modeler::SUBTRACT);

    // Assert
    EXPECT_EQ(12, result->getPolygonsList().size());
    EXPECT_EQ(16, result->getVerticesList().size());
    delete result;
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, FaceTouchingBoxesDoNotOverlap) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(1.0, 0, 0, 0);
    PolyhedralBoundedSolid* b = createBox(1.0, 1, 0, 0);

    // Action
    const bool overlap = Classifier::interiorsOverlap(a, b);

    // Assert
    EXPECT_FALSE(overlap);
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, CrossingBoxesOverlap) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(1.0, 0, 0, 0);
    PolyhedralBoundedSolid* b = createBox(1.0, 0.5, 0.4, 0.3);

    // Action
    const bool overlap = Classifier::interiorsOverlap(a, b);

    // Assert
    EXPECT_TRUE(overlap);
    delete a;
    delete b;
}
