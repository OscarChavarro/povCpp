#include <string>

#include <gtest/gtest.h>
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/PrintStream.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/wrapper/Matrix2x2Printer.h"
#include "vsdk/toolkit/io/wrapper/Vector3DPrinter.h"

// It tests the printing of vectors too. The numbers are written with a dot,
// whatever the locale.

namespace {

std::string textOf(const java::ByteArrayOutputStream &bytes) {
    return std::string(reinterpret_cast<const char *>(bytes.toByteArray()), bytes.size());
}

} // namespace

TEST(Matrix2x2PrinterTest, NullStreamIsIgnored) {
    // Action
    Matrix2x2Printer::print(Matrix2x2(), nullptr);

    // Assert
    SUCCEED();
}

TEST(Matrix2x2PrinterTest, given_matrix_when_printing_then_writesARowAndItsTranslationByLine) {
    // 1. Arrange
    const Matrix2x2 matrix(1, -2, 0.5, 4, 10, -0.25);
    java::ByteArrayOutputStream text;
    java::PrintStream stream(&text, true);

    // Action
    Matrix2x2Printer::print(matrix, &stream);

    // Assert
    EXPECT_EQ("\t1.000000 -2.000000    10.000000\n"
              "\t0.500000 4.000000    -0.250000\n", textOf(text));
}

TEST(Matrix2x2PrinterTest, given_vector_when_printing_then_writesItsCoordinates) {
    // 1. Arrange
    java::ByteArrayOutputStream text;
    java::PrintStream stream(&text, true);

    // Action
    Vector3DPrinter::print(Vector3Dd(1, 2.5, -0.125), &stream);
    Vector3DPrinter::print(Vector3Dd(1, 2, 3), nullptr);
    stream.flush();

    // Assert
    EXPECT_EQ("1.0 2.5 -0.125", textOf(text));
}
