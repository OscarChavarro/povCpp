#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

/*
C++ counterpart of Java's `SetOpFinishInvariantsTest`. Each case builds its own
operands and releases them with the result.
*/

namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidTestFixtures Fixtures;

void releaseAll(java::ArrayList<PolyhedralBoundedSolid*>& pair,
    PolyhedralBoundedSolid* result)
{
    delete result;
    delete pair.get(0);
    delete pair.get(1);
}

//-------------------------------------------------------------------------
// SetOpFinishInvariantsTest
//
// Regression guard for the Finisher invariants:
// - 9.1: sanitizePairedFaces pairs null faces by the index connect gave
//   them. The old fallback to list order is gone: an unpaired set of null
//   faces throws SolidOperationFailedException, so the baseline fixtures
//   must finish without it.
// - 9.2: triangulateNonPlanarFaces must not triangulate any face in the
//   baseline fixtures that already pass validation. A non-zero count
//   indicates the loopGlue produced a non-planar face, which is a signal
//   for 9 follow-up work.
// Traceability: plan-csg-boolean-fix-stage2.md 9.1 and 9.2.
struct FinishFixture
{
    const char* label;
    int pair;
    int operation;
};

/** Test name shown by gtest and ctest (instead of the raw bytes). */
void PrintTo(const FinishFixture& v, std::ostream* os)
{
    *os << v.label;
}

java::ArrayList<PolyhedralBoundedSolid*> finishPair(int pair)
{
    if ( pair == 0 ) {
        return Fixtures::createMant1986_2Pair();
    }
    if ( pair == 1 ) {
        return Fixtures::createMant1988_15_2Pair(0);
    }
    return Fixtures::createMant1988_6_13Pair();
}

const FinishFixture BASELINE_FIXTURES[] = {
    { "MANT1986_2 UNION", 0, PolyhedralBoundedSolidModeler::UNION },
    { "MANT1986_2 INTERSECTION", 0,
        PolyhedralBoundedSolidModeler::INTERSECTION },
    { "MANT1986_2 SUBTRACT", 0, PolyhedralBoundedSolidModeler::SUBTRACT },
    { "MANT1988_15_2 UNION", 1, PolyhedralBoundedSolidModeler::UNION },
    { "MANT1988_6_13 SUBTRACT", 2, PolyhedralBoundedSolidModeler::SUBTRACT }
};

std::string fixtureName(const ::testing::TestParamInfo<FinishFixture>& info)
{
    std::string name;
    for ( const char* c = info.param.label; *c != '\0'; c++ ) {
        name += std::isalnum((unsigned char)*c) ? *c : '_';
    }
    return name;
}

class SetOpFinishInvariantsTest :
    public ::testing::TestWithParam<FinishFixture>
{
};

}

TEST_P(SetOpFinishInvariantsTest, BaselineFixtureSetopRunsNullFacesArePairedByIndex) {
    // 1. Arrange
    const FinishFixture& row = GetParam();
    java::ArrayList<PolyhedralBoundedSolid*> pair = finishPair(row.pair);
    PolyhedralBoundedSolid* result = nullptr;

    // Action / Assert
    EXPECT_NO_THROW(result = Modeler::setOp(pair.get(0), pair.get(1), row.operation, false,
        true, false))
        << "[" << row.label << "] finish must pair every null face by index";

    releaseAll(pair, result);
}

TEST_P(SetOpFinishInvariantsTest, BaselineFixtureSetopRunsNoNonPlanarFaceTriangulated) {
    // 1. Arrange
    const FinishFixture& row = GetParam();
    java::ArrayList<PolyhedralBoundedSolid*> pair = finishPair(row.pair);

    // Action
    PolyhedralBoundedSolid* result = Modeler::setOp(pair.get(0), pair.get(1), row.operation,
        false, true, false);

    // Assert
    EXPECT_EQ(0, _PolyhedralBoundedSolidSetFinisher
        ::getLastTriangulatedFaceCount())
        << "[" << row.label << "] triangulateNonPlanarFaces must split 0 "
        << "faces in clean baseline";

    releaseAll(pair, result);
}

INSTANTIATE_TEST_SUITE_P(Baseline, SetOpFinishInvariantsTest,
    ::testing::ValuesIn(BASELINE_FIXTURES), fixtureName);
