#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetDialogTest.java`.
Java's `WidgetDialog.Element` is `WidgetDialogElement`, kept by value: the
elements found are recognized by their contents, and the lists are read-only
by their constness. Absent texts are empty strings.
*/
namespace {

WidgetDialogElement element(const char* kind, const char* action,
    const java::ArrayList<WidgetDialogElement>& children =
        java::ArrayList<WidgetDialogElement>())
{
    java::String name(kind);
    return WidgetDialogElement(name, name + "Id", name + "Label",
        name + "Binding", action, children);
}

} // namespace

TEST(WidgetDialogTest, given_newDialog_when_readingIt_then_isAnEmptyVerticalDialog)
{
    // 1. Arrange
    WidgetDialog dialog;
    double vertical = WidgetDialog::ORIENTATION_VERTICAL;

    // Action / Assert
    EXPECT_EQ(dialog.getOrientation(), vertical);
    EXPECT_FALSE(dialog.isCollapsable());
    EXPECT_FALSE(dialog.isModal());
    EXPECT_EQ(dialog.getElements().size(), 0);
    EXPECT_EQ(dialog.getChildren().size(), 0);
    EXPECT_EQ(dialog.getPendingCommandNames().size(), 0);
    EXPECT_EQ(dialog.getPendingVariableNames().size(), 0);
    EXPECT_EQ(dialog.getPendingDialogNames().size(), 0);
    EXPECT_EQ(dialog.getPendingDialogRefNames().size(), 0);
}

TEST(WidgetDialogTest, given_nestedElements_when_findingThemByAction_then_searchesInDepth)
{
    // 1. Arrange
    WidgetDialog dialog;
    java::ArrayList<WidgetDialogElement> rowChildren;
    rowChildren.add(element("textInput", ""));
    rowChildren.add(element("button", "browse"));
    java::ArrayList<WidgetDialogElement> columnChildren;
    columnChildren.add(element("row", "", rowChildren));
    dialog.addElement(element("column", "", columnChildren));
    dialog.addElement(element("accept", "accept"));

    // Action
    const WidgetDialogElement* browse = dialog.getElementByAction("browse");
    const WidgetDialogElement* accept = dialog.getElementByAction("accept");
    const WidgetDialogElement* cancel = dialog.getElementByAction("cancel");

    // Assert
    ASSERT_NE(browse, nullptr);
    EXPECT_STREQ(browse->getAction().c_str(), "browse");
    ASSERT_NE(accept, nullptr);
    EXPECT_STREQ(accept->getKind().c_str(), "accept");
    EXPECT_EQ(cancel, nullptr);
    EXPECT_EQ(dialog.getElements().size(), 2);
    const WidgetDialogElement& row = dialog.getElements().get(0).getChildren().get(0);
    EXPECT_STREQ(row.getKind().c_str(), "row");
    EXPECT_STREQ(row.getId().c_str(), "rowId");
    EXPECT_STREQ(row.getLabelKey().c_str(), "rowLabel");
    EXPECT_STREQ(row.getBinding().c_str(), "rowBinding");
    EXPECT_STREQ(row.getAction().c_str(), "");
    ASSERT_EQ(row.getChildren().size(), 2);
    EXPECT_STREQ(row.getChildren().get(1).getAction().c_str(), "browse");
}

TEST(WidgetDialogTest, given_elementsAndTheirChildren_when_changingTheLists_then_theyAreReadOnly)
{
    // 1. Arrange
    WidgetDialog dialog;
    java::ArrayList<WidgetDialogElement> children;
    WidgetDialogElement row("row", "", "", "", "", children);
    dialog.addElement(row);

    // Action
    // The element copies the list of its children
    children.add(element("button", "accept"));

    // Assert
    EXPECT_EQ(row.getChildren().size(), 0);
    EXPECT_EQ(dialog.getElements().get(0).getChildren().size(), 0);
}

TEST(WidgetDialogTest, given_dialogWithPendingNames_when_printingIt_then_listsThem)
{
    // 1. Arrange
    WidgetDialog dialog;
    dialog.setId("IDD_OPTIONS");
    dialog.setName("Options");
    dialog.setTitleKey("IDS_OPTIONS");
    dialog.setModal(true);
    dialog.setCollapsable(true);
    dialog.setOrientation(WidgetDialog::ORIENTATION_HORIZONTAL);
    dialog.getPendingCommandNames().add("IDC_ACCEPT");
    dialog.getPendingDialogRefNames().add("IDD_COLORS");
    dialog.getPendingVariableNames().add("radius");
    double horizontal = WidgetDialog::ORIENTATION_HORIZONTAL;

    // Action
    java::String text = dialog.toString();

    // Assert
    EXPECT_STREQ(dialog.getName().c_str(), "Options");
    EXPECT_STREQ(dialog.getTitleKey().c_str(), "IDS_OPTIONS");
    EXPECT_TRUE(dialog.isModal());
    EXPECT_TRUE(dialog.isCollapsable());
    EXPECT_EQ(dialog.getOrientation(), horizontal);
    EXPECT_STREQ(text.c_str(),
        "    DIALOG: IDD_OPTIONS\n"
        "    Commandname: IDC_ACCEPT\n"
        "    DialogRefNames: IDD_COLORS\n"
        "    VariableNames: radius\n");
}
