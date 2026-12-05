#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/*
Regression coverage for the boolean preflight that resolves operands without
real intersections ([MANT1988] table 15.1). Expected values match the Java
port (see the cross-port oracle of the boolean pipeline port plan).
*/
namespace {

typedef _PolyhedralBoundedSolidSetNonIntersectingClassifier Classifier;

PolyhedralBoundedSolid* createBox(double size, const Vector3Dd& offset)
{
    Box box(size, size, size);
    PolyhedralBoundedSolid* solid = box.exportToPolyhedralBoundedSolid();
    for ( long int i = 0; i < solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* v = solid->getVerticesList().get(i);
        v->position = v->position.add(offset);
    }
    return solid;
}

}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, ContainedBoxIsDetected) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(0.5, Vector3Dd(0, 0, 0));
    PolyhedralBoundedSolid* b = createBox(2.0, Vector3Dd(0, 0, 0));
    Classifier::_PreflightCache cache = Classifier::newPreflightCache(a, b);
    // A in B: the union is B
    PolyhedralBoundedSolid* result = new PolyhedralBoundedSolid();

    // Action
    const int aInB = cache.aInB();

    // Assert
    EXPECT_EQ(Geometry::INSIDE, aInB);

    // Action
    const int bInA = cache.bInA();

    // Assert
    EXPECT_EQ(Geometry::OUTSIDE, bInA);

    // Action
    const bool containmentOnlyResult = Classifier::runContainmentOnlyPreflightCase(a, b, cache);

    // Assert
    EXPECT_TRUE(containmentOnlyResult);

    // Action
    const bool touchingOnlyResult = Classifier::runTouchingOnlyPreflightCase(a, b, cache);

    // Assert
    EXPECT_FALSE(touchingOnlyResult);

    // Action
    Classifier::runSetOpNoIntersectionCase(a, b, result, Classifier::UNION, cache);

    // Assert
    EXPECT_EQ(6, result->getPolygonsList().size());
    EXPECT_EQ(8, result->getVerticesList().size());

    // Action
    const bool intermediatelyValid =
        PolyhedralBoundedSolidValidationEngine::validateIntermediate(result);

    // Assert
    EXPECT_TRUE(intermediatelyValid);
    delete result;
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, SubtractingInnerBoxMakesTwoShells) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(2.0, Vector3Dd(0, 0, 0));
    PolyhedralBoundedSolid* b = createBox(0.5, Vector3Dd(0.1, 0.2, 0.3));
    PolyhedralBoundedSolid* result = new PolyhedralBoundedSolid();

    // Action
    Classifier::runSetOpNoIntersectionCase(a, b, result, Classifier::SUBTRACT);

    // Assert
    EXPECT_EQ(12, result->getPolygonsList().size());
    EXPECT_EQ(16, result->getVerticesList().size());
    EXPECT_EQ(12, result->getMaxFaceId());
    delete result;
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, FaceTouchingBoxesAreTouchingOnly) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(1.0, Vector3Dd(0, 0, 0));
    PolyhedralBoundedSolid* b = createBox(1.0, Vector3Dd(1, 0, 0));
    Classifier::_PreflightCache cache = Classifier::newPreflightCache(a, b);

    // Action
    const bool containmentOnlyResult = Classifier::runContainmentOnlyPreflightCase(a, b, cache);
    const bool touchingOnlyResult = Classifier::runTouchingOnlyPreflightCase(a, b, cache);

    // Assert
    EXPECT_FALSE(containmentOnlyResult);
    EXPECT_TRUE(touchingOnlyResult);
    delete a;
    delete b;
}

TEST(PolyhedralBoundedSolidSetNonIntersectingClassifierTest, OverlappingBoxesAreNotPreflighted) {
    // 1. Arrange
    PolyhedralBoundedSolid* a = createBox(1.0, Vector3Dd(0, 0, 0));
    PolyhedralBoundedSolid* b = createBox(1.0, Vector3Dd(0.5, 0.4, 0.3));
    PolyhedralBoundedSolid* result = new PolyhedralBoundedSolid();

    // Action
    Classifier::_PreflightCache cache = Classifier::newPreflightCache(a, b);

    // Assert
    EXPECT_TRUE(cache.hasInteriorOverlap());

    // Action
    const bool containmentOnlyResult = Classifier::runContainmentOnlyPreflightCase(a, b, cache);
    const bool touchingOnlyResult = Classifier::runTouchingOnlyPreflightCase(a, b, cache);

    // Assert
    EXPECT_FALSE(containmentOnlyResult);
    EXPECT_FALSE(touchingOnlyResult);
    delete result;
    delete a;
    delete b;
}
