#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/viewport/ViewportDecorationPainter.h"

/*
C++ counterpart of Java's `ViewportDecorationPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;

/**
Measures each character as 7 pixels wide, and the texts as tall as their
font size.
*/
class FixedMeasurer : public InputGizmo2DPainter::TextMeasurer {
public:
    int getTextWidth(const java::String& text, int /*fontSize*/) const override
    {
        return 7 * (int)text.length();
    }

    int getTextHeight(int fontSize) const override
    {
        return fontSize;
    }
};

ViewportSet* createSet()
{
    ViewportSet* set = ViewportSet::createStandardSet("test");

    set->resize(800, 600);
    return set;
}

}

TEST(ViewportDecorationPainterTest, given_selectedViewport_when_borderPainted_then_isAHighlightedFrameAroundABlackArea)
{
    // 1. Arrange
    ViewportSet* set = createSet();
    Viewport* selected = set->getSelectedViewport();
    Gizmo3DDrawList list;

    selected->setBorder(2);

    // Action
    ViewportDecorationPainter::paintBorder(&list, set, selected);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 2);
    const Gizmo3DDrawList::Primitive& outer = list.getPrimitives().get(0);
    const Gizmo3DDrawList::Primitive& inner = list.getPrimitives().get(1);
    EXPECT_EQ(outer.getKind(), Gizmo3DDrawList::Kind::TRIANGLE_FAN);
    EXPECT_EQ(outer.getColor(0).distance(
        ViewportDecorationPainter::SELECTED_BORDER_COLOR), 0.0);
    EXPECT_EQ(inner.getColor(0).distance(
        ViewportDecorationPainter::BORDER_INTERIOR_COLOR), 0.0);
    double x1 = selected->getStartXPercent()*2 - 1;
    EXPECT_NEAR(outer.getVertex(0).x(), x1, EPS);
    // Two border widths of 2 pixels, in a surface 800 pixels wide
    EXPECT_NEAR(inner.getVertex(0).x() - outer.getVertex(0).x(),
                2 * 2 * 2.0 / 800, EPS);
    delete set;
}

TEST(ViewportDecorationPainterTest, given_otherViewports_when_borderPainted_then_isPlainOrMissing)
{
    // 1. Arrange
    ViewportSet* set = createSet();
    Viewport* other = set->getViewport(0);
    Gizmo3DDrawList plain;
    Gizmo3DDrawList none;

    other->setBorder(1);

    // Action
    ViewportDecorationPainter::paintBorder(&plain, set, other);
    other->setBorder(0);
    ViewportDecorationPainter::paintBorder(&none, set, other);

    // Assert
    EXPECT_EQ(plain.getPrimitives().get(0).getColor(0).distance(
        ViewportDecorationPainter::BORDER_COLOR), 0.0);
    EXPECT_EQ(none.getPrimitives().size(), 0);
    delete set;
}

TEST(ViewportDecorationPainterTest, given_perspectiveCamera_when_gridPainted_then_hasItsLinesOverTheFloorWithTheAxesLast)
{
    // 1. Arrange
    Camera camera;
    Gizmo3DDrawList list;

    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);

    // Action
    ViewportDecorationPainter::paintGrid(&list, &camera);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& lines = list.getPrimitives().get(0);
    int n = lines.getNumberOfVertices();
    EXPECT_EQ(lines.getKind(), Gizmo3DDrawList::Kind::LINES);
    EXPECT_EQ(lines.getLineWidth(), 1.0);
    EXPECT_EQ(n, 2 * 2 * (ViewportDecorationPainter::GRID_CELLS + 1));
    for ( int i = 0; i < n; i++ ) {
        EXPECT_NEAR(lines.getVertex(i).z(), 0.0, EPS);
        EXPECT_EQ(lines.getColor(i).distance(i < n - 4 ?
            ViewportDecorationPainter::GRID_COLOR :
            ViewportDecorationPainter::GRID_AXES_COLOR), 0.0);
    }
}

TEST(ViewportDecorationPainterTest, given_orthogonalViews_when_gridTransformCalculated_then_sideViewsFaceTheGrid)
{
    // 1. Arrange
    ViewportSet* set = createSet();

    for ( int i = 0; i < set->getViewportCount(); i++ ) {
        Camera* camera = set->getViewport(i)->getActiveCamera();
        camera->updateVectors();

        // Action
        Matrix4x4d m = ViewportDecorationPainter::calculateGridTransform(camera);

        // Assert
        Vector3Dd normal = m.multiply(Vector3Dd(0, 0, 1)).subtract(
            m.multiply(Vector3Dd(0, 0, 0))).normalized();
        if ( camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
            EXPECT_NEAR(std::fabs(normal.dotProduct(camera->getFront().normalized())),
                        1.0, 1.0e-6);
        }
        else {
            EXPECT_NEAR(normal.z(), 1.0, EPS);
        }
    }
    delete set;
}

TEST(ViewportDecorationPainterTest, given_viewport_when_titlePainted_then_isALabelAtTheUpperLeftCornerWithItsArea)
{
    // 1. Arrange
    ViewportSet* set = createSet();
    Viewport* viewport = set->getSelectedViewport();
    Gizmo2DDrawList list;
    FixedMeasurer measurer;
    java::String title = set->getTitleFor(viewport);
    int fontSize = set->getElementScaler()->scaleSize(
        ViewportDecorationPainter::BASE_TITLE_FONT_SIZE);
    int borderx = set->getElementScaler()->scaleSize(
        ViewportDecorationPainter::BASE_TITLE_BORDER_X);
    int bordery = set->getElementScaler()->scaleSize(
        ViewportDecorationPainter::BASE_TITLE_BORDER_Y);

    // Action
    ViewportDecorationPainter::paintTitle(&list, set, viewport, &measurer);

    // Assert
    java::ArrayList<Gizmo2DDrawList::Primitive> primitives =
        list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 1);
    const Gizmo2DDrawList::Primitive& label = primitives.get(0);
    EXPECT_TRUE(label.getText().equals(title));
    EXPECT_EQ(label.getColor().distance(set->getTitleColorFor(viewport)), 0.0);
    EXPECT_EQ(label.getFontSize(), fontSize);
    EXPECT_EQ(label.getAlignment(), Gizmo2DDrawList::Alignment::LOWER_LEFT);
    EXPECT_NEAR(label.getX(0), borderx, EPS);
    EXPECT_NEAR(label.getY(0), fontSize + bordery, EPS);
    EXPECT_EQ(viewport->getTitleAreaSizeX(), 7 * (int)title.length() + 2 * borderx);
    EXPECT_EQ(viewport->getTitleAreaSizeY(), fontSize + 2 * bordery);
    delete set;
}
