#ifndef __DOOM_VIEWER_PLAN_VIEW__
#define __DOOM_VIEWER_PLAN_VIEW__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Camera;

/**
The plan view of a map of the Doom engine: an orthogonal camera that looks
straight down, with the north (+Y) up, as the automap of the game shows the
map.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView`.
*/
class DoomViewerPlanView {
public:
    /// The part of the view that the box takes, in the direction in which it fits tighter
    static constexpr double FILL = 0.9;
    /// The distance from the camera to the top of the box and beyond its bottom, in map units
    static constexpr double CLEARANCE = 1000.0;

    /**
    Puts a camera over the center of a box, looking down, with the orthogonal
    zoom that frames the box in the viewport of the camera.
    @param camera the camera to move
    @param minimum the lower corner of the box, in map units
    @param maximum the upper corner of the box, in map units
    */
    static void frame(Camera* camera, const Vector3Dd& minimum,
                      const Vector3Dd& maximum);

private:
    DoomViewerPlanView();
};

#endif
