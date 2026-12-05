#ifndef __PROGRESS_MONITOR_PAINTER__
#define __PROGRESS_MONITOR_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class GizmoPrimitiveSink;
class ProgressMonitor;

/**
Presentation of a `ProgressMonitor` as a bar, shared by every adapter that
draws it: a frame in `FRAME_COLOR`, its interior (`FRAME_BORDER` inside it)
in `BACKGROUND_COLOR` and, over the interior, the bar in `BAR_COLOR`, as long
as the percent of the monitor.
*/
class ProgressMonitorPainter {
private:
    ProgressMonitorPainter();

    static void addRectangle(GizmoPrimitiveSink* out, double x0, double y0,
                             double xSize, double ySize, double border,
                             const ColorRgb& color);

public:
    static const ColorRgb FRAME_COLOR;
    static const ColorRgb BACKGROUND_COLOR;
    static const ColorRgb BAR_COLOR;
    /// Width of the frame, in the units of the area of the bar
    static constexpr double FRAME_BORDER = 0.05;

    /**
    Adds the three rectangles of the bar, in that order, over the plane z = 0.
    @param out sink receiving the polygons
    @param monitor monitor whose percent is presented
    @param x0 left of the area of the bar
    @param y0 bottom of the area of the bar
    @param xSize width of the area of the bar
    @param ySize height of the area of the bar
    */
    static void paint(GizmoPrimitiveSink* out, ProgressMonitor* monitor,
                      double x0, double y0, double xSize, double ySize);
};

#endif
