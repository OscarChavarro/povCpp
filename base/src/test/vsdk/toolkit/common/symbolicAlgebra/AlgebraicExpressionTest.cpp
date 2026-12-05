#include <gtest/gtest.h>
#include "vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpression.h"
#include "vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpressionException.h"

// Value of the expression with x = 5
static double evaluate(const char *text) {
    AlgebraicExpression expression;
    expression.setExpression(text);
    expression.defineValue("x", 5.0);
    return expression.eval();
}

TEST(AlgebraicExpressionTest, OperatorsAssociateAsUsual) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate("8 - 3 - 2"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate("8/4/2"), 1.0);
    EXPECT_DOUBLE_EQ(evaluate("8/4*2"), 4.0);
    EXPECT_DOUBLE_EQ(evaluate("10 - 4 + 3"), 9.0);
    EXPECT_DOUBLE_EQ(evaluate("20 - 2*3 - 4"), 10.0);
    EXPECT_DOUBLE_EQ(evaluate("2 + 3*4"), 14.0);
    EXPECT_DOUBLE_EQ(evaluate("2^3^2"), 512.0);
    EXPECT_DOUBLE_EQ(evaluate("(2^3)^2"), 64.0);
}

TEST(AlgebraicExpressionTest, MinusIsAnOperatorNextToItsOperands) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate("5-2"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate("5-2-1"), 2.0);
    EXPECT_DOUBLE_EQ(evaluate("2*-3"), -6.0);
    EXPECT_DOUBLE_EQ(evaluate("-2^2"), -4.0);
    EXPECT_DOUBLE_EQ(evaluate("(-2)^2"), 4.0);
    EXPECT_DOUBLE_EQ(evaluate("2^-1"), 0.5);
    EXPECT_DOUBLE_EQ(evaluate("x-2"), 3.0);
    EXPECT_DOUBLE_EQ(evaluate("-x + 3"), -2.0);
    EXPECT_DOUBLE_EQ(evaluate("x - -2"), 7.0);
    EXPECT_DOUBLE_EQ(evaluate("x-x-x"), -5.0);
    EXPECT_DOUBLE_EQ(evaluate("-x^2"), -25.0);
}

TEST(AlgebraicExpressionTest, NumbersAndWhitespaceAreRead) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate(".5 + 2."), 2.5);
    EXPECT_DOUBLE_EQ(evaluate("\t1 +\r\n 2\t* 3\n"), 7.0);
}

TEST(AlgebraicExpressionTest, CubicRootOfANegativeNumberIsNegative) {
    // Action / Assert
    EXPECT_DOUBLE_EQ(evaluate("cbrt(-8)"), -2.0);
    EXPECT_DOUBLE_EQ(evaluate("cbrt(27)"), 3.0);
}

TEST(AlgebraicExpressionTest, MalformedTextIsRejected) {
    // Action / Assert
    EXPECT_THROW(evaluate(""), AlgebraicExpressionException);
    EXPECT_THROW(evaluate(" \t"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("()"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2 +"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("+2"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("sin()"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("(2"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2)"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("((1 + 2)"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2 3"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("1.2.3"), AlgebraicExpressionException);
    EXPECT_THROW(evaluate("2x"), AlgebraicExpressionException);
}
