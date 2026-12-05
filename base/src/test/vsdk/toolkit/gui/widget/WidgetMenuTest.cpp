#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetMenuTest.java`.
The names of the menus and their items are coded as in the resources of the
Windows SDK: an ampersand before the mnemonic, a tab before the accelerator,
and #XXXX for the Unicode character of hexadecimal code XXXX, kept here in
UTF-8. Java's null accelerator is the empty string, and a menu does not own
the elements added to it: they belong to its `Widget`.
*/
TEST(WidgetMenuTest, given_codedNames_when_settingThem_then_separatesNameMnemonicAndAccelerator)
{
    // 1. Arrange
    const char* codedNames[] = {"&Open\tCtrl+O", "Save &As", "#00e1rbol", "100##",
                                "End&", "Plain"};
    const char* names[] = {"Open", "Save As", "\xc3\xa1rbol", "100#", "End", "Plain"};
    const char mnemonics[] = {'O', 'A', '\0', '\0', '\0', '\0'};
    const char* accelerators[] = {"Ctrl+O", "", "", "", "", ""};

    for ( int i = 0; i < 6; i++ ) {
        WidgetMenuItem item(nullptr);
        WidgetMenu menu(nullptr);

        // Action
        item.setName(codedNames[i]);
        menu.setName(codedNames[i]);

        // Assert
        EXPECT_STREQ(item.getName().c_str(), names[i]) << codedNames[i];
        EXPECT_EQ(item.getMnemonic(), mnemonics[i]) << codedNames[i];
        EXPECT_STREQ(item.getAccelerator().c_str(), accelerators[i]) << codedNames[i];
        EXPECT_STREQ(menu.getName().c_str(), names[i]) << codedNames[i];
        EXPECT_EQ(menu.getMnemonic(), mnemonics[i]) << codedNames[i];
        EXPECT_STREQ(menu.getAccelerator().c_str(), accelerators[i]) << codedNames[i];
    }
}

TEST(WidgetMenuTest, given_newItem_when_readingIt_then_hasNoNameNorCommand)
{
    // 1. Arrange
    WidgetMenuItem item(nullptr);

    // Action / Assert
    EXPECT_STREQ(item.getName().c_str(), "No Name");
    EXPECT_STREQ(item.getCommandName().c_str(), "IDC_NO_COMMAND");
    EXPECT_FALSE(item.isSeparator());
    EXPECT_FALSE(item.isCheckable());
    EXPECT_FALSE(item.isChecked());
    EXPECT_FALSE(item.isGrayed());
}

TEST(WidgetMenuTest, given_modifiers_when_addingThem_then_setTheStateAndTheCommandOfTheItem)
{
    // 1. Arrange
    WidgetMenuItem unchecked(nullptr);
    WidgetMenuItem checked(nullptr);
    WidgetMenuItem grayed(nullptr);
    WidgetMenuItem separator(nullptr);

    // Action
    // The state modifiers do not replace the command
    unchecked.addModifier("IDC_WIREFRAME_RENDER");
    unchecked.addModifier("UNCHECKED");
    checked.addModifier("CHECKED");
    checked.addModifier("IDC_SURFACE_RENDER");
    grayed.addModifier("IDC_PHONG_RENDER");
    grayed.addModifier("GRAYED");
    separator.addModifier("SEPARATOR");

    // Assert
    EXPECT_STREQ(unchecked.getCommandName().c_str(), "IDC_WIREFRAME_RENDER");
    EXPECT_TRUE(unchecked.isCheckable());
    EXPECT_FALSE(unchecked.isChecked());
    EXPECT_STREQ(checked.getCommandName().c_str(), "IDC_SURFACE_RENDER");
    EXPECT_TRUE(checked.isCheckable());
    EXPECT_TRUE(checked.isChecked());
    EXPECT_STREQ(grayed.getCommandName().c_str(), "IDC_PHONG_RENDER");
    EXPECT_TRUE(grayed.isGrayed());
    EXPECT_FALSE(grayed.isCheckable());
    EXPECT_TRUE(separator.isSeparator());
    EXPECT_STREQ(separator.getCommandName().c_str(), "IDC_NO_COMMAND");
}

TEST(WidgetMenuTest, given_menuTree_when_printingIt_then_indentsEachLevel)
{
    // 1. Arrange
    WidgetMenu file(nullptr);
    file.setName("&File");
    WidgetMenuItem open(nullptr);
    open.setName("&Open\tCtrl+O");
    WidgetMenuItem separator(nullptr);
    separator.addModifier("SEPARATOR");
    WidgetMenu recent(nullptr);
    recent.setName("Recent");
    WidgetMenuItem last(nullptr);
    last.setName("last.ray");
    recent.addChild(&last);
    file.addChild(&open);
    file.addChild(&separator);
    file.addChild(&recent);

    // Action
    java::String text = file.toString();

    // Assert
    ASSERT_EQ(file.getChildren().size(), 3);
    EXPECT_EQ(file.getChildren().get(0), &open);
    EXPECT_EQ(file.getChildren().get(1), &separator);
    EXPECT_EQ(file.getChildren().get(2), &recent);
    EXPECT_STREQ(text.c_str(),
        "Menu \"File\"\n"
        "   - MenuItem \"Open\"\n"
        "   - MenuItem --- SEPARATOR ---\n"
        "  Menu \"Recent\"\n"
        "     - MenuItem \"last.ray\"\n");
    EXPECT_STREQ(open.toString().c_str(), " - MenuItem \"Open\"\n");
}
