#include <gtest/gtest.h>
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

/*
The diagnostic trace of the set operations only reads the solids: an
operation gives the same result with and without it.
C++ counterpart of Java's `SetOperationTraceTest`.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidVolumeOracle Oracle;

const char* const PIPELINE = "vsdk.setop.tracePipelineSummary";

/** Turns the trace on and captures the output while it lives. */
class EnabledTrace
{
public:
    EnabledTrace()
    {
        java::System::setProperty(PIPELINE, "true");
        ::testing::internal::CaptureStdout();
        captured = false;
    }

    ~EnabledTrace()
    {
        if ( !captured ) {
            output();
        }
        java::System::setProperty(PIPELINE, "false");
    }

    std::string output()
    {
        captured = true;
        return ::testing::internal::GetCapturedStdout();
    }

private:
    bool captured;
};

void expectSameSolid(PolyhedralBoundedSolid* traced,
    PolyhedralBoundedSolid* silent)
{
    EXPECT_STREQ(silent->toString().c_str(), traced->toString().c_str());
    EXPECT_EQ(Oracle::solidVolume(silent), Oracle::solidVolume(traced));
}

class SetOperationTraceTest : public ::testing::TestWithParam<int>
{
};

class SetOperationTraceSamplesTest : public ::testing::TestWithParam<int>
{
};

}

TEST_P(SetOperationTraceTest, APairWithManyContactsTracedTheResultIsTheSame) {
    // 1. Arrange
    BooleanContactPairs::Pair pair = BooleanContactPairs::get(GetParam());
    PolyhedralBoundedSolid* solidA = pair.shapeA.toSolid();
    PolyhedralBoundedSolid* solidB = pair.shapeB.toSolid();
    PolyhedralBoundedSolid* silent = pair.apply(solidA, solidB);
    EnabledTrace trace;

    // Action
    PolyhedralBoundedSolid* traced = pair.apply(solidA, solidB);

    // Assert
    expectSameSolid(traced, silent);
    EXPECT_NE(std::string::npos,
        trace.output().find("[SetOpPipelineTrace] "));
    delete traced;
    delete silent;
    delete solidA;
    delete solidB;
}

INSTANTIATE_TEST_SUITE_P(Pairs, SetOperationTraceTest,
    ::testing::Range(0, (int)BooleanContactPairs::COUNT));

TEST_P(SetOperationTraceSamplesTest, ASampleOfTheBookTracedTheResultIsTheSame) {
    // 1. Arrange
    CsgSampleCorpus sample = CSG_SAMPLE_CORPUS_VALUES[GetParam()];
    if ( sample == CROSS_PAIR ) {
        // Its difference is not manifold, so it is rejected
        return;
    }
    java::ArrayList<PolyhedralBoundedSolid*> operands =
        CsgSampleCorpusFixtures::createPair(sample);
    PolyhedralBoundedSolid* silent = Modeler::setOp(operands.get(0),
        operands.get(1), Modeler::SUBTRACT);
    EnabledTrace trace;

    // Action
    PolyhedralBoundedSolid* traced = Modeler::setOp(operands.get(0),
        operands.get(1), Modeler::SUBTRACT);

    // Assert
    expectSameSolid(traced, silent);
    delete traced;
    delete silent;
    delete operands.get(0);
    delete operands.get(1);
}

INSTANTIATE_TEST_SUITE_P(Samples, SetOperationTraceSamplesTest,
    ::testing::Range(0, CSG_SAMPLE_CORPUS_COUNT));

TEST(SetOperationTraceMessageTest, OnlyTheEnabledTraceWrites) {
    // 1. Arrange
    _SetOperationTrace::tracePipelineSummary("silent");
    EnabledTrace trace;

    // Action
    _SetOperationTrace::tracePipelineSummary("stages");

    // Assert
    EXPECT_EQ("[SetOpPipelineTrace] stages\n", trace.output());
}
