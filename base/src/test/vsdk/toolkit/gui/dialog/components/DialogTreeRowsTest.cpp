#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeRows.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/dialog/components/DialogTreeRowsTest.java`.
*/
TEST(DialogTreeRowsTest, given_partlyExpandedTree_when_flattened_then_rowsOfExpandedNodesOnly)
{
    // 1. Arrange
    DialogTreeNode root("root", nullptr);
    // add copies the node: the tree is built from the leaves
    DialogTreeNode body("body", nullptr);
    body.add(DialogTreeNode("part", nullptr));
    DialogTreeNode scene("scene", nullptr);
    scene.add(body);
    DialogTreeNode lights("lights", nullptr);
    lights.add(DialogTreeNode("light", nullptr));
    root.add(scene);
    root.add(lights);
    const DialogTreeNode* sceneNode = &root.getChildren().get(0);
    const DialogTreeNode* bodyNode = &sceneNode->getChildren().get(0);
    java::TreeSet<const DialogTreeNode*> expanded;
    expanded.add(sceneNode);
    expanded.add(bodyNode);

    // Action
    java::ArrayList<DialogTreeRows::Row> rows =
        DialogTreeRows::flatten(&root, &expanded);

    // Assert
    const char* labels[] = { "scene", "body", "part", "lights" };
    int depths[] = { 0, 1, 2, 0 };
    ASSERT_EQ(rows.size(), 4);
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_STREQ(rows.get(i).getNode()->getLabel().c_str(), labels[i]);
        EXPECT_EQ(rows.get(i).getDepth(), depths[i]);
    }
}

TEST(DialogTreeRowsTest, given_noRoot_when_flattened_then_noRows)
{
    // 1. Arrange
    java::TreeSet<const DialogTreeNode*> expanded;

    // Action
    java::ArrayList<DialogTreeRows::Row> rows =
        DialogTreeRows::flatten(nullptr, &expanded);

    // Assert
    EXPECT_EQ(rows.size(), 0);
}
