#include <cmath>
#include <gtest/gtest.h>
#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidOperationException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Set operations on solids made of cells of one grid (`CellSolid`). Every
face, edge and vertex of one solid can lie on those of the other one, alone
or at the same time, which are the cases of [MANT1988] Sec. 15.5 and 15.6
with sectors on the surface of the other solid. Each operation must give the
exact volume, or be rejected when its result is not a manifold.
C++ counterpart of Java's `BooleanCellSolidsTest`.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidVolumeOracle Oracle;

const int OPERATIONS[3] = {
    PolyhedralBoundedSolidModeler::UNION,
    PolyhedralBoundedSolidModeler::INTERSECTION,
    PolyhedralBoundedSolidModeler::SUBTRACT
};

/** Volume of the result; the solids are released, also after a failure. */
double operate(const CellSolid& a, const Matrix4x4d& motionA,
    const CellSolid& b, const Matrix4x4d& motionB, int op)
{
    PolyhedralBoundedSolid* solidA = a.toSolid(motionA);
    PolyhedralBoundedSolid* solidB = b.toSolid(motionB);
    PolyhedralBoundedSolid* result = nullptr;

    try {
        result = Modeler::setOp(solidA, solidB, op);
    }
    catch ( ... ) {
        delete solidA;
        delete solidB;
        throw;
    }
    double volume = Modeler::isEmptyResult(result) ? 0.0 :
        Oracle::solidVolume(result);
    delete result;
    delete solidA;
    delete solidB;
    return volume;
}

/** The empty text when the operation did what it must. */
java::String problem(const CellSolid& a, const CellSolid& b, int op,
    const Matrix4x4d& motion)
{
    CellSolid expected = a.combine(b, op);

    try {
        double volume = operate(a, motion, b, motion, op);
        return std::fabs(volume - expected.volume()) < 1.0e-9 ?
            java::String("") : "volume " + java::String::valueOf(volume) +
            " instead of " + java::String::valueOf(expected.volume());
    }
    catch ( const NonManifoldBooleanResultException& e ) {
        return expected.isManifold() ?
            java::String("rejected: ") + e.getMessage() : java::String("");
    }
    catch ( const java::RuntimeException& e ) {
        return java::String("failed: ") + e.getMessage();
    }
}

void expectNoProblemInRandomCases(int seed, int count,
    const Matrix4x4d& motion)
{
    // 1. Arrange
    CellSolidCases cases(seed);
    int tried = 0;

    for ( int i = 0; i < count; i++ ) {
        CellSolid a = cases.solid();
        CellSolid b = cases.solid();
        if ( a.volume() == 0 || b.volume() == 0 || !a.isManifold() ||
             !b.isManifold() ) {
            continue;
        }
        for ( int op : OPERATIONS ) {
            // Action
            java::String text = problem(a, b, op, motion);
            tried++;

            // Assert
            EXPECT_STREQ("", text.c_str())
                << "case " << i << " operation " << op;
        }
    }
    EXPECT_GT(tried, 2 * count);
}

void expectNoProblemInBothOrders(const CellSolid& a, const CellSolid& b)
{
    // 1. Arrange
    Matrix4x4d identity;

    for ( int op : OPERATIONS ) {
        // Action
        java::String direct = problem(a, b, op, identity);
        java::String swapped = problem(b, a, op, identity);

        // Assert
        EXPECT_STREQ("", direct.c_str()) << "operation " << op;
        EXPECT_STREQ("", swapped.c_str()) << "operation " << op;
    }
}

}

TEST(BooleanCellSolidsTest, RandomCellSolidsOperatedVolumesAreExact) {
    expectNoProblemInRandomCases(1, 400, Matrix4x4d());
}

TEST(BooleanCellSolidsTest, TurnedRandomCellSolidsOperatedVolumesAreExact) {
    expectNoProblemInRandomCases(2, 400,
        Oracle::rotation(0.7, 1.0, 2.0, -0.5));
}

// Pairs that the kernel failed with, before the exact neighborhoods

TEST(BooleanCellSolidsTest, SmallBoxInACornerOfAFlatOne) {
    expectNoProblemInBothOrders(CellSolid::ofBox(0, 0, 0, 1, 1, 1),
        CellSolid::ofBox(0, 0, 0, 2, 2, 1));
}

TEST(BooleanCellSolidsTest, SmallBoxOverTheMiddleOfASide) {
    expectNoProblemInBothOrders(CellSolid::ofBox(1, 1, 0, 2, 2, 1),
        CellSolid::ofBox(0, 0, 0, 3, 3, 1));
}

TEST(BooleanCellSolidsTest, DifferenceThatLeavesOneOfTwoBoxes) {
    expectNoProblemInBothOrders(
        CellSolid::ofBox(2, 1, 1, 3, 2, 2).withBox(0, 2, 2, 1, 3, 3),
        CellSolid::ofBox(2, 1, 0, 3, 2, 3));
}

TEST(BooleanCellSolidsTest, EdgeContactInsideTheUnion) {
    expectNoProblemInBothOrders(CellSolid::ofBox(0, 0, 1, 1, 2, 2),
        CellSolid::ofBox(1, 1, 0, 2, 2, 2).withBox(0, 0, 1, 1, 2, 2));
}

TEST(BooleanCellSolidsTest, StepAgainstACube) {
    expectNoProblemInBothOrders(
        CellSolid::ofBox(0, 1, 0, 2, 2, 2).withBox(1, 0, 0, 2, 1, 1),
        CellSolid::ofBox(0, 0, 1, 1, 1, 2));
}

TEST(BooleanCellSolidsTest, TwoStepsThatFit) {
    expectNoProblemInBothOrders(
        CellSolid::ofBox(1, 1, 0, 2, 2, 2).withBox(0, 0, 0, 2, 1, 1),
        CellSolid::ofBox(0, 1, 1, 2, 2, 2));
}

/*
The upper side has a column and a pit that touch at a corner, so its
boundary passes twice through that vertex. The strict validation used to
reject such a solid.
*/
TEST(BooleanCellSolidsTest, FaceWithAVertexTwiceInItsBoundaryResultIsStrict) {
    // 1. Arrange
    Matrix4x4d identity;
    PolyhedralBoundedSolid* block =
        CellSolid::ofBox(0, 0, 0, 4, 4, 2).toSolid(identity);
    PolyhedralBoundedSolid* column =
        CellSolid::ofBox(1, 2, 2, 2, 3, 3).toSolid(identity);
    PolyhedralBoundedSolid* pit =
        CellSolid::ofBox(2, 1, 1, 3, 2, 2).toSolid(identity);

    // Action
    PolyhedralBoundedSolid* withColumn = Modeler::setOp(block, column,
        Modeler::UNION);
    PolyhedralBoundedSolid* result = Modeler::setOp(withColumn, pit,
        Modeler::SUBTRACT);

    // Assert
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(
        result));
    EXPECT_NEAR(32.0, Oracle::solidVolume(result), 1.0e-12);
    delete result;
    delete withColumn;
    delete pit;
    delete column;
    delete block;
}

TEST(BooleanCellSolidsTest, TurnedByTinyAnglesOperatedNoVolumeIsWrong) {
    // 1. Arrange
    CellSolidCases cases(3);
    int answered = 0;
    int failed = 0;

    for ( int i = 0; i < 400; i++ ) {
        CellSolid a = cases.solid();
        CellSolid b = cases.solid();
        double angle = std::pow(10.0, -3 - i % 6);
        if ( a.volume() == 0 || b.volume() == 0 || !a.isManifold() ||
             !b.isManifold() ) {
            continue;
        }
        for ( int op : OPERATIONS ) {
            CellSolid expected = a.combine(b, op);
            try {
                // Action
                double volume = operate(a, Matrix4x4d(), b,
                    Oracle::rotation(angle, 1.0, 1.0, 1.0), op);
                answered++;

                // Assert
                // Area of the solids times the largest displacement
                EXPECT_LE(std::fabs(volume - expected.volume()),
                    100.0 * 7.0 * angle + 0.02)
                    << "case " << i << " operation " << op;
            }
            catch ( const NonManifoldBooleanResultException& ) {
                // The turn can leave two parts in contact at an edge
                answered++;
            }
            catch ( const PolyhedralBoundedSolidOperationException& ) {
                failed++;
            }
        }
    }
    EXPECT_LT(failed, answered / 20);
}
