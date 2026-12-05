#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetTest.java`.
A widget keeps the commands, variables, menus, button groups, dialogs and
messages of an interface, found by their names, and owns them. The port has
no concrete variables, no command executor and no widget exceptions: a test
variable stands for Java's `WidgetDoubleVariable`, and the tests of the
executor and of the exceptions are not ported.
*/
namespace {

class TestDoubleVariable : public WidgetVariable {
public:
    java::String getType() const override { return "Double"; }
    java::String getValidRange() const override { return "(-INF, INF)"; }
    void setValidRange(const java::String&) override {}
};

WidgetCommand* command(const char* id)
{
    WidgetCommand* result = new WidgetCommand();
    result->setId(id);
    return result;
}

} // namespace

TEST(WidgetTest, given_registeredElements_when_lookingThemUp_then_findsThemByName)
{
    // 1. Arrange
    Widget widget;
    WidgetCommand* open = command("IDC_OPEN");
    WidgetCommand* save = command("IDC_SAVE");
    widget.addCommand(open);
    widget.addCommand(save);
    WidgetMenu* popup = new WidgetMenu(&widget);
    popup->setName("&Edit");
    widget.addPopupMenu(popup);
    WidgetButtonGroup* group = new WidgetButtonGroup(&widget);
    group->setName("files");
    widget.addButtonGroup(group);
    WidgetDialog* dialog = new WidgetDialog();
    dialog->setId("IDD_OPTIONS");
    widget.addDialog(dialog);
    WidgetVariable* radius = new TestDoubleVariable();
    radius->setName("sphere.radius");
    widget.addVariable(radius);
    widget.addMessage("IDS_HELLO", "Hello");

    // Action / Assert
    EXPECT_EQ(widget.getCommandByName("IDC_SAVE"), save);
    EXPECT_EQ(widget.getCommandByName("IDC_CLOSE"), nullptr);
    EXPECT_EQ(widget.getPopup("Edit"), popup);
    EXPECT_EQ(widget.getPopup("View"), nullptr);
    EXPECT_EQ(widget.getButtonGroup("files"), group);
    EXPECT_EQ(widget.getButtonGroup("tools"), nullptr);
    EXPECT_EQ(widget.getDialogById("IDD_OPTIONS"), dialog);
    EXPECT_EQ(widget.getDialogById("IDD_ABOUT"), nullptr);
    ASSERT_EQ(widget.getDialogList().size(), 1);
    EXPECT_EQ(widget.getDialogList().get(0), dialog);
    EXPECT_EQ(widget.getVariableByName("sphere.radius"), radius);
    EXPECT_EQ(widget.getVariableByName("radius"), nullptr);
    // A message without text is its own identifier
    EXPECT_STREQ(widget.getMessage("IDS_HELLO").c_str(), "Hello");
    EXPECT_STREQ(widget.getMessage("IDS_BYE").c_str(), "IDS_BYE");
}

TEST(WidgetTest, given_buttonGroup_when_addingCommandsByName_then_keepsTheKnownOnesInOrder)
{
    // 1. Arrange
    Widget widget;
    WidgetCommand* open = command("IDC_OPEN");
    WidgetCommand* save = command("IDC_SAVE");
    widget.addCommand(open);
    widget.addCommand(save);
    WidgetButtonGroup* group = new WidgetButtonGroup(&widget);
    widget.addButtonGroup(group);
    int vertical = WidgetButtonGroup::VERTICAL;

    // Action
    group->addCommandByName("IDC_SAVE");
    group->addCommandByName("IDC_UNKNOWN");
    group->addCommandByName("IDC_OPEN");
    group->setDirection(vertical);
    group->setShowText(true);
    group->setShowIcons(false);
    group->setTitle(true);

    // Assert
    ASSERT_EQ(group->getCommands().size(), 2);
    EXPECT_EQ(group->getCommands().get(0), save);
    EXPECT_EQ(group->getCommands().get(1), open);
    EXPECT_EQ(group->getDirection(), vertical);
    EXPECT_TRUE(group->isShowTextSet());
    EXPECT_FALSE(group->isShowIconsSet());
    EXPECT_TRUE(group->isShowTitleSet());
}

TEST(WidgetTest, given_widget_when_printingIt_then_reportsItsCommandsMenubarDialogsAndVariables)
{
    // 1. Arrange
    Widget widget;
    widget.addCommand(command("IDC_OPEN"));
    java::String withoutMenubar = widget.toString();
    WidgetMenu* menubar = new WidgetMenu(&widget);
    menubar->setName("Main");
    widget.setMenubar(menubar);
    WidgetDialog* dialog = new WidgetDialog();
    dialog->setId("IDD_OPTIONS");
    widget.addDialog(dialog);
    WidgetVariable* radius = new TestDoubleVariable();
    radius->setName("radius");
    widget.addVariable(radius);

    // Action
    java::String withMenubar = widget.toString();

    // Assert
    EXPECT_EQ(widget.getMenubar(), menubar);
    EXPECT_TRUE(withoutMenubar.contains("contains 0 popup submenu structures registered\n"));
    EXPECT_TRUE(withoutMenubar.contains("contains 1 commands registered\n"));
    EXPECT_TRUE(withoutMenubar.contains("  - Command [IDC_OPEN]:\n"));
    EXPECT_TRUE(withoutMenubar.contains("There is NO menubar!"));
    EXPECT_TRUE(withMenubar.contains("There is a menubar active, called \"Main\"\n"));
    EXPECT_TRUE(withMenubar.contains("Menu \"Main\"\n"));
    EXPECT_TRUE(withMenubar.contains("    DIALOG: IDD_OPTIONS\n"));
    EXPECT_TRUE(withMenubar.contains("     NAME: radius\n"));
}
