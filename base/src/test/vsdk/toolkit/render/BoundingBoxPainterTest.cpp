#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"
#include "vsdk/toolkit/render/SelectionCorners.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
C++ counterpart of Java's `BoundingBoxPainterTest`.
*/
namespace {

const double EPS = 1.0e-9;
const double BOX[6] = {-1, -2, -3, 3, 2, 1};

}

TEST(BoundingBoxPainterTest, given_box_when_edgesPainted_then_areTwelveAxisAlignedEdgesOfItsSides)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    // Action
    BoundingBoxPainter::paintEdges(&list, BOX);

    // Assert
    ASSERT_EQ(list.getPrimitives().size(), 1);
    const Gizmo3DDrawList::Primitive& edges = list.getPrimitives().get(0);
    EXPECT_EQ(edges.getNumberOfVertices(), 12 * 2);
    EXPECT_EQ(edges.getLineWidth(), 1.0);
    EXPECT_EQ(edges.getColor(0).distance(BoundingBoxPainter::EDGES_COLOR), 0.0);
    double sides[3] = {4, 4, 4};
    for ( int i = 0; i < 12; i++ ) {
        Vector3Dd d = edges.getVertex(2*i + 1).subtract(edges.getVertex(2*i));
        int axis = i / 4;
        double components[3] = {d.x(), d.y(), d.z()};
        EXPECT_NEAR(d.length(), sides[axis], EPS);
        EXPECT_NEAR(components[axis], sides[axis], EPS);
    }
}

TEST(BoundingBoxPainterTest, given_box_when_selectionCornersPainted_then_areTheSegmentsOfSelectionCorners)
{
    // 1. Arrange
    Gizmo3DDrawList list;
    java::ArrayList<Vector3Dd> segments = SelectionCorners::buildSegments(BOX);

    // Action
    BoundingBoxPainter::paintSelectionCorners(&list, BOX);

    // Assert
    const Gizmo3DDrawList::Primitive& corners = list.getPrimitives().get(0);
    EXPECT_EQ(corners.getNumberOfVertices(), segments.size());
    EXPECT_EQ(corners.getColor(0).distance(SelectionCorners::getDefaultColor()), 0.0);
    for ( long i = 0; i < segments.size(); i++ ) {
        EXPECT_NEAR(corners.getVertex(i).subtract(segments.get(i)).length(), 0, EPS);
    }
}

TEST(BoundingBoxPainterTest, given_missingOrIncompleteBox_when_painted_then_addsNothing)
{
    // 1. Arrange
    Gizmo3DDrawList list;

    // Action
    BoundingBoxPainter::paintEdges(&list, nullptr);
    BoundingBoxPainter::paintSelectionCorners(&list, nullptr);

    // Assert
    EXPECT_TRUE(list.getPrimitives().isEmpty());
}
