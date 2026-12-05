#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogFileFilterTest.java`.
*/
TEST(DialogFileFilterTest, given_suffixInAnyCase_when_filteringPaths_then_acceptsTheFilesWithItAndTheDirectories)
{
    // 1. Arrange
    DialogFileFilter filter("OBJ", "obj Alias/Wavefront text mesh");

    // Action
    const bool accepted1 = filter.accepts("/a/b/model.Obj", false);
    const bool accepted2 = filter.accepts("/a/b/folder", true);
    const bool accepted3 = filter.accepts("/a/b/model.ply", false);
    const bool accepted4 = filter.accepts("/a/b/obj", false);
    // A name that only has the suffix or ends with the dot is not accepted
    const bool accepted5 = filter.accepts(".obj", false);
    const bool accepted6 = filter.accepts("model.", false);
    const java::String description = filter.description();

    // Assert
    EXPECT_TRUE(accepted1);
    EXPECT_TRUE(accepted2);
    EXPECT_FALSE(accepted3);
    EXPECT_FALSE(accepted4);
    EXPECT_FALSE(accepted5);
    EXPECT_FALSE(accepted6);
    EXPECT_STREQ(description.c_str(), "obj Alias/Wavefront text mesh (*.obj)");
}
