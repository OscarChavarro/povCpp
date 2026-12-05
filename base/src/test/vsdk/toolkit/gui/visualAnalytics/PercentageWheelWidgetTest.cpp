#include <gtest/gtest.h>

#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.h"

/**
C++ port of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetTest.java`.
The geometry, selection and colors of a percentage wheel.

C++ port note: the colors and the position are values, so they are compared
instead of checked for identity.
*/

namespace {

const double EPSILON = 1.0e-12;

}

TEST(PercentageWheelWidgetTest, given_newWheel_when_created_then_hasTheDefaultGeometryAndNoSelection)
{
    // 1. Arrange
    VisualVariableSet dataset;

    // Action
    PercentageWheelWidget wheel(&dataset);

    // Assert
    EXPECT_EQ(wheel.getDataset(), &dataset);
    EXPECT_NEAR(wheel.getInnerRadius(), 0.2, EPSILON);
    EXPECT_NEAR(wheel.getBorderWidth(), 0.07, EPSILON);
    EXPECT_NEAR(wheel.getOuterRadius(), 0.93, EPSILON);
    EXPECT_EQ(wheel.getAproximationSteps(), 160.0);
    EXPECT_EQ(wheel.getScale(), 1.0);
    EXPECT_EQ(wheel.getPosition().x(), 0.0);
    EXPECT_EQ(wheel.getPosition().y(), 0.0);
    EXPECT_EQ(wheel.getPosition().z(), 0.0);
    EXPECT_EQ(wheel.getSelectedSector(), -1);
    EXPECT_EQ(wheel.getHighligtedSector(), -1);
    EXPECT_STREQ(wheel.getDefaultTitle().c_str(), "Select Issue");
    EXPECT_EQ(wheel.getSectorForegroundColor().getR(), 1.0);
    EXPECT_EQ(wheel.getSectorForegroundColor().getG(), 1.0);
    EXPECT_EQ(wheel.getSectorForegroundColor().getB(), 0.0);
    EXPECT_NEAR(wheel.getWheelBackgroundColor().getR(), 43.0 / 256.0, EPSILON);
}

TEST(PercentageWheelWidgetTest, given_changedWheel_when_readingIt_then_givesTheNewValues)
{
    // 1. Arrange
    VisualVariableSet first;
    PercentageWheelWidget wheel(&first);
    VisualVariableSet other;
    ColorRgb colors[9];
    int i;
    for ( i = 0; i < 9; i++ ) {
        colors[i] = ColorRgb(i / 10.0, 0, 0);
    }

    // Action
    wheel.setDataset(&other);
    wheel.setInnerRadius(0.1);
    wheel.setOuterRadius(0.8);
    wheel.setBorderWidth(0.05);
    wheel.setAproximationSteps(80);
    wheel.setPosition(Vector3Dd(1, 2, 3));
    wheel.setScale(2.0);
    wheel.setSelectedSector(3);
    wheel.setHighligtedSector(4);
    wheel.setDefaultTitle("Issues");
    wheel.setBorderBackgroundColor(colors[0]);
    wheel.setBorderSelectedColor(colors[1]);
    wheel.setBorderHighlightedColor(colors[2]);
    wheel.setSectorForegroundColor(colors[3]);
    wheel.setSectorLineColor(colors[4]);
    wheel.setWheelBackgroundColor(colors[5]);
    wheel.setTrackLineColor(colors[6]);
    wheel.setSelectedSectorColor(colors[7]);
    wheel.setHighlightedSectorColor(colors[8]);

    // Assert
    EXPECT_EQ(wheel.getDataset(), &other);
    EXPECT_EQ(wheel.getInnerRadius(), 0.1);
    EXPECT_EQ(wheel.getOuterRadius(), 0.8);
    EXPECT_EQ(wheel.getBorderWidth(), 0.05);
    EXPECT_EQ(wheel.getAproximationSteps(), 80.0);
    EXPECT_EQ(wheel.getPosition().z(), 3.0);
    EXPECT_EQ(wheel.getScale(), 2.0);
    EXPECT_EQ(wheel.getSelectedSector(), 3);
    EXPECT_EQ(wheel.getHighligtedSector(), 4);
    EXPECT_STREQ(wheel.getDefaultTitle().c_str(), "Issues");
    EXPECT_EQ(wheel.getBorderBackgroundColor().getR(), colors[0].getR());
    EXPECT_EQ(wheel.getBorderSelectedColor().getR(), colors[1].getR());
    EXPECT_EQ(wheel.getBorderHighlightedColor().getR(), colors[2].getR());
    EXPECT_EQ(wheel.getSectorForegroundColor().getR(), colors[3].getR());
    EXPECT_EQ(wheel.getSectorLineColor().getR(), colors[4].getR());
    EXPECT_EQ(wheel.getWheelBackgroundColor().getR(), colors[5].getR());
    EXPECT_EQ(wheel.getTrackLineColor().getR(), colors[6].getR());
    EXPECT_EQ(wheel.getSelectedSectorColor().getR(), colors[7].getR());
    EXPECT_EQ(wheel.getHighlightedSectorColor().getR(), colors[8].getR());
}
