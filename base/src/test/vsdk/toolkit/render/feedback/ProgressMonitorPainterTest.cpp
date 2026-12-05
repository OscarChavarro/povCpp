#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorInRam.h"
#include "vsdk/toolkit/render/feedback/ProgressMonitorPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `ProgressMonitorPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;

}

TEST(ProgressMonitorPainterTest,
     given_monitorAtAQuarter_when_painted_then_isAFrameItsInteriorAndAQuarterBar)
{
    // 1. Arrange
    ProgressMonitorInRam monitor;
    Gizmo3DDrawList list;

    monitor.update(0, 100, 25);

    // Action
    ProgressMonitorPainter::paint(&list, &monitor, 1, 2, 4, 1);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 3);
    const Gizmo3DDrawList::Primitive& frame = list.getPrimitives().get(0);
    const Gizmo3DDrawList::Primitive& interior = list.getPrimitives().get(1);
    const Gizmo3DDrawList::Primitive& bar = list.getPrimitives().get(2);
    EXPECT_EQ(frame.getColor(0).distance(ProgressMonitorPainter::FRAME_COLOR), 0.0);
    EXPECT_EQ(interior.getColor(0).distance(ProgressMonitorPainter::BACKGROUND_COLOR), 0.0);
    EXPECT_EQ(bar.getColor(0).distance(ProgressMonitorPainter::BAR_COLOR), 0.0);
    EXPECT_NEAR(frame.getVertex(0).x(), 1, EPS);
    EXPECT_NEAR(frame.getVertex(2).x(), 5, EPS);
    EXPECT_NEAR(interior.getVertex(0).x(), 1.05, EPS);
    EXPECT_NEAR(interior.getVertex(2).y(), 2.95, EPS);
    // A quarter of the interior width, (4 - 2*0.05)
    EXPECT_NEAR(bar.getVertex(0).x(), 1.05, EPS);
    EXPECT_NEAR(bar.getVertex(2).x() - bar.getVertex(0).x(), 0.25 * 3.9, EPS);
}
