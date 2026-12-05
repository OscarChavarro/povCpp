#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

/*
C++ counterpart of Java's `SetOpConnectNoLooseInvariantTest`. Each case builds its own
operands and releases them with the result.
*/

namespace {

typedef PolyhedralBoundedSolidModeler Modeler;

void releaseAll(java::ArrayList<PolyhedralBoundedSolid*>& pair,
    PolyhedralBoundedSolid* result)
{
    delete result;
    delete pair.get(0);
    delete pair.get(1);
}

//-------------------------------------------------------------------------
// SetOpConnectNoLooseInvariantTest
//
// Acceptance test for the setopconnect contract from [MANT1988] 15.7,
// Program 15.14: when it ends, every end of a null edge has been joined and
// none is "loose". This invariant is the contract of the connect phase: it
// allows setopfinish to use sonfa and sonfb as they are.
struct ConnectCase
{
    const char* pairName;
    const char* opName;
    int operation;
};

/** Test name shown by gtest and ctest (instead of the raw bytes). */
void PrintTo(const ConnectCase& v, std::ostream* os)
{
    *os << v.pairName << " " << v.opName;
}

const ConnectCase BASELINE_CASES[] = {
    { "MANT1988_15_1", "UNION", PolyhedralBoundedSolidModeler::UNION },
    { "STACKED_BLOCKS", "UNION", PolyhedralBoundedSolidModeler::UNION },
    { "STACKED_BLOCKS", "INTERSECTION",
        PolyhedralBoundedSolidModeler::INTERSECTION },
    { "STACKED_BLOCKS", "SUBTRACT", PolyhedralBoundedSolidModeler::SUBTRACT },
    { "MANT1988_15_1", "INTERSECTION",
        PolyhedralBoundedSolidModeler::INTERSECTION },
    { "MANT1988_15_1", "SUBTRACT", PolyhedralBoundedSolidModeler::SUBTRACT }
};

java::ArrayList<PolyhedralBoundedSolid*> connectPair(const char* name)
{
    if ( java::String(name).equals("STACKED_BLOCKS") ) {
        return CsgSampleCorpusFixtures::createPair(STACKED_BLOCKS);
    }
    return SimpleTestGeometryLibrary::createTestObjectPairMANT1988_15_1();
}

class SetOpConnectNoLooseInvariantTest :
    public ::testing::TestWithParam<ConnectCase>
{
};

}

TEST_P(SetOpConnectNoLooseInvariantTest, BaselinePairSetopRunsConnectLeavesNoLooseEndpoints) {
    // 1. Arrange
    const ConnectCase& row = GetParam();
    java::ArrayList<PolyhedralBoundedSolid*> pair = connectPair(row.pairName);

    // Action
    PolyhedralBoundedSolid* result = Modeler::setOp(pair.get(0), pair.get(1), row.operation,
        false);
    int loose = _PolyhedralBoundedSolidSetNullEdgesConnector
        ::getLastLooseEndCount();

    // Assert
    EXPECT_EQ(0, loose) << "[" << row.pairName << " + " << row.opName
        << "] loose ends after Connect must be 0 per [MANT1988] Program "
        << "15.14";

    releaseAll(pair, result);
}

INSTANTIATE_TEST_SUITE_P(Baseline, SetOpConnectNoLooseInvariantTest,
    ::testing::ValuesIn(BASELINE_CASES),
    [](const ::testing::TestParamInfo<ConnectCase>& info) {
        return std::string(info.param.pairName) + "_" + info.param.opName;
    });
