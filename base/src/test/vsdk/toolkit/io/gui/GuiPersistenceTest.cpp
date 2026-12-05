#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>

#include "jackson/core/JsonProcessingException.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/ExceptionWidgetBadName.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"
#include "vsdk/toolkit/io/gui/GuiPersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/io/gui/GuiPersistenceTest.java`.
The widgets are owned by the context, which the test releases.
*/

namespace {

// A new empty directory in $TMPDIR (or /tmp), removed with the files that
// the test leaves in it
class TemporaryDirectory {
  private:
    char path[512];

  public:
    TemporaryDirectory() {
        const char *dir = std::getenv("TMPDIR");
        if ( dir == nullptr || dir[0] == '\0' ) {
            dir = "/tmp";
        }
        std::snprintf(path, sizeof(path), "%s/vitralTestXXXXXX", dir);
        if ( mkdtemp(path) == nullptr ) {
            path[0] = '\0';
        }
    }

    ~TemporaryDirectory() {
        if ( path[0] != '\0' ) {
            char command[600];
            std::snprintf(command, sizeof(command), "rm -rf '%s'", path);
            if ( std::system(command) != 0 ) {
                std::fprintf(stderr, "%s was not removed\n", path);
            }
        }
    }

    const char *name() const { return path; }

    std::string child(const char *name) const { return std::string(path) + "/" + name; }
};

Widget* importGui(const std::string& json, const char* globalDataPath)
{
    java::ByteArrayInputStream source(
        reinterpret_cast<const unsigned char*>(json.c_str()),
        static_cast<int>(json.size()));
    return GuiPersistence::importAquynzaGui(&source, globalDataPath);
}

/**
Writes an uncompressed true color targa image of one row, with its first
row at the top.
*/
void writeTarga(const std::string& path, int depth, const int rgba[][4],
                int count)
{
    int bytes = depth / 8;
    std::string file(18 + count * bytes, '\0');
    file[2] = 2;
    file[12] = static_cast<char>(count);
    file[14] = 1;
    file[16] = static_cast<char>(depth);
    file[17] = 0x20;
    for ( int i = 0; i < count; i++ ) {
        int p = 18 + i * bytes;
        file[p] = static_cast<char>(rgba[i][2]);
        file[p + 1] = static_cast<char>(rgba[i][1]);
        file[p + 2] = static_cast<char>(rgba[i][0]);
        if ( bytes == 4 ) {
            file[p + 3] = static_cast<char>(rgba[i][3]);
        }
    }
    FILE* out = std::fopen(path.c_str(), "wb");
    ASSERT_NE(out, nullptr);
    ASSERT_EQ(std::fwrite(file.data(), 1, file.size(), out), file.size());
    std::fclose(out);
}

RGBAPixel pixel(const RGBAImageUncompressed* image, int x)
{
    RGBAPixel p;
    image->getPixelRgba(x, 0, &p);
    return p;
}

int alpha(const RGBAImageUncompressed* image, int x)
{
    return pixel(image, x).a & 0xFF;
}

} // namespace

TEST(GuiPersistenceTest, given_definitionWithEveryPart_when_importingIt_then_buildsTheWidgetModel)
{
    // 1. Arrange
    TemporaryDirectory data;
    const int icon[][4] = {{255, 0, 0, 255}, {0, 255, 0, 255}};
    const int mask[][4] = {{30, 60, 90, 0}, {0, 0, 0, 0}};
    writeTarga(data.child("icon.tga"), 32, icon, 2);
    writeTarga(data.child("mask.tga"), 24, mask, 2);
    std::string json = std::string("{") +
        "\"commands\":[" +
        "{\"id\":\"IDC_OPEN\",\"name\":\"Open\",\"brief\":\"Opens\"," +
        "\"help\":[\"first \",\"second\"],\"icon\":\"icon.tga\"," +
        "\"iconTransparency\":\"mask.tga\",\"secondaryIcon\":\"icon.tga\"," +
        "\"secondaryIconTransparency\":\"missing.tga\"}," +
        "{\"id\":\"IDC_CLOSE\",\"help\":\"one line\",\"name\":null}]," +
        "\"variables\":[" +
        "{\"id\":\"radius\",\"type\":\"double\",\"range\":\"[0, 1]\",\"initialValue\":\"0.5\"}," +
        "{\"id\":\"center\",\"type\":\"Vector3Dd\"}," +
        "{\"id\":\"color\",\"type\":\"ColorRgb\"}," +
        "{\"id\":\"count\",\"type\":\"Integer\"}," +
        "{\"id\":\"visible\",\"type\":\"BOOLEAN\"}," +
        "{\"id\":\"label\",\"type\":\"String\"}," +
        "{\"id\":\"unknown\",\"type\":\"matrix\"}," +
        "{\"id\":\"untyped\"}]," +
        "\"menubar\":{\"name\":\"GLOBAL\",\"children\":[" +
        "{\"type\":\"menu\",\"name\":\"&File\",\"children\":[" +
        "{\"type\":\"item\",\"name\":\"&Open\\tCtrl+O\",\"modifiers\":[\"IDC_OPEN\",\"CHECKED\"]}," +
        "{\"type\":\"item\",\"modifiers\":[\"SEPARATOR\"]}," +
        "{\"type\":\"other\"}]}]}," +
        "\"popups\":[{\"name\":\"SCENE\",\"children\":[]}]," +
        "\"buttonGroups\":[" +
        "{\"name\":\"TOOLS\",\"showIcons\":true,\"showText\":\"on\",\"showTitle\":\"no\"," +
        "\"direction\":\"horizontal\",\"commands\":[\"IDC_OPEN\",\"IDC_MISSING\"]}," +
        "{\"name\":\"SIDE\"}]," +
        "\"dialogs\":[{\"id\":\"IDD_OPTIONS\",\"name\":\"Options\",\"collapsable\":true," +
        "\"orientation\":\"horizontal\",\"variables\":[\"radius\"],\"commands\":[\"IDC_OPEN\"]," +
        "\"dialogRefs\":[\"IDD_COLORS\"],\"dialogs\":[{\"id\":\"IDD_INNER\"," +
        "\"orientation\":\"vertical\"}]}]," +
        "\"messages\":{\"IDM_HELLO\":\"Hello\",\"IDM_COUNT\":3,\"IDM_RATIO\":0.5}" +
        "}";

    // Action
    Widget* widget = importGui(json, data.name());

    // Assert
    WidgetCommand* open = widget->getCommandByName("IDC_OPEN");
    ASSERT_NE(open, nullptr);
    ASSERT_NE(open->getIcon(), nullptr);
    ASSERT_NE(open->getSecondaryIcon(), nullptr);
    ASSERT_EQ(open->getIcon()->getXSize(), 2);
    ASSERT_EQ(open->getIcon()->getYSize(), 1);
    EXPECT_STREQ(open->getName().c_str(), "Open");
    EXPECT_STREQ(open->getBriefDescription().c_str(), "Opens");
    EXPECT_STREQ(open->getHelp().c_str(), "first second");
    EXPECT_EQ(alpha(open->getIcon(), 0), 60);
    EXPECT_EQ(alpha(open->getIcon(), 1), 0);
    EXPECT_EQ(pixel(open->getIcon(), 0).r & 0xFF, 255);
    // Without its mask, the secondary icon keeps its alpha
    EXPECT_EQ(alpha(open->getSecondaryIcon(), 1), 255);
    EXPECT_EQ(open->getSecondaryIconTransparency(), nullptr);
    WidgetCommand* close = widget->getCommandByName("IDC_CLOSE");
    EXPECT_STREQ(close->getHelp().c_str(), "one line");
    EXPECT_EQ(close->getIcon(), nullptr);

    const char* names[] = {"radius", "center", "color", "count", "visible", "label"};
    const char* types[] = {"Double", "Vector3Dd", "ColorRgb", "Integer", "Boolean", "String"};
    for ( int i = 0; i < 6; i++ ) {
        WidgetVariable* variable = widget->getVariableByName(names[i]);
        ASSERT_NE(variable, nullptr) << names[i];
        EXPECT_STREQ(variable->getType().c_str(), types[i]) << names[i];
    }
    EXPECT_STREQ(widget->getVariableByName("radius")->getValidRange().c_str(), "[0, 1]");
    EXPECT_STREQ(widget->getVariableByName("radius")->getInitialvalue().c_str(), "0.5");
    EXPECT_EQ(widget->getVariableByName("unknown"), nullptr);
    EXPECT_EQ(widget->getVariableByName("untyped"), nullptr);

    WidgetMenu* menubar = widget->getMenubar();
    EXPECT_STREQ(menubar->getName().c_str(), "GLOBAL");
    WidgetMenu* file = dynamic_cast<WidgetMenu*>(menubar->getChildren().get(0));
    ASSERT_NE(file, nullptr);
    // The menus inside the menubar are registered as popups too
    EXPECT_EQ(widget->getPopup("File"), file);
    EXPECT_NE(widget->getPopup("SCENE"), nullptr);
    ASSERT_EQ(file->getChildren().size(), 2);
    WidgetMenuItem* openItem = dynamic_cast<WidgetMenuItem*>(file->getChildren().get(0));
    ASSERT_NE(openItem, nullptr);
    EXPECT_STREQ(openItem->getName().c_str(), "Open");
    EXPECT_STREQ(openItem->getAccelerator().c_str(), "Ctrl+O");
    EXPECT_STREQ(openItem->getCommandName().c_str(), "IDC_OPEN");
    EXPECT_TRUE(openItem->isChecked());
    WidgetMenuItem* separator = dynamic_cast<WidgetMenuItem*>(file->getChildren().get(1));
    ASSERT_NE(separator, nullptr);
    EXPECT_TRUE(separator->isSeparator());

    WidgetButtonGroup* tools = widget->getButtonGroup("TOOLS");
    EXPECT_TRUE(tools->isShowIconsSet());
    EXPECT_TRUE(tools->isShowTextSet());
    EXPECT_FALSE(tools->isShowTitleSet());
    EXPECT_EQ(tools->getDirection(), static_cast<int>(WidgetButtonGroup::HORIZONTAL));
    ASSERT_EQ(tools->getCommands().size(), 1);
    EXPECT_EQ(tools->getCommands().get(0), open);
    WidgetButtonGroup* side = widget->getButtonGroup("SIDE");
    EXPECT_EQ(side->getDirection(), static_cast<int>(WidgetButtonGroup::VERTICAL));
    EXPECT_FALSE(side->isShowIconsSet());

    WidgetDialog* options = widget->getDialogById("IDD_OPTIONS");
    EXPECT_STREQ(options->getName().c_str(), "Options");
    EXPECT_TRUE(options->isCollapsable());
    EXPECT_EQ(options->getOrientation(), static_cast<double>(WidgetDialog::ORIENTATION_HORIZONTAL));
    ASSERT_EQ(options->getPendingVariableNames().size(), 1);
    EXPECT_STREQ(options->getPendingVariableNames().get(0).c_str(), "radius");
    ASSERT_EQ(options->getPendingCommandNames().size(), 1);
    EXPECT_STREQ(options->getPendingCommandNames().get(0).c_str(), "IDC_OPEN");
    ASSERT_EQ(options->getPendingDialogRefNames().size(), 1);
    EXPECT_STREQ(options->getPendingDialogRefNames().get(0).c_str(), "IDD_COLORS");
    ASSERT_EQ(options->getChildren().size(), 1);
    WidgetDialog* inner = dynamic_cast<WidgetDialog*>(options->getChildren().get(0));
    ASSERT_NE(inner, nullptr);
    EXPECT_STREQ(inner->getId().c_str(), "IDD_INNER");
    EXPECT_EQ(inner->getOrientation(), static_cast<double>(WidgetDialog::ORIENTATION_VERTICAL));
    EXPECT_FALSE(inner->isCollapsable());

    EXPECT_STREQ(widget->getMessage("IDM_HELLO").c_str(), "Hello");
    EXPECT_STREQ(widget->getMessage("IDM_COUNT").c_str(), "3");
    EXPECT_STREQ(widget->getMessage("IDM_RATIO").c_str(), "0.5");
    EXPECT_STREQ(widget->getMessage("IDM_MISSING").c_str(), "IDM_MISSING");
    delete widget;
}

TEST(GuiPersistenceTest, given_emptyDefinitions_when_importingThem_then_giveAnEmptyWidget)
{
    // 1. Arrange
    const char* sources[] = {"", "{}", "{\"commands\":{},\"variables\":3,\"menubar\":null,"
                             "\"popups\":{},\"buttonGroups\":\"x\",\"dialogs\":{},\"messages\":[]}"};

    for ( int i = 0; i < 3; i++ ) {
        // Action
        Widget* widget = importGui(sources[i], ".");

        // Assert
        EXPECT_EQ(widget->getMenubar(), nullptr) << sources[i];
        EXPECT_EQ(widget->getDialogList().size(), 0) << sources[i];
        EXPECT_STREQ(widget->getMessage("IDM_HELLO").c_str(), "IDM_HELLO") << sources[i];
        delete widget;
    }
}

TEST(GuiPersistenceTest, given_partsWithoutTheirRequiredNames_when_importingThem_then_rejectsThem)
{
    // 1. Arrange
    const char* sources[] = {
        "{\"commands\":[{\"name\":\"Open\"}]}",
        "{\"variables\":[{\"id\":\"\",\"type\":\"double\"}]}",
        "{\"menubar\":{\"children\":[]}}",
        "{\"popups\":[{\"name\":null}]}",
        "{\"buttonGroups\":[{}]}",
        "{\"dialogs\":[{\"id\":\"a\",\"dialogs\":[{}]}]}"
    };

    for ( int i = 0; i < 6; i++ ) {
        // Action / Assert
        EXPECT_THROW(importGui(sources[i], "."), ExceptionWidgetBadName) << sources[i];
    }
}

TEST(GuiPersistenceTest, given_malformedDefinitions_when_importingThem_then_rejectsThem)
{
    // 1. Arrange
    const char* sources[] = {
        "{\"commands\":[",
        "[x]",
        "{'messages':{}}",
        "{\"commands\":[],}",
        "{\"messages\":{\"IDM_COUNT\":01}}"
    };

    for ( int i = 0; i < 5; i++ ) {
        // Action / Assert
        EXPECT_THROW(importGui(sources[i], "."), jackson::core::JsonProcessingException) << sources[i];
    }
}

TEST(GuiPersistenceTest, given_sharedEnglishDefinition_when_importingIt_then_readsItsMenusCommandsAndMessages)
{
    // 1. Arrange
    java::FileInputStream input((java::String(VITRAL_REPOSITORY_ROOT) + "/etc/gui/english.json").c_str());

    // Action
    Widget* widget = GuiPersistence::importAquynzaGui(&input, VITRAL_REPOSITORY_ROOT);
    input.close();

    // Assert
    EXPECT_STREQ(widget->getMenubar()->getName().c_str(), "GLOBAL");
    EXPECT_STREQ(widget->getCommandByName("IDC_FILE_QUIT")->getName().c_str(), "Exit");
    EXPECT_NE(widget->getPopup("ESCENA"), nullptr);
    EXPECT_NE(widget->getPopup("File"), nullptr);
    EXPECT_EQ(widget->getButtonGroup("GLOBAL")->getDirection(), static_cast<int>(WidgetButtonGroup::HORIZONTAL));
    EXPECT_STREQ(widget->getMessage("IDM_VIEW_MENU").c_str(), "View");
    delete widget;
}
