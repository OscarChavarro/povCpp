#include <gtest/gtest.h>
#include "java/io/FileInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/io/gui/DialogPersistence.h"

namespace {

java::String readFile(const java::String& path)
{
    java::FileInputStream input(path.c_str());
    java::StringBuilder text;
    unsigned char buffer[4096];
    int count;
    while ( (count = input.read(buffer, 0, (int)sizeof(buffer))) > 0 ) {
        text.append((const char *)buffer, 0, count);
    }
    input.close();
    return text.toString();
}

java::String importError(const char* json)
{
    Widget widget;
    try {
        DialogPersistence::importDialogs(json, &widget);
    }
    catch ( const java::IllegalArgumentException& e ) {
        return e.getMessage().c_str();
    }
    return "";
}

}

TEST(DialogPersistenceTest, ImportsSharedDialogDefinitions)
{
    // 1. Arrange
    Widget widget;
    DialogPersistence::importDialogs(
        readFile(java::String(VITRAL_REPOSITORY_ROOT) +
                 "/etc/gui/dialogs.json").c_str(), &widget);

    WidgetDialog* tangible = widget.getDialogById("tangible.connect");
    WidgetDialog* selector = widget.getDialogById("scene.selector");

    // Action
    WidgetDialog* import = widget.getDialogById("scene.import");

    // Assert
    ASSERT_NE(tangible, nullptr);
    EXPECT_STREQ(tangible->getTitleKey().c_str(), "IDM_TANGIBLE_INTERFACE_TITLE");
    EXPECT_TRUE(tangible->isModal());
    ASSERT_EQ(tangible->getElements().size(), 2u);
    const WidgetDialogElement& field = tangible->getElements().get(0);
    const WidgetDialogElement* cancel = tangible->getElementByAction("cancel");
    EXPECT_STREQ(field.getKind().c_str(), "textInput");
    EXPECT_STREQ(field.getBinding().c_str(), "serviceUrl");
    EXPECT_STREQ(field.getLabelKey().c_str(), "IDM_TANGIBLE_INTERFACE_SERVER_PROMPT");
    ASSERT_NE(cancel, nullptr);
    EXPECT_STREQ(cancel->getId().c_str(), "cancel");
    EXPECT_EQ(tangible->getElementByAction("missing"), nullptr);
    ASSERT_NE(selector, nullptr);
    EXPECT_FALSE(selector->isModal());
    ASSERT_NE(import, nullptr);
    ASSERT_EQ(import->getElements().get(0).getChildren().size(), 6u);
    EXPECT_EQ(widget.getDialogById("missing"), nullptr);
}

TEST(DialogPersistenceTest, RejectsInvalidDefinitions)
{
    // Action
    const java::String errorMessage1 = importError("{\"schemaVersion\":2,\"dialogs\":[]}");

    // Assert
    EXPECT_STREQ(errorMessage1.c_str(),
              "dialogs.json: unsupported schemaVersion");

    // Action
    const java::String errorMessage2 = importError("{\"schemaVersion\":1,\"dialogs\":{}}");

    // Assert
    EXPECT_STREQ(errorMessage2.c_str(),
              "dialogs.json: dialogs must be an array");

    // Action
    const java::String errorMessage3 = importError("{\"schemaVersion\":1,\"dialogs\":["
                          "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]},"
                          "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]}]}");

    // Assert
    EXPECT_STREQ(errorMessage3.c_str(),
              "dialogs[1]: duplicate dialog id a");

    // Action
    const java::String errorMessage4 = importError("{\"schemaVersion\":1,\"dialogs\":["
                          "{\"id\":\"a\",\"content\":[]}]}");

    // Assert
    EXPECT_STREQ(errorMessage4.c_str(),
              "dialogs[0]: missing titleKey");

    // Action
    const java::String errorMessage5 = importError("{\"schemaVersion\":1,\"dialogs\":["
                          "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":["
                          "{\"kind\":\"slider\"}]}]}");

    // Assert
    EXPECT_STREQ(errorMessage5.c_str(),
              "dialogs[0].content[0]: unsupported kind slider");

    // Action
    const java::String errorMessage6 = importError("{\"schemaVersion\":1,\"dialogs\":["
                          "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":["
                          "{\"kind\":\"row\",\"children\":[{\"kind\":\"button\"}]}]}]}");

    // Assert
    EXPECT_STREQ(errorMessage6.c_str(),
              "dialogs[0].content[0].children[0]: missing action");

    // Action
    const java::String errorMessage7 = importError("{\"schemaVersion\":1,\"dialogs\":["
                          "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":["
                          "{\"kind\":\"textInput\",\"id\":\"x\",\"binding\":\"b\"},"
                          "{\"kind\":\"button\",\"id\":\"x\",\"action\":\"c\"}]}]}");

    // Assert
    EXPECT_STREQ(errorMessage7.c_str(),
              "dialogs[0].content[1]: duplicate element id x");

    // Action
    const java::String errorMessage8 = importError("{\"schemaVersion\":1,");

    // Assert
    EXPECT_FALSE(errorMessage8.isEmpty());
}

TEST(DialogPersistenceTest, ReadsJsonEscapes)
{
    // 1. Arrange
    Widget widget;
    DialogPersistence::importDialogs(
        "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"d\\u00e9\","
        "\"titleKey\":\"a\\\"b\",\"modal\":true,\"content\":[]}]}", &widget);

    // Action
    WidgetDialog* dialog = widget.getDialogById("d\xc3\xa9");

    // Assert
    ASSERT_NE(dialog, nullptr);
    EXPECT_STREQ(dialog->getTitleKey().c_str(), "a\"b");
}
