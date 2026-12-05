#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/ViewportWindowSetManager.h"

namespace {

const double THIRD = 1.0 / 3.0;
const double TWO_THIRDS = 2.0 / 3.0;

/**
Arrangements of two views: for each style, the start x, start y, size x and
size y of each view
*/
const double LAYOUTS_2[2 * 2][4] = {
    {0, 0, 0.5, 1}, {0.5, 0, 0.5, 1},
    {0, 0.5, 1, 0.5}, {0, 0, 1, 0.5}
};

/** Arrangements of three views, as `LAYOUTS_2` */
const double LAYOUTS_3[6 * 3][4] = {
    {0, 0, 0.5, 0.5}, {0, 0.5, 0.5, 0.5}, {0.5, 0, 0.5, 1},
    {0, 0, 0.5, 1}, {0.5, 0, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5},
    {0, 0, 0.5, 0.5}, {0.5, 0, 0.5, 0.5}, {0, 0.5, 1, 0.5},
    {0, 0, 1, 0.5}, {0, 0.5, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5},
    {0, 0, THIRD, 1}, {THIRD, 0, THIRD, 1}, {TWO_THIRDS, 0, THIRD, 1},
    {0, 0, 1, THIRD}, {0, THIRD, 1, THIRD}, {0, TWO_THIRDS, 1, THIRD}
};

/** Arrangements of four views, as `LAYOUTS_2` */
const double LAYOUTS_4[5 * 4][4] = {
    {0, 0, THIRD, THIRD}, {THIRD, 0, TWO_THIRDS, 1},
    {0, TWO_THIRDS, THIRD, THIRD}, {0, THIRD, THIRD, THIRD},
    {0, 0, 0.5, 0.5}, {0.5, 0, 0.5, 0.5},
    {0, 0.5, 0.5, 0.5}, {0.5, 0.5, 0.5, 0.5},
    {0, 0, 0.5, 1}, {0.5, 0, 0.5, THIRD},
    {0.5, THIRD, 0.5, THIRD}, {0.5, TWO_THIRDS, 0.5, THIRD},
    {0, 0, THIRD, 0.5}, {THIRD, 0, THIRD, 0.5},
    {TWO_THIRDS, 0, THIRD, 0.5}, {0, 0.5, 1, 0.5},
    {0, 0, 1, 0.5}, {0, 0.5, THIRD, 0.5},
    {THIRD, 0.5, THIRD, 0.5}, {TWO_THIRDS, 0.5, THIRD, 0.5}
};

const double FULL[4] = {0, 0, 1, 1};

}

ViewportWindowSetManager::ViewportWindowSetManager() :
    selectedViewIndex(0), globalViewportXSize(0), globalViewportYSize(0),
    viewOrderStyle(0), fullViewport(false)
{
}

ViewportWindowSetManager::~ViewportWindowSetManager()
{
    for ( long i = 0; i < views.size(); i++ ) {
        delete views.get(i);
    }
}

java::ArrayList<ViewportWindow*>& ViewportWindowSetManager::getViews()
{
    return views;
}

int ViewportWindowSetManager::getViewOrderStyle() const { return viewOrderStyle; }
void ViewportWindowSetManager::setViewOrderStyle(int o) { viewOrderStyle = o; }
bool ViewportWindowSetManager::isFullViewportScreen() const { return fullViewport; }
void ViewportWindowSetManager::setFullViewportScreen(bool val) { fullViewport = val; }
void ViewportWindowSetManager::toogleFullViewportScreen() { fullViewport = !fullViewport; }
int ViewportWindowSetManager::getSelectedViewIndex() const { return selectedViewIndex; }
void ViewportWindowSetManager::setSelectedViewIndex(int i) { selectedViewIndex = i; }
void ViewportWindowSetManager::setGlobalViewportXSize(int x) { globalViewportXSize = x; }
void ViewportWindowSetManager::setGlobalViewportYSize(int y) { globalViewportYSize = y; }
int ViewportWindowSetManager::getGlobalViewportXSize() const { return globalViewportXSize; }
int ViewportWindowSetManager::getGlobalViewportYSize() const { return globalViewportYSize; }

ViewportWindow* ViewportWindowSetManager::getSelectedViewFromPointerPosition(
    int x, int y, bool changeSelection)
{
    ViewportWindow* theView = nullptr;
    double xpercent = ((double)x) / ((double)getGlobalViewportXSize());
    double ypercent = 1 - ((double)y) / ((double)getGlobalViewportYSize());

    for ( long i = 0; i < views.size(); i++ ) {
        ViewportWindow* view = views.get(i);
        bool under = view->isActive() && view->inside(xpercent, ypercent);
        if ( under ) {
            theView = view;
        }
        if ( changeSelection ) {
            view->setSelected(under);
            if ( under ) {
                setSelectedViewIndex((int)i);
            }
        }
    }
    return theView;
}

void ViewportWindowSetManager::place(ViewportWindow* view, const double rectangle[4])
{
    view->setActive(true);
    view->setViewportStartXPercent(rectangle[0]);
    view->setViewportStartYPercent(rectangle[1]);
    view->setViewportSizeXPercent(rectangle[2]);
    view->setViewportSizeYPercent(rectangle[3]);
}

void ViewportWindowSetManager::placeAll(java::ArrayList<ViewportWindow*>& views,
    const double (*layouts)[4], int count, int styles, int style)
{
    // Java's Math.floorMod
    int chosen = ((style % styles) + styles) % styles;
    for ( int i = 0; i < count; i++ ) {
        place(views.get(i), layouts[chosen * count + i]);
    }
}

int ViewportWindowSetManager::keepOneSelected(java::ArrayList<ViewportWindow*>& views)
{
    int selected = -1;
    for ( long i = 0; i < views.size(); i++ ) {
        ViewportWindow* view = views.get(i);
        if ( selected < 0 && view->getSelected() ) {
            selected = (int)i;
        }
        else {
            view->setSelected(false);
        }
    }
    if ( selected < 0 && !views.isEmpty() ) {
        views.get(0)->setSelected(true);
        selected = 0;
    }
    return selected > 0 ? selected : 0;
}

int ViewportWindowSetManager::doLayout(java::ArrayList<ViewportWindow*>& views,
    int selectedForFullScreen, int style)
{
    if ( selectedForFullScreen >= 0 && selectedForFullScreen < views.size() ) {
        for ( long i = 0; i < views.size(); i++ ) {
            ViewportWindow* view = views.get(i);
            bool full = i == selectedForFullScreen;
            view->setActive(full);
            view->setSelected(full);
            if ( full ) {
                place(view, FULL);
            }
        }
        return selectedForFullScreen;
    }

    int selected = keepOneSelected(views);
    switch ( views.size() ) {
      case 0:
        Logger::reportMessage("ViewportWindowSetManager", Logger::WARNING,
            "ViewportWindowSetManager.updateLayout", "No views to order.");
        break;
      case 1:
        place(views.get(0), FULL);
        break;
      case 2:
        placeAll(views, LAYOUTS_2, 2, 2, style);
        break;
      case 3:
        placeAll(views, LAYOUTS_3, 3, 6, style);
        break;
      case 4:
        placeAll(views, LAYOUTS_4, 4, 5, style);
        break;
      default:
        Logger::reportMessage("ViewportWindowSetManager", Logger::WARNING,
            "ViewportWindowSetManager.updateLayout",
            java::String("No layout for ") + java::String::valueOf((int)views.size()) +
            " views, the first one covers the canvas.");
        place(views.get(0), FULL);
        break;
    }
    return selected;
}

void ViewportWindowSetManager::updateLayout()
{
    setSelectedViewIndex(doLayout(views,
        fullViewport ? selectedViewIndex : -1, viewOrderStyle));
}

int ViewportWindowSetManager::countActiveViews() const
{
    int n = 0;
    for ( long i = 0; i < views.size(); i++ ) {
        if ( views.get(i)->isActive() ) {
            n++;
        }
    }
    return n;
}
