#include <gtest/gtest.h>
#include "vsdk/toolkit/common/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/io/wrapper/Matrix2x2Printer.h"

TEST(Matrix2x2PrinterTest, NullStreamIsIgnored) {
    // Action
    Matrix2x2Printer::print(Matrix2x2(), nullptr);

    // Assert
    SUCCEED();
}
