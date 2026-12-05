#include "vsdk/toolkit/gui/ViewportWindow.h"

ViewportWindow::ViewportWindow() :
    viewportStartXPercent(0.0), viewportStartYPercent(0.0),
    viewportSizeXPercent(1.0), viewportSizeYPercent(1.0),
    border(2), selected(true), active(true)
{
}

int ViewportWindow::getBorder() const { return border; }
void ViewportWindow::setBorder(int b) { border = b; }
double ViewportWindow::getViewportStartXPercent() const { return viewportStartXPercent; }
double ViewportWindow::getViewportStartYPercent() const { return viewportStartYPercent; }
double ViewportWindow::getViewportSizeXPercent() const { return viewportSizeXPercent; }
double ViewportWindow::getViewportSizeYPercent() const { return viewportSizeYPercent; }

void ViewportWindow::setViewportStartXPercent(double value)
{
    viewportStartXPercent = value;
}

void ViewportWindow::setViewportStartYPercent(double value)
{
    viewportStartYPercent = value;
}

void ViewportWindow::setViewportSizeXPercent(double value)
{
    viewportSizeXPercent = value;
}

void ViewportWindow::setViewportSizeYPercent(double value)
{
    viewportSizeYPercent = value;
}

void ViewportWindow::setSelected(bool val) { selected = val; }
bool ViewportWindow::getSelected() const { return selected; }
bool ViewportWindow::isActive() const { return active; }
void ViewportWindow::setActive(bool val) { active = val; }

bool ViewportWindow::inside(double x, double y) const
{
    return x >= viewportStartXPercent &&
        x <= viewportStartXPercent + viewportSizeXPercent &&
        y >= viewportStartYPercent &&
        y <= viewportStartYPercent + viewportSizeYPercent;
}
