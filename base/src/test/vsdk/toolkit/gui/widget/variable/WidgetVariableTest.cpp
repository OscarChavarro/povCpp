#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/lang/UnsupportedOperationException.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetBooleanVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetColorRgbVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetDoubleVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetIntegerVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetStringVariable.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVector3DVariable.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/widget/variable/WidgetVariableTest.java`.
The variables of a dialog, with their types and their ranges of valid values.
*/

TEST(WidgetVariableTest, given_variablesOfEachType_when_created_then_haveTheirTypesAndDefaultRanges)
{
    // 1. Arrange
    WidgetBooleanVariable flag;
    WidgetIntegerVariable count;
    WidgetDoubleVariable radius;
    WidgetStringVariable label;
    WidgetColorRgbVariable color;
    WidgetVector3DVariable position;
    WidgetVariable* variables[] = {&flag, &count, &radius, &label, &color,
                                   &position};
    const char* types[] = {"Boolean", "Integer", "Double", "String",
                           "ColorRgb", "Vector3Dd"};
    const char* ranges[] = {"false, true", "(-INF, INF)", "(-INF, INF)", "",
        "<[0.0, 1.0], [0.0, 1.0], [0.0, 1.0]>",
        "<(-INF, INF), (-INF, INF), (-INF, INF)>"};

    for ( int i = 0; i < 6; i++ ) {
        // Action / Assert
        EXPECT_STREQ(variables[i]->getType().c_str(), types[i]);
        EXPECT_STREQ(variables[i]->getValidRange().c_str(), ranges[i]) << types[i];
        EXPECT_TRUE(variables[i]->getName().isEmpty());
        EXPECT_TRUE(variables[i]->getInitialvalue().isEmpty());
    }
}

TEST(WidgetVariableTest, given_variablesOfEachType_when_settingTheirRanges_then_keepThemButTheBoolean)
{
    // 1. Arrange
    WidgetIntegerVariable count;
    WidgetDoubleVariable radius;
    WidgetStringVariable label;
    WidgetColorRgbVariable color;
    WidgetVector3DVariable position;
    WidgetVariable* variables[] = {&count, &radius, &label, &color,
                                   &position};
    WidgetBooleanVariable flag;

    for ( int i = 0; i < 5; i++ ) {
        // Action
        variables[i]->setValidRange("[0, 10]");

        // Assert
        EXPECT_STREQ(variables[i]->getValidRange().c_str(), "[0, 10]")
            << variables[i]->getType().c_str();
    }
    // The range of a boolean is fixed
    EXPECT_THROW(flag.setValidRange("[0, 1]"),
                 java::UnsupportedOperationException);
}

TEST(WidgetVariableTest, given_variable_when_printingIt_then_givesItsTypeNameValueAndRange)
{
    // 1. Arrange
    WidgetDoubleVariable radius;
    radius.setName("sphere.radius");
    radius.setInitialvalue("5.0");
    radius.setValidRange("[0, INF)");

    // Action
    java::String text = radius.toString();

    // Assert
    EXPECT_STREQ(text.c_str(), "VARIABLE:\n"
        "     TYPE: Double\n"
        "     NAME: sphere.radius\n"
        "     INITIAL_VALUE: 5.0\n"
        "     VALID_RANGE: [0, INF)\n");
}

TEST(WidgetVariableTest, given_booleanVariable_when_settingItsImages_then_keepsOneByState)
{
    // 1. Arrange
    WidgetBooleanVariable flag;
    RGBImageUncompressed on;
    RGBImageUncompressed off;

    // Action
    flag.setImageForTrueState(&on);
    flag.setImageForFalseState(&off);

    // Assert
    EXPECT_EQ(flag.getImageForTrueState(), &on);
    EXPECT_EQ(flag.getImageForFalseState(), &off);
}
