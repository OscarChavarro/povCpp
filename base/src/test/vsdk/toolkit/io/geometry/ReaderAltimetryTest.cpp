#include <cmath>
#include <cstdio>
#include <string>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/io/geometry/ReaderAltimetry.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"

TEST(ReaderAltimetryTest, ReadsGridsAndRejectsMalformedFiles) {
    // 1. Arrange
    const std::string path = testing::TempDir() + "reader_altimetry.alt";
    FILE* file = fopen(path.c_str(), "w");
    ASSERT_NE(nullptr, file);
    fputs("# comment\naltimetry 3 2 # columns rows\n0 1 2\n3 4 5\n", file);
    fclose(file);
    const char* malformed[5] = {"altimetry 3 2\n0 1 2\n3 4\n", "altimetry 3 2\n0 1 2\n3 4 5 6\n",
        "altimetry 1 2\n0\n1\n", "heights 2 2\n0 0 0 0\n", "altimetry 2 2\n0 x 0 0\n"};

    // Action
    HeightFieldSolid* solid = ReaderAltimetry::importHeightField(path.c_str());

    // Assert
    ASSERT_NE(nullptr, solid);
    EXPECT_EQ(solid->getColumnCount(), 3);
    EXPECT_EQ(solid->getRowCount(), 2);
    EXPECT_DOUBLE_EQ(solid->getHeight(2, 1), 5);
    EXPECT_DOUBLE_EQ(solid->getMinimum().y(), 0);
    EXPECT_DOUBLE_EQ(solid->getMaximum().y(), 5);
    EXPECT_DOUBLE_EQ(solid->getMaximum().x(), 2);
    EXPECT_TRUE(solid->hasCurrentBlocks());
    delete solid;

    // Action / Assert
    for (int i = 0; i < 5; ++i) {
        file = fopen(path.c_str(), "w");
        ASSERT_NE(nullptr, file);
        fputs(malformed[i], file); fclose(file);
        EXPECT_THROW(ReaderAltimetry::importHeightField(path.c_str()), VSDKFatalException) << i;
    }

    std::remove(path.c_str());
}
