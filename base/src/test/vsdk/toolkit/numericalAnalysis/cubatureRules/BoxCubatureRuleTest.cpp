#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/BoxCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRuleTestSupport.h"

namespace {

// Relative error below which a monomial counts as integrated exactly
const double EXACT = 1.0e-12;

}

TEST(BoxCubatureRuleTest, given_supportedDegrees_when_constructed_then_degreeAndNodesAsTabulated) {
    // 1. Arrange and 2. Action
    const BoxCubatureRule cornersAndCenter(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);
    const BoxCubatureRule product(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT);

    // 3. Assert
    EXPECT_EQ(cornersAndCenter.getDegree(), 1);
    EXPECT_EQ(cornersAndCenter.getNumberOfNodes(), 9);
    EXPECT_EQ(product.getDegree(), 3);
    EXPECT_EQ(product.getNumberOfNodes(), 8);
}

TEST(BoxCubatureRuleTest, given_supportedDegrees_when_monomialsIntegrated_then_exactUpToDegreeOnly) {
    const BoxCubatureRule rules[] = {
        BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT),
        BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT)
    };
    for ( const BoxCubatureRule &rule : rules ) {
        // 1. Arrange

        // 2. Action and 3. Assert
        for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
            EXPECT_LT(CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_BOX, degree), EXACT)
                << rule.getDescription() << ", monomials of degree " << degree;
        }
        EXPECT_GT(CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_BOX, rule.getDegree() + 1), EXACT)
            << rule.getDescription();
    }
}

TEST(BoxCubatureRuleTest, given_supportedDegrees_when_constructed_then_nodesInsideUnitBoxAndWeightsSumToOne) {
    const BoxCubatureRule rules[] = {
        BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT),
        BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT)
    };
    for ( const BoxCubatureRule &rule : rules ) {
        // 1. Arrange
        double sum = 0.0;

        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            // 2. Action
            sum += rule.getWeight(k);

            // 3. Assert
            EXPECT_GE(rule.getU(k), 0.0);
            EXPECT_GE(rule.getV(k), 0.0);
            EXPECT_GE(rule.getT(k), 0.0);
            EXPECT_LE(rule.getU(k), 1.0);
            EXPECT_LE(rule.getV(k), 1.0);
            EXPECT_LE(rule.getT(k), 1.0);
            EXPECT_GT(rule.getWeight(k), 0.0);
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15) << rule.getDescription();
    }
}

// Hash of the degree 1 rule from the static implementation before its immutable redesign (RenderPark, 2026)
TEST(BoxCubatureRuleTest, given_degree1_when_nodesHashed_then_matchPreRedesignTable) {
    // 1. Arrange and 2. Action
    const BoxCubatureRule rule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 3. Assert
    EXPECT_EQ(CubatureRuleTestSupport::hashOf(rule), 0xffc4693e9589ebc4uLL);
}

TEST(BoxCubatureRuleTest, given_unsupportedDegree_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);

    // 2. Action and 3. Assert
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_2, CubatureFamily::NON_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_9, CubatureFamily::NON_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException);
    EXPECT_THROW(BoxCubatureRule(CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT), VSDKFatalException);
}

/**
Every (degree, family) pair: only (1, NON_PRODUCT) and (3, GAUSS_PRODUCT)
build a rule, any other pair is a fatal error
*/
TEST(BoxCubatureRuleTest, given_everyDegreeAndFamily_when_constructed_then_onlyTwoRulesExist) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(true);
    const CubatureFamily families[2] = {CubatureFamily::NON_PRODUCT, CubatureFamily::GAUSS_PRODUCT};

    for ( CubatureFamily family : families ) {
        for ( int degree = 0; degree <= 10; degree++ ) {
            const bool supported = (family == CubatureFamily::NON_PRODUCT && degree == 1) ||
                                   (family == CubatureFamily::GAUSS_PRODUCT && degree == 3);

            // 2. Action and 3. Assert
            if ( supported ) {
                const BoxCubatureRule rule(static_cast<CubatureDegree>(degree), family);
                EXPECT_EQ(rule.getDegree(), degree);
            } else {
                EXPECT_THROW(BoxCubatureRule(static_cast<CubatureDegree>(degree), family), VSDKFatalException)
                    << "degree " << degree << " family " << static_cast<int>(family);
            }
        }
    }
}

/**
Both rules are invariant under the 48 symmetries of the cube about its
center: the 6 permutations of the axes combined with the 8 reflections
*/
TEST(BoxCubatureRuleTest, given_supportedDegrees_when_cubeSymmetriesApplied_then_ruleInvariant) {
    const BoxCubatureRule rules[] = {
        BoxCubatureRule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT),
        BoxCubatureRule(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT)
    };
    const int permutations[6][3] = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {1, 0, 2}, {0, 2, 1}, {2, 1, 0}};
    for ( const BoxCubatureRule &rule : rules ) {
        for ( const int *permutation : permutations ) {
            for ( int reflection = 0; reflection < 8; reflection++ ) {
                // 1. Arrange
                bool invariant = true;

                // 2. Action
                for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
                    const double centered[3] = {rule.getU(k) - 0.5, rule.getV(k) - 0.5, rule.getT(k) - 0.5};
                    double image[3];
                    for ( int axis = 0; axis < 3; axis++ ) {
                        const double sign = (reflection >> axis) & 1 ? -1.0 : 1.0;
                        image[axis] = sign * centered[permutation[axis]] + 0.5;
                    }
                    invariant = invariant &&
                                CubatureRuleTestSupport::hasNode(rule, image[0], image[1], image[2], rule.getWeight(k));
                }

                // 3. Assert
                EXPECT_TRUE(invariant) << rule.getDescription() << ", reflection " << reflection;
            }
        }
    }
}

// [BEKA1996]: the 8 corners of the box and its center, weight 1/9 each
TEST(BoxCubatureRuleTest, given_degree1_when_constructed_then_cornersAndCenterOfUnitBox) {
    // 1. Arrange and 2. Action
    const BoxCubatureRule rule(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 3. Assert
    ASSERT_EQ(rule.getNumberOfNodes(), 9);
    for ( int corner = 0; corner < 8; corner++ ) {
        EXPECT_TRUE(CubatureRuleTestSupport::hasNode(rule, corner & 1, (corner >> 1) & 1, (corner >> 2) & 1, 1.0 / 9.0))
            << "corner " << corner;
    }
    EXPECT_TRUE(CubatureRuleTestSupport::hasNode(rule, 0.5, 0.5, 0.5, 1.0 / 9.0));
}

// The degree 3 rule is the cube of the 2-node 1D Gauss-Legendre rule [GAUS1815]
TEST(BoxCubatureRuleTest, given_degree3Product_when_constructed_then_tensorProductOfGaussLegendreRule) {
    // 1. Arrange
    double nodes[2];
    double weights[2];
    CubatureRuleTestSupport::gaussLegendre(2, nodes, weights);

    // 2. Action
    const BoxCubatureRule rule(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT);

    // 3. Assert
    ASSERT_EQ(rule.getNumberOfNodes(), 8);
    for ( int i = 0; i < 2; i++ ) {
        for ( int j = 0; j < 2; j++ ) {
            for ( int k = 0; k < 2; k++ ) {
                EXPECT_TRUE(CubatureRuleTestSupport::hasNode(rule, nodes[i], nodes[j], nodes[k],
                                                             weights[i] * weights[j] * weights[k]))
                    << "node " << i << "," << j << "," << k;
            }
        }
    }
}

// When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
TEST(BoxCubatureRuleTest, given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule) {
    // 1. Arrange
    Logger::setWithSystemExit(false);
    Logger::setWithFatalExceptions(false);
    const BoxCubatureRule degree1(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 2. Action
    const BoxCubatureRule unsupported(CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT);
    Logger::setWithFatalExceptions(true);

    // 3. Assert
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(unsupported, degree1));
}
