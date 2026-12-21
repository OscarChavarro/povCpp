#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRuleTestSupport.h"

namespace {

// The twelve rules requested by RenderPark: the non-product rules of degree
// 1 to 9, then the Gauss product rules of degree 3, 5 and 7
struct RuleRequest {
    CubatureDegree degree;
    CubatureFamily family;
};

const RuleRequest ALL_REQUESTS[] = {
    {CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_2, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_4, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_6, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_7, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_9, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT},
    {CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT},
    {CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT}
};
// Relative error below which a monomial counts as integrated exactly
const double EXACT = 1.0e-12;

}

/**
Degree actually built for each request (degree, family): there is no triangle
rule of degree 6 (it gives the degree 7 rule) and no product rule over the
triangle (Gauss product of degree 3, 5, 7 gives the non-product rule of degree
5, 7, 9)
*/
TEST(TriangleCubatureRuleTest, given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated) {
    const int expectedDegree[] = {1, 2, 3, 4, 5, 7, 7, 8, 9, 5, 7, 9};
    const int expectedNodes[] = {1, 3, 4, 6, 7, 12, 12, 16, 19, 7, 12, 19};
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(rule.getDegree(), expectedDegree[d]) << "request " << d;
        EXPECT_EQ(rule.getNumberOfNodes(), expectedNodes[d]) << "request " << d;
        EXPECT_NE(rule.getDescription(), nullptr);
    }
}

TEST(TriangleCubatureRuleTest, given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
            // 2. Action
            const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::STANDARD_TRIANGLE, degree);

            // 3. Assert
            EXPECT_LT(error, EXACT) << rule.getDescription() << ", monomials of degree " << degree;
        }
    }
}

// The tabulated degree is the largest one: the rules are not exact one degree above
TEST(TriangleCubatureRuleTest, given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 2. Action
        const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::STANDARD_TRIANGLE, rule.getDegree() + 1);

        // 3. Assert
        EXPECT_GT(error, EXACT) << rule.getDescription();
    }
}

TEST(TriangleCubatureRuleTest, given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);
        double sum = 0.0;

        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            // 2. Action
            sum += rule.getWeight(k);

            // 3. Assert
            EXPECT_GE(rule.getU(k), 0.0) << rule.getDescription() << " node " << k;
            EXPECT_GE(rule.getV(k), 0.0) << rule.getDescription() << " node " << k;
            EXPECT_LE(rule.getU(k), 1.0) << rule.getDescription() << " node " << k;
            EXPECT_LE(rule.getV(k), 1.0) << rule.getDescription() << " node " << k;
            EXPECT_EQ(rule.getT(k), 0.0) << rule.getDescription() << " node " << k;
            EXPECT_LE(rule.getU(k) + rule.getV(k), 1.0 + 1.0e-15) << rule.getDescription() << " node " << k;
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15) << rule.getDescription();
    }
}

/**
Hashes of the nodes and weights of every rule, taken from the static
implementation before the immutable redesign (RenderPark, 2026)
*/
TEST(TriangleCubatureRuleTest, given_everyDegree_when_nodesHashed_then_matchPreRedesignTables) {
    const unsigned long long expected[] = {
        0xb0cdfae86501e039uLL, 0xa68638a53d2b0940uLL, 0x7f42ff539eab1046uLL, 0xf5ac89377327101fuLL,
        0xdcddb725cd04a490uLL, 0x53a7163ba7757c31uLL, 0x53a7163ba7757c31uLL, 0xe856d673bcca250buLL,
        0xa12f7b9da4f4106fuLL, 0xdcddb725cd04a490uLL, 0x53a7163ba7757c31uLL, 0xa12f7b9da4f4106fuLL
    };
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(CubatureRuleTestSupport::hashOf(rule), expected[d]) << rule.getDescription();
    }
}

// The degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight at the centroid
TEST(TriangleCubatureRuleTest, given_degree3_when_constructed_then_negativeCentroidWeight) {
    // 1. Arrange and 2. Action
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT);

    // 3. Assert
    ASSERT_EQ(rule.getNumberOfNodes(), 4);
    EXPECT_DOUBLE_EQ(rule.getU(0), 1.0 / 3.0);
    EXPECT_DOUBLE_EQ(rule.getV(0), 1.0 / 3.0);
    EXPECT_DOUBLE_EQ(rule.getWeight(0), -27.0 / 48.0);
}

// No product rules over the triangle: only degrees 3, 5 and 7 have a fallback
TEST(TriangleCubatureRuleTest, given_gaussProductWithoutFallback_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureDegree degrees[] = {
        CubatureDegree::DEGREE_1, CubatureDegree::DEGREE_2, CubatureDegree::DEGREE_4, CubatureDegree::DEGREE_6,
        CubatureDegree::DEGREE_8, CubatureDegree::DEGREE_9
    };

    // 2. Action and 3. Assert
    for ( CubatureDegree degree : degrees ) {
        EXPECT_THROW(TriangleCubatureRule(degree, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
    }
}

namespace {

/**
True when the rule is invariant under the permutation of the barycentric
coordinates (u, v, 1 - u - v) of its nodes: the permuted node, with the
same weight, is a node of the rule
*/
bool
invariantUnderPermutation(const CubatureRule &rule, const int permutation[3]) {
    for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
        const double barycentric[3] = {rule.getU(k), rule.getV(k), 1.0 - rule.getU(k) - rule.getV(k)};
        if ( !CubatureRuleTestSupport::hasNode(rule, barycentric[permutation[0]], barycentric[permutation[1]], 0.0,
                                               rule.getWeight(k)) ) {
            return false;
        }
    }
    return true;
}

// The two rotations and the three reflections of the triangle, as permutations of the barycentric coordinates
const int ROTATIONS[2][3] = {{1, 2, 0}, {2, 0, 1}};
const int REFLECTIONS[3][3] = {{1, 0, 2}, {0, 2, 1}, {2, 1, 0}};

}

// Every rule is invariant under the rotations of the triangle (cyclic permutations of the barycentric coordinates)
TEST(TriangleCubatureRuleTest, given_everyDegree_when_barycentricCoordinatesRotated_then_ruleInvariant) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( const int *rotation : ROTATIONS ) {
            // 2. Action
            const bool invariant = invariantUnderPermutation(rule, rotation);

            // 3. Assert
            EXPECT_TRUE(invariant) << rule.getDescription();
        }
    }
}

/**
The rules of degree 1, 2, 3, 4, 5, 8 and 9 are fully symmetric: invariant
under the reflections of the triangle too (orbits of 1, 3 and 6 nodes)
*/
TEST(TriangleCubatureRuleTest, given_fullySymmetricRules_when_barycentricCoordinatesReflected_then_ruleInvariant) {
    const CubatureDegree degrees[] = {
        CubatureDegree::DEGREE_1, CubatureDegree::DEGREE_2, CubatureDegree::DEGREE_3, CubatureDegree::DEGREE_4,
        CubatureDegree::DEGREE_5, CubatureDegree::DEGREE_8, CubatureDegree::DEGREE_9
    };
    for ( CubatureDegree degree : degrees ) {
        // 1. Arrange
        const TriangleCubatureRule rule(degree, CubatureFamily::NON_PRODUCT);

        for ( const int *reflection : REFLECTIONS ) {
            // 2. Action
            const bool invariant = invariantUnderPermutation(rule, reflection);

            // 3. Assert
            EXPECT_TRUE(invariant) << rule.getDescription();
        }
    }
}

/**
The degree 7 rule of [GATE1988] has four orbits of 3 nodes under the
rotations only: no reflection of the triangle leaves it invariant
*/
TEST(TriangleCubatureRuleTest, given_degree7Rule_when_barycentricCoordinatesReflected_then_ruleNotInvariant) {
    // 1. Arrange
    const TriangleCubatureRule rule(CubatureDegree::DEGREE_7, CubatureFamily::NON_PRODUCT);

    for ( const int *reflection : REFLECTIONS ) {
        // 2. Action
        const bool invariant = invariantUnderPermutation(rule, reflection);

        // 3. Assert
        EXPECT_FALSE(invariant) << rule.getDescription();
    }
}

// Only the degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight
TEST(TriangleCubatureRuleTest, given_everyDegreeButThree_when_constructed_then_weightsPositive) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const TriangleCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);
        if ( rule.getDegree() == 3 ) {
            continue;
        }

        // 3. Assert
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            EXPECT_GT(rule.getWeight(k), 0.0) << rule.getDescription() << " node " << k;
        }
    }
}

// There is no degree 6 rule over the triangle: the degree 7 rule is built
TEST(TriangleCubatureRuleTest, given_degree6Request_when_constructed_then_sameNodesAsDegree7) {
    // 1. Arrange and 2. Action
    const TriangleCubatureRule degree6(CubatureDegree::DEGREE_6, CubatureFamily::NON_PRODUCT);
    const TriangleCubatureRule degree7(CubatureDegree::DEGREE_7, CubatureFamily::NON_PRODUCT);

    // 3. Assert
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(degree6, degree7));
}

// No product rule over the triangle: Gauss product of degree 3, 5, 7 gives the non-product rule of degree 5, 7, 9
TEST(TriangleCubatureRuleTest, given_gaussProductRequest_when_constructed_then_sameNodesAsNonProductOfDegreePlusTwo) {
    const CubatureDegree requested[3] = {CubatureDegree::DEGREE_3, CubatureDegree::DEGREE_5, CubatureDegree::DEGREE_7};
    const CubatureDegree built[3] = {CubatureDegree::DEGREE_5, CubatureDegree::DEGREE_7, CubatureDegree::DEGREE_9};
    for ( int r = 0; r < 3; r++ ) {
        // 1. Arrange and 2. Action
        const TriangleCubatureRule product(requested[r], CubatureFamily::GAUSS_PRODUCT);
        const TriangleCubatureRule nonProduct(built[r], CubatureFamily::NON_PRODUCT);

        // 3. Assert
        EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(product, nonProduct)) << "degree " << static_cast<int>(requested[r]);
    }
}

// The underlying int of CubatureDegree admits values outside DEGREE_1 .. DEGREE_9: no rule has them
TEST(TriangleCubatureRuleTest, given_degreeOutsideEnumeration_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureDegree degrees[2] = {static_cast<CubatureDegree>(0), static_cast<CubatureDegree>(10)};

    // 2. Action and 3. Assert
    for ( CubatureDegree degree : degrees ) {
        EXPECT_THROW(TriangleCubatureRule(degree, CubatureFamily::NON_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
        EXPECT_THROW(TriangleCubatureRule(degree, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
    }
}

// When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
TEST(TriangleCubatureRuleTest, given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(false);
    const TriangleCubatureRule degree1(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 2. Action
    const TriangleCubatureRule product(CubatureDegree::DEGREE_2, CubatureFamily::GAUSS_PRODUCT);
    const TriangleCubatureRule outside(static_cast<CubatureDegree>(10), CubatureFamily::NON_PRODUCT);
    Logger::setWithFatalExceptions(true);

    // 3. Assert
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(product, degree1));
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(outside, degree1));
}
