#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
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
Degree actually built for each request (degree, family); the product rules keep their own degree
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated) {
    const int expectedDegree[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 3, 5, 7};
    const int expectedNodes[] = {1, 3, 4, 6, 7, 10, 12, 16, 17, 4, 9, 16};
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(rule.getDegree(), expectedDegree[d]) << "request " << d;
        EXPECT_EQ(rule.getNumberOfNodes(), expectedNodes[d]) << "request " << d;
        EXPECT_NE(rule.getDescription(), nullptr);
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
            // 2. Action
            const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_SQUARE, degree);

            // 3. Assert
            EXPECT_LT(error, EXACT) << rule.getDescription() << ", monomials of degree " << degree;
        }
    }
}

// The tabulated degree is the largest one: the rules are not exact one degree above
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 2. Action
        const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_SQUARE, rule.getDegree() + 1);

        // 3. Assert
        EXPECT_GT(error, EXACT) << rule.getDescription();
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);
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
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15) << rule.getDescription();
    }
}

/**
Hashes of the nodes and weights of every rule, taken from the static
implementation before the immutable redesign (RenderPark, 2026)
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_nodesHashed_then_matchPreRedesignTables) {
    const unsigned long long expected[] = {
        0xdd9f5935a257f119uLL, 0xfdc9ce2fdfa2762cuLL, 0xa8cabe26fe85d1e5uLL, 0x6a26f805bc970767uLL,
        0x6a19c81e120d25ccuLL, 0xa4a96b7b0b8955d2uLL, 0x915bc3990283f0b9uLL, 0xf291cbb3a18fcb66uLL,
        0xeba6e0cd1eb16b1fuLL, 0x7bafe6aed0111c61uLL, 0x10e47efd3f1be33duLL, 0x2ceb291ee548cb3duLL
    };
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(CubatureRuleTestSupport::hashOf(rule), expected[d]) << rule.getDescription();
    }
}

// The product Gauss rules are the tensor products of the 1D Gauss-Legendre rules [GAUS1815]
TEST(QuadrilateralCubatureRuleTest, given_productDegrees_when_constructed_then_squaredNumberOfNodes) {
    // 1. Arrange and 2. Action
    const QuadrilateralCubatureRule rule3(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule rule5(CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule rule7(CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT);

    // 3. Assert
    EXPECT_EQ(rule3.getNumberOfNodes(), 2 * 2);
    EXPECT_EQ(rule5.getNumberOfNodes(), 3 * 3);
    EXPECT_EQ(rule7.getNumberOfNodes(), 4 * 4);
}

// Gauss product rules exist for odd degrees 3, 5 and 7 only
TEST(QuadrilateralCubatureRuleTest, given_gaussProductOfOtherDegree_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureDegree degrees[] = {
        CubatureDegree::DEGREE_1, CubatureDegree::DEGREE_2, CubatureDegree::DEGREE_4, CubatureDegree::DEGREE_6,
        CubatureDegree::DEGREE_8, CubatureDegree::DEGREE_9
    };

    // 2. Action and 3. Assert
    for ( CubatureDegree degree : degrees ) {
        EXPECT_THROW(QuadrilateralCubatureRule(degree, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
    }
}

namespace {

/**
The 8 symmetries of the square (dihedral group D4) about its center
(1/2, 1/2), on the centered coordinates (x, y) = (u - 1/2, v - 1/2)
*/
enum SquareSymmetry {
    IDENTITY,          // (x, y)
    U_REFLECTION,      // (-x, y): u -> 1 - u
    V_REFLECTION,      // (x, -y): v -> 1 - v
    HALF_TURN,         // (-x, -y)
    DIAGONAL,          // (y, x)
    QUARTER_TURN,      // (-y, x)
    THREE_QUARTER_TURN, // (y, -x)
    ANTI_DIAGONAL      // (-y, -x)
};

const int NUMBER_OF_SQUARE_SYMMETRIES = 8;

bool
invariantUnderSquareSymmetry(const CubatureRule &rule, SquareSymmetry symmetry) {
    for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
        const double x = rule.getU(k) - 0.5;
        const double y = rule.getV(k) - 0.5;
        const double image[NUMBER_OF_SQUARE_SYMMETRIES][2] = {
            {x, y}, {-x, y}, {x, -y}, {-x, -y}, {y, x}, {-y, x}, {y, -x}, {-y, -x}
        };
        if ( !CubatureRuleTestSupport::hasNode(rule, image[symmetry][0] + 0.5, image[symmetry][1] + 0.5, 0.0,
                                               rule.getWeight(k)) ) {
            return false;
        }
    }
    return true;
}

}

/**
Symmetry group of each rule, as tabulated: the product rules and the rules of
degree 1, 3 and 7 have the full group D4; degree 2 (3 nodes at 120 degrees)
only the reflection v -> 1 - v; the rules of [WISS1986] (degree 4, 6, 8) only
u -> 1 - u; Radon's rule (degree 5) the group of the rectangle (both
reflections and the half turn); the rule of [MOLL1976] (degree 9) the
rotations only
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_squareSymmetriesApplied_then_invariantUnderItsSymmetryGroup) {
    const bool D4[NUMBER_OF_SQUARE_SYMMETRIES] = {true, true, true, true, true, true, true, true};
    const bool V_ONLY[NUMBER_OF_SQUARE_SYMMETRIES] = {true, false, true, false, false, false, false, false};
    const bool U_ONLY[NUMBER_OF_SQUARE_SYMMETRIES] = {true, true, false, false, false, false, false, false};
    const bool RECTANGLE[NUMBER_OF_SQUARE_SYMMETRIES] = {true, true, true, true, false, false, false, false};
    const bool ROTATIONS[NUMBER_OF_SQUARE_SYMMETRIES] = {true, false, false, true, false, true, true, false};
    const bool *expected[12] = {D4, V_ONLY, D4, U_ONLY, RECTANGLE, U_ONLY, D4, U_ONLY, ROTATIONS, D4, D4, D4};
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( int s = 0; s < NUMBER_OF_SQUARE_SYMMETRIES; s++ ) {
            // 2. Action
            const bool invariant = invariantUnderSquareSymmetry(rule, static_cast<SquareSymmetry>(s));

            // 3. Assert
            EXPECT_EQ(invariant, expected[d][s]) << rule.getDescription() << ", symmetry " << s;
        }
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_weightsPositive) {
    for ( int d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            EXPECT_GT(rule.getWeight(k), 0.0) << rule.getDescription() << " node " << k;
        }
    }
}

/**
The Gauss product rule of degree 2n - 1 is the tensor product of the n-node
1D Gauss-Legendre rule [GAUS1815] with itself: n^2 nodes (x_i, x_j) with
weights w_i w_j, the 1D rule computed here from the Legendre polynomials
*/
TEST(QuadrilateralCubatureRuleTest, given_gaussProductDegrees_when_constructed_then_tensorProductOfGaussLegendreRule) {
    const CubatureDegree degrees[3] = {CubatureDegree::DEGREE_3, CubatureDegree::DEGREE_5, CubatureDegree::DEGREE_7};
    for ( CubatureDegree degree : degrees ) {
        // 1. Arrange
        const int n = (static_cast<int>(degree) + 1) / 2;
        double nodes[4];
        double weights[4];
        CubatureRuleTestSupport::gaussLegendre(n, nodes, weights);

        // 2. Action
        const QuadrilateralCubatureRule rule(degree, CubatureFamily::GAUSS_PRODUCT);

        // 3. Assert
        ASSERT_EQ(rule.getNumberOfNodes(), n * n);
        for ( int i = 0; i < n; i++ ) {
            for ( int j = 0; j < n; j++ ) {
                EXPECT_TRUE(CubatureRuleTestSupport::hasNode(rule, nodes[i], nodes[j], 0.0, weights[i] * weights[j]))
                    << rule.getDescription() << ", node " << i << "," << j;
            }
        }
    }
}

// The underlying int of CubatureDegree admits values outside DEGREE_1 .. DEGREE_9: no rule has them
TEST(QuadrilateralCubatureRuleTest, given_degreeOutsideEnumeration_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureDegree degrees[2] = {static_cast<CubatureDegree>(0), static_cast<CubatureDegree>(10)};

    // 2. Action and 3. Assert
    for ( CubatureDegree degree : degrees ) {
        EXPECT_THROW(QuadrilateralCubatureRule(degree, CubatureFamily::NON_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
        EXPECT_THROW(QuadrilateralCubatureRule(degree, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException)
            << "degree " << static_cast<int>(degree);
    }
}

// When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
TEST(QuadrilateralCubatureRuleTest, given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(false);
    const QuadrilateralCubatureRule degree1(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 2. Action
    const QuadrilateralCubatureRule product(CubatureDegree::DEGREE_2, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule outside(static_cast<CubatureDegree>(10), CubatureFamily::NON_PRODUCT);
    Logger::setWithFatalExceptions(true);

    // 3. Assert
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(product, degree1));
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(outside, degree1));
}
