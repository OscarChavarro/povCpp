#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/GizmoSolidTessellator.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
constexpr double ScaleGizmo3DPainter::HANDLE_OPACITY;
constexpr double ScaleGizmo3DPainter::CONTOUR_DEPTH_BIAS;

namespace {
java::ArrayList<Vector3Dd> asList(const Vector3Dd* vertices, int count)
{
    java::ArrayList<Vector3Dd> list;

    for ( int i = 0; i < count; i++ ) {
        list.add(vertices[i]);
    }
    return list;
}
}

ScaleGizmo3DPainter::ScaleGizmo3DPainter()
{
}

void ScaleGizmo3DPainter::paint(GizmoPrimitiveSink* out, ScaleGizmo* gizmo)
{
    if ( out == nullptr || gizmo == nullptr ) {
        return;
    }
    java::ArrayList<SimpleBody*>& elements = gizmo->getElements();

    for ( long i = 0; i < elements.size(); i++ ) {
        SimpleBody* element = elements.get(i);
        Geometry* g = element->getGeometry();
        Matrix4x4d local = GizmoSolidTessellator::localTransform(element);
        Cone* cone = dynamic_cast<Cone*>(g);
        Box* box = dynamic_cast<Box*>(g);

        if ( cone != nullptr ) {
            out->addStrip(GizmoSolidTessellator::buildShaftStrip(local,
                cone->getBottomRadius(), cone->getTopRadius(),
                cone->getHeight()),
                element->getMaterial()->getDiffuse(), 1.0);
        }
        else if ( box != nullptr ) {
            Vector3Dd faces[GizmoSolidTessellator::BOX_NUMBER_OF_FACES][4];
            GizmoSolidTessellator::buildBoxFaceStrips(local, box->getSize(),
                                                      faces);
            for ( int f = 0; f < GizmoSolidTessellator::BOX_NUMBER_OF_FACES;
                  f++ ) {
                out->addStrip(asList(faces[f], 4),
                    element->getMaterial()->getDiffuse(), 1.0);
            }
        }
    }

    java::ArrayList<ScaleGizmo::ContourSegment> segments =
        gizmo->buildContourSegments();
    for ( long i = 0; i < segments.size(); i++ ) {
        const ScaleGizmo::ContourSegment& segment = segments.get(i);
        out->addSegment(segment.start(), segment.end(), segment.color(),
            gizmo->getLineWidth(), CONTOUR_DEPTH_BIAS);
    }

    //- Interior of the handle selected, translucent over everything ------
    for ( int i = 0; i < ScaleGizmo::BAND_GROUPS_COUNT; i++ ) {
        int group = ScaleGizmo::BAND_GROUPS[i];
        if ( gizmo->isBandHighlighted(group) ) {
            Vector3Dd quad[4];
            gizmo->buildBandQuad(group, quad);
            out->addStrip(asList(quad, 4),
                ScaleGizmo::HANDLE_FILL_COLOR, HANDLE_OPACITY);
        }
    }
    if ( gizmo->isUniformHighlighted() ) {
        out->addTriangles(gizmo->buildUniformTriangles(),
            ScaleGizmo::HANDLE_FILL_COLOR, HANDLE_OPACITY);
    }
}
