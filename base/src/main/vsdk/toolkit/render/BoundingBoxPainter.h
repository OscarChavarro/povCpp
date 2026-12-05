#ifndef __BOUNDING_BOX_PAINTER__
#define __BOUNDING_BOX_PAINTER__

#include "vsdk/toolkit/common/color/ColorRgb.h"

class GizmoPrimitiveSink;

/**
Presentations of a bounding box (as given by `Geometry::getMinMax()`:
minimum x, y, z followed by maximum x, y, z), shared by every adapter that
draws them, as one pixel wide segments in the space of the box:

- Its twelve edges (`paintEdges`), in `EDGES_COLOR`.
- The mark of a selected object (`paintSelectionCorners`): the lines at its
  corners built by `SelectionCorners`, in its default color.

Nothing is added for a missing box.

C++ counterpart of Java's `vsdk.toolkit.render.BoundingBoxPainter`.
*/
class BoundingBoxPainter {
public:
    static const ColorRgb EDGES_COLOR;

    /**
    Adds the edges along x, then along y, then along z.
    @param out sink receiving the segments
    @param minmax the box
    */
    static void paintEdges(GizmoPrimitiveSink* out, const double* minmax);

    /**
    Adds the edges along x, then along y, then along z, with a color and a
    depth bias.
    @param out sink receiving the segments
    @param minmax the box
    @param color color of the edges (i.e.
    `RendererConfiguration::getBoundingVolumeColor()`)
    @param depthBias depth bias of the edges (see
    `GizmoPrimitiveSink::addSegment`)
    */
    static void paintEdges(GizmoPrimitiveSink* out, const double* minmax,
                           const ColorRgb& color, double depthBias);

    /**
    Adds the lines of the corners of the selection mark (see
    `SelectionCorners::buildSegments(const double*)`).
    @param out sink receiving the segments
    @param minmax the box
    */
    static void paintSelectionCorners(GizmoPrimitiveSink* out,
                                      const double* minmax);

    /**
    Adds the lines of the corners of the selection mark, with a depth bias.
    @param out sink receiving the segments
    @param minmax the box
    @param depthBias depth bias of the lines (see
    `GizmoPrimitiveSink::addSegment`)
    */
    static void paintSelectionCorners(GizmoPrimitiveSink* out,
                                      const double* minmax,
                                      double depthBias);

private:
    BoundingBoxPainter();

    static void addEdge(GizmoPrimitiveSink* out, const ColorRgb& color,
                        double depthBias, double ax, double ay, double az,
                        double bx, double by, double bz);
};

#endif
