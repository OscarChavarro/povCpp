#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/ViewportWindowSetManager.h"

/**
C++ port of
`java/base/src/test/vsdk/toolkit/gui/ViewportWindowSetManagerTest.java`.
The layouts of one to five viewport windows over a canvas, the full
viewport mode, and the selection of a view with the pointer.

C++ port note: the manager is not copyable, so `managerWithViews` of Java
adds the views to a manager given by the test.
*/

namespace {

const double EPSILON = 1.0e-12;

void addViews(ViewportWindowSetManager& manager, int n)
{
    int i;
    for ( i = 0; i < n; i++ ) {
        manager.getViews().add(new ViewportWindow());
    }
}

void assertRectangle(const ViewportWindow* view, double startX,
    double startY, double sizeX, double sizeY)
{
    EXPECT_NEAR(view->getViewportStartXPercent(), startX, EPSILON);
    EXPECT_NEAR(view->getViewportStartYPercent(), startY, EPSILON);
    EXPECT_NEAR(view->getViewportSizeXPercent(), sizeX, EPSILON);
    EXPECT_NEAR(view->getViewportSizeYPercent(), sizeY, EPSILON);
}

/**
@return the sum of the areas of the active views
*/
double activeArea(ViewportWindowSetManager& manager)
{
    double area = 0;
    long i;
    for ( i = 0; i < manager.getViews().size(); i++ ) {
        ViewportWindow* view = manager.getViews().get(i);
        if ( view->isActive() ) {
            area += view->getViewportSizeXPercent() * view->getViewportSizeYPercent();
        }
    }
    return area;
}

}

TEST(ViewportWindowSetManagerTest, given_newManager_when_created_then_hasNoViewsAndNoCanvas)
{
    // Action
    ViewportWindowSetManager manager;

    // Assert
    EXPECT_TRUE(manager.getViews().isEmpty());
    EXPECT_EQ(manager.getGlobalViewportXSize(), 0);
    EXPECT_EQ(manager.getGlobalViewportYSize(), 0);
    EXPECT_EQ(manager.getViewOrderStyle(), 0);
    EXPECT_EQ(manager.getSelectedViewIndex(), 0);
    EXPECT_FALSE(manager.isFullViewportScreen());
}

TEST(ViewportWindowSetManagerTest, given_twoViews_when_laidOut_then_theStyleChoosesColumnsOrRowsAndWrapsAround)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 2);
    int styles[] = {0, 1, 2, 3, -1};
    bool columns[] = {true, false, true, false, false};
    int i;

    for ( i = 0; i < 5; i++ ) {
        // Action
        manager.setViewOrderStyle(styles[i]);
        manager.updateLayout();

        // Assert
        if ( columns[i] ) {
            assertRectangle(manager.getViews().get(0), 0, 0, 0.5, 1);
            assertRectangle(manager.getViews().get(1), 0.5, 0, 0.5, 1);
        }
        else {
            assertRectangle(manager.getViews().get(0), 0, 0.5, 1, 0.5);
            assertRectangle(manager.getViews().get(1), 0, 0, 1, 0.5);
        }
    }
}

TEST(ViewportWindowSetManagerTest, given_threeOrFourViews_when_laidOutWithEachStyle_then_theyCoverTheCanvas)
{
    // 1. Arrange
    int counts[] = {3, 4};
    int styles[] = {6, 5};
    int c;
    int style;

    for ( c = 0; c < 2; c++ ) {
        ViewportWindowSetManager manager;
        addViews(manager, counts[c]);
        for ( style = 0; style < styles[c]; style++ ) {
            // Action
            manager.setViewOrderStyle(style);
            manager.updateLayout();

            // Assert
            EXPECT_EQ(manager.countActiveViews(), counts[c]);
            EXPECT_NEAR(activeArea(manager), 1.0, EPSILON);
        }
    }
}

TEST(ViewportWindowSetManagerTest, given_fourViews_when_laidOutWithTheFirstStyle_then_theSecondViewIsTheLargeOne)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 4);
    manager.setViewOrderStyle(5);

    // Action
    manager.updateLayout();

    // Assert
    assertRectangle(manager.getViews().get(0), 0, 0, 1.0/3.0, 1.0/3.0);
    assertRectangle(manager.getViews().get(1), 1.0/3.0, 0, 2.0/3.0, 1);
    assertRectangle(manager.getViews().get(2), 0, 2.0/3.0, 1.0/3.0, 1.0/3.0);
    assertRectangle(manager.getViews().get(3), 0, 1.0/3.0, 1.0/3.0, 1.0/3.0);
}

TEST(ViewportWindowSetManagerTest, given_oneOrFiveViews_when_laidOut_then_theFirstViewCoversTheCanvas)
{
    // 1. Arrange
    ViewportWindowSetManager one;
    ViewportWindowSetManager five;
    addViews(one, 1);
    addViews(five, 5);
    five.getViews().get(0)->setViewportSizeXPercent(0.5);

    // Action
    one.updateLayout();
    five.updateLayout();

    // Assert
    assertRectangle(one.getViews().get(0), 0, 0, 1, 1);
    assertRectangle(five.getViews().get(0), 0, 0, 1, 1);
}

TEST(ViewportWindowSetManagerTest, given_noViews_when_laidOut_then_nothingChanges)
{
    // 1. Arrange
    ViewportWindowSetManager manager;

    // Action
    manager.updateLayout();

    // Assert
    EXPECT_EQ(manager.getSelectedViewIndex(), 0);
    EXPECT_EQ(manager.countActiveViews(), 0);
}

TEST(ViewportWindowSetManagerTest, given_severalSelectedViews_when_laidOut_then_onlyTheFirstOneStaysSelected)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 3);
    manager.getViews().get(0)->setSelected(false);

    // Action
    manager.updateLayout();

    // Assert
    EXPECT_EQ(manager.getSelectedViewIndex(), 1);
    EXPECT_FALSE(manager.getViews().get(0)->getSelected());
    EXPECT_TRUE(manager.getViews().get(1)->getSelected());
    EXPECT_FALSE(manager.getViews().get(2)->getSelected());
}

TEST(ViewportWindowSetManagerTest, given_noSelectedView_when_laidOut_then_theFirstOneIsSelected)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 2);
    manager.getViews().get(0)->setSelected(false);
    manager.getViews().get(1)->setSelected(false);
    manager.setSelectedViewIndex(1);

    // Action
    manager.updateLayout();

    // Assert
    EXPECT_EQ(manager.getSelectedViewIndex(), 0);
    EXPECT_TRUE(manager.getViews().get(0)->getSelected());
}

TEST(ViewportWindowSetManagerTest, given_fullViewportMode_when_laidOut_then_onlyTheSelectedViewIsActiveAndCoversTheCanvas)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 3);
    manager.setSelectedViewIndex(2);
    manager.setFullViewportScreen(true);

    // Action
    manager.updateLayout();

    // Assert
    EXPECT_TRUE(manager.isFullViewportScreen());
    EXPECT_EQ(manager.getSelectedViewIndex(), 2);
    EXPECT_EQ(manager.countActiveViews(), 1);
    EXPECT_TRUE(manager.getViews().get(2)->isActive());
    EXPECT_TRUE(manager.getViews().get(2)->getSelected());
    EXPECT_FALSE(manager.getViews().get(0)->getSelected());
    assertRectangle(manager.getViews().get(2), 0, 0, 1, 1);

    // Action
    manager.toogleFullViewportScreen();
    manager.updateLayout();

    // Assert
    EXPECT_FALSE(manager.isFullViewportScreen());
    EXPECT_EQ(manager.countActiveViews(), 3);
    EXPECT_EQ(manager.getSelectedViewIndex(), 2);
}

TEST(ViewportWindowSetManagerTest, given_twoColumns_when_pointingAtThem_then_findsTheViewUnderThePointer)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 2);
    manager.setGlobalViewportXSize(200);
    manager.setGlobalViewportYSize(100);
    manager.updateLayout();

    // Action
    ViewportWindow* right = manager.getSelectedViewFromPointerPosition(150, 30, false);
    int unchangedIndex = manager.getSelectedViewIndex();
    ViewportWindow* left = manager.getSelectedViewFromPointerPosition(20, 80, true);
    ViewportWindow* outside = manager.getSelectedViewFromPointerPosition(300, 50, false);

    // Assert
    EXPECT_EQ(right, manager.getViews().get(1));
    EXPECT_EQ(unchangedIndex, 0);
    EXPECT_EQ(left, manager.getViews().get(0));
    EXPECT_EQ(outside, nullptr);

    // Action
    ViewportWindow* selected = manager.getSelectedViewFromPointerPosition(150, 30, true);

    // Assert
    EXPECT_EQ(selected, manager.getViews().get(1));
    EXPECT_EQ(manager.getSelectedViewIndex(), 1);
    EXPECT_FALSE(manager.getViews().get(0)->getSelected());
    EXPECT_TRUE(manager.getViews().get(1)->getSelected());
}

TEST(ViewportWindowSetManagerTest, given_inactiveView_when_pointingAtIt_then_itIsNotFound)
{
    // 1. Arrange
    ViewportWindowSetManager manager;
    addViews(manager, 2);
    manager.setGlobalViewportXSize(200);
    manager.setGlobalViewportYSize(100);
    manager.updateLayout();
    manager.getViews().get(1)->setActive(false);

    // Action
    ViewportWindow* found = manager.getSelectedViewFromPointerPosition(150, 30, true);

    // Assert
    EXPECT_EQ(found, nullptr);
    EXPECT_FALSE(manager.getViews().get(1)->getSelected());
    EXPECT_EQ(manager.countActiveViews(), 1);
}
