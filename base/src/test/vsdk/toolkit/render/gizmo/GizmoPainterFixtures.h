#ifndef __GIZMO_PAINTER_FIXTURES__
#define __GIZMO_PAINTER_FIXTURES__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

/*
Shared set up of the tests of the gizmo painters. C++ counterpart of Java's
`GizmoPainterFixtures`; objects are initialized in place, as they are not
copied.
*/
namespace GizmoPainterFixtures {

/**
Makes a perspective camera of a 400 x 400 viewport, looking at the origin
from (5, -6, 4).
*/
inline void initCamera(Camera& camera)
{
    camera.setProjectionMode(Camera::PROJECTION_MODE_PERSPECTIVE);
    camera.updateViewportResize(400, 400);
    camera.setPosition(Vector3Dd(5, -6, 4));
    camera.setFocusedPositionMaintainingOrthogonality(Vector3Dd(0, 0, 0));
    camera.updateVectors();
}

/**
Makes the scaler of a legacy resolution, where the sizes are the designed
ones.
*/
inline void initScaler(ViewportElementScaler& scaler)
{
    scaler.setScreenResolution(640, 480);
}

/**
@return the number of primitives of a kind
*/
inline int count(const Gizmo3DDrawList& list, Gizmo3DDrawList::Kind kind,
                 bool translucent)
{
    const java::ArrayList<Gizmo3DDrawList::Primitive>& primitives =
        list.getPrimitives();
    int n = 0;

    for ( long i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getKind() == kind &&
             primitives.get(i).isTranslucent() == translucent ) {
            n++;
        }
    }
    return n;
}

/**
@return the number of labels of a list
*/
inline int countLabels(const Gizmo2DDrawList& list)
{
    java::ArrayList<Gizmo2DDrawList::Primitive> primitives =
        list.getPrimitivesInDrawingOrder();
    int n = 0;

    for ( long i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getKind() == Gizmo2DDrawList::Kind::LABEL ) {
            n++;
        }
    }
    return n;
}

}

#endif
