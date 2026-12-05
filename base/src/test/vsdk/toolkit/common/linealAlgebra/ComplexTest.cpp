#include <cmath>
#include <complex>
#include <cstring>
#include <memory>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Complex.h"

namespace {
void expectComplex(const std::complex<double>& expected, const Complex& actual)
{
    EXPECT_NEAR(expected.real(), actual.r, 1e-12);
    EXPECT_NEAR(expected.imag(), actual.i, 1e-12);
}
}

TEST(ComplexTest, ArithmeticMatchesComplexNumbers)
{
    Complex a(3, -4), b(-2, 5);
    const std::complex<double> x(3, -4), y(-2, 5);
    expectComplex(x + y, a.plus(b));
    expectComplex(x + y, Complex::plus(a, b));
    expectComplex(x - y, a.minus(b));
    expectComplex(x * y, a.times(b));
    expectComplex(x / y, a.divides(b));
    expectComplex(x * 2.0, a.times(2));
    expectComplex(std::conj(x), a.conjugate());
    EXPECT_DOUBLE_EQ(5, a.abs());
    EXPECT_DOUBLE_EQ(std::arg(x), a.phase());
}

TEST(ComplexTest, TranscendentalsMatchIndependentStandardLibrary)
{
    for (double real : {-1.0, 0.0, 0.5}) {
        for (double imaginary : {-0.75, 0.0, 1.0}) {
            Complex z(real, imaginary);
            std::complex<double> reference(real, imaginary);
            expectComplex(std::exp(reference), z.exp());
            expectComplex(std::sin(reference), z.sin());
            expectComplex(std::cos(reference), z.cos());
            expectComplex(std::tan(reference), z.tan());
        }
    }
}

TEST(ComplexTest, ReciprocalAvoidsIntermediateOverflowAndUnderflow)
{
    for (double magnitude : {1e-200, 1e200}) {
        Complex inverse = Complex(magnitude, magnitude).reciprocal();
        ASSERT_TRUE(std::isfinite(inverse.r));
        ASSERT_TRUE(std::isfinite(inverse.i));
        EXPECT_NEAR(0.5, inverse.r * magnitude, 1e-15);
        EXPECT_NEAR(-0.5, inverse.i * magnitude, 1e-15);
    }
}

TEST(ComplexTest, TextShowsTheSignOfTheImaginaryPart)
{
    std::unique_ptr<java::String> positive(Complex(1, 2).toString());
    std::unique_ptr<java::String> negative(Complex(1, -2).toString());
    EXPECT_NE(nullptr, std::strstr(positive->c_str(), " + "));
    EXPECT_NE(nullptr, std::strstr(negative->c_str(), " - "));
}
