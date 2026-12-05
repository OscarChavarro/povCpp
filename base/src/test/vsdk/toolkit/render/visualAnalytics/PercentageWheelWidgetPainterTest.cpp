#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainter.h"

/*
C++ counterpart of Java's `PercentageWheelWidgetPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;

/**
Measures each character as wide as its font size, except the "W", twice
as wide.
*/
class Measurer : public InputGizmo2DPainter::TextMeasurer {
public:
    int getTextWidth(const java::String& text, int fontSize) const override
    {
        return text.equals("W") ? 2 * fontSize : fontSize;
    }

    int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

void fillDataset(VisualVariableSet& dataset)
{
    const char* names[] = {"AW", "B", "C", "D"};
    double values[] = {0.5, 1.5, -1.0, 0.25};

    for ( int i = 0; i < 4; i++ ) {
        VisualDoubleVariable* v = new VisualDoubleVariable();
        v->setName(names[i]);
        v->setDescription("Line one\nLine two");
        v->setCurrentValue(values[i]);
        dataset.getDoubles().add(v);
    }
}

double radius(const Gizmo3DDrawList::Primitive& p, int vertex)
{
    return std::hypot(p.getVertex(vertex).x(), p.getVertex(vertex).y());
}

}

TEST(PercentageWheelWidgetPainterTest, given_wheel_when_painted_then_hasItsLayersInOrder)
{
    // 1. Arrange
    VisualVariableSet dataset;
    fillDataset(dataset);
    PercentageWheelWidget widget(&dataset);
    Gizmo3DDrawList list;

    widget.setSelectedSector(1);
    widget.setHighligtedSector(2);

    // Action
    PercentageWheelWidgetPainter::paintWheel(&list, &widget);

    // Assert
    // 4 borders, 4 backgrounds, 4 values, the scale circles, the track
    // and the separators
    const java::ArrayList<Gizmo3DDrawList::Primitive>& p = list.getPrimitives();
    ASSERT_EQ(p.size(), 4 + 4 + 4 + 1 + 1 + 1);
    const Gizmo3DDrawList::Primitive& border = p.get(0);
    EXPECT_EQ(border.getKind(), Gizmo3DDrawList::Kind::TRIANGLE_STRIP);
    EXPECT_EQ(border.getColor(0).distance(widget.getBorderBackgroundColor()), 0.0);
    EXPECT_EQ(p.get(1).getColor(0).distance(widget.getBorderSelectedColor()), 0.0);
    EXPECT_EQ(p.get(2).getColor(0).distance(widget.getBorderHighlightedColor()), 0.0);
    EXPECT_NEAR(radius(border, 0), widget.getOuterRadius(), EPS);
    EXPECT_NEAR(radius(border, 1),
        widget.getOuterRadius() + widget.getBorderWidth(), EPS);
    // A sector of 90 degrees, in steps of 360/160 degrees
    EXPECT_EQ(border.getNumberOfVertices(), 2 * 41);
    EXPECT_EQ(p.get(4).getColor(0).distance(widget.getWheelBackgroundColor()), 0.0);
    EXPECT_NEAR(radius(p.get(4), 0), 0, EPS);
    // The values are clamped to [0, 1]
    double ring = widget.getOuterRadius() - widget.getInnerRadius();
    EXPECT_NEAR(radius(p.get(8), 1), widget.getInnerRadius() + 0.5 * ring, EPS);
    EXPECT_NEAR(radius(p.get(9), 1), widget.getOuterRadius(), EPS);
    EXPECT_NEAR(radius(p.get(10), 1), widget.getInnerRadius(), EPS);
    EXPECT_EQ(p.get(9).getColor(0).distance(widget.getSelectedSectorColor()), 0.0);
    EXPECT_EQ(p.get(10).getColor(0).distance(widget.getHighlightedSectorColor()), 0.0);
    // 10 circles of 160 segments
    const Gizmo3DDrawList::Primitive& circles = p.get(12);
    EXPECT_EQ(circles.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(circles.getNumberOfVertices(), 10 * 160 * 2);
    EXPECT_EQ(circles.getColor(0).distance(widget.getTrackLineColor()), 0.0);
    EXPECT_EQ(p.get(13).getColor(0).distance(widget.getSectorLineColor()), 0.0);
    const Gizmo3DDrawList::Primitive& separators = p.get(14);
    EXPECT_EQ(separators.getNumberOfVertices(), 2 * 4);
    EXPECT_NEAR(radius(separators, 0), widget.getInnerRadius(), EPS);
}

TEST(PercentageWheelWidgetPainterTest,
     given_names_when_sectorTextsLaidOut_then_eachCharacterTakesItsPartOfTheSector)
{
    // 1. Arrange
    VisualVariableSet dataset;
    fillDataset(dataset);
    PercentageWheelWidget widget(&dataset);
    Measurer measurer;

    // Action
    java::ArrayList<PercentageWheelWidgetPainter::TextPlacement> texts =
        PercentageWheelWidgetPainter::layoutSectorTexts(&widget, &measurer);

    // Assert
    ASSERT_EQ(texts.size(), 5);
    const PercentageWheelWidgetPainter::TextPlacement& a = texts.get(0);
    const PercentageWheelWidgetPainter::TextPlacement& w = texts.get(1);
    double r = widget.getOuterRadius() + widget.getBorderWidth() / 3;
    EXPECT_TRUE(a.getText().equals("A"));
    EXPECT_FALSE(a.isBig());
    EXPECT_EQ(a.getColor().distance(PercentageWheelWidgetPainter::SECTOR_TEXT_COLOR), 0.0);
    EXPECT_NEAR(a.getScale(), widget.getBorderWidth() * 0.8, EPS);
    // The first sector ends at 90 degrees; "A" takes a third of it
    EXPECT_NEAR(a.getRotation(), 0, EPS);
    EXPECT_NEAR(a.getX(), 0, EPS);
    EXPECT_NEAR(a.getY(), r, EPS);
    EXPECT_NEAR(w.getRotation(), 30, EPS);
    EXPECT_NEAR(texts.get(2).getRotation(), -90, EPS);
}

TEST(PercentageWheelWidgetPainterTest,
     given_selection_when_titleLaidOut_then_isTheDefaultTitleOrTheValueAndDescription)
{
    // 1. Arrange
    VisualVariableSet dataset;
    fillDataset(dataset);
    PercentageWheelWidget widget(&dataset);

    // Action
    java::ArrayList<PercentageWheelWidgetPainter::TextPlacement> unselected =
        PercentageWheelWidgetPainter::layoutTitle(&widget);
    widget.setSelectedSector(0);
    java::ArrayList<PercentageWheelWidgetPainter::TextPlacement> selected =
        PercentageWheelWidgetPainter::layoutTitle(&widget);

    // Assert
    double scale = 0.1 * widget.getInnerRadius();
    ASSERT_EQ(unselected.size(), 1);
    EXPECT_TRUE(unselected.get(0).getText().equals(widget.getDefaultTitle()));
    EXPECT_TRUE(unselected.get(0).isBig());
    EXPECT_NEAR(unselected.get(0).getScale(), scale, EPS);
    ASSERT_EQ(selected.size(), 3);
    EXPECT_TRUE(selected.get(0).getText().equals("50.0%"));
    EXPECT_TRUE(selected.get(1).getText().equals("Line one"));
    EXPECT_TRUE(selected.get(2).getText().equals("Line two"));
    EXPECT_FALSE(selected.get(1).isBig());
    EXPECT_NEAR(selected.get(1).getScale(), scale * scale * 2, EPS);
    // The lines are placed relative to the value, in its scale
    EXPECT_NEAR(selected.get(1).getY() - selected.get(2).getY(), scale * 0.05, EPS);
}
