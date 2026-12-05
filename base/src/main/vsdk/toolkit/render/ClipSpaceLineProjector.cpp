#include "vsdk/toolkit/common/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"
#include "vsdk/toolkit/render/HomogeneousClipper.h"

ClipSpaceLineProjector::ClipSpaceLineProjector(const Camera* camera)
    : projection(camera->calculateProjectionMatrix())
{
}

bool ClipSpaceLineProjector::addSegment(Calligraphic2DBuffer* out,
    const Vector3Dd& p0, const Vector3Dd& p1) const
{
    Vector4Dd clipped0;
    Vector4Dd clipped1;

    if ( !HomogeneousClipper::clipSegment(projection.multiply(Vector4Dd(p0)),
             projection.multiply(Vector4Dd(p1)), clipped0, clipped1) ) {
        return false;
    }
    Vector4Dd ndc0 = clipped0.dividedByW();
    Vector4Dd ndc1 = clipped1.dividedByW();
    out->add2DLine(ndc0.x(), ndc0.y(), ndc1.x(), ndc1.y());
    return true;
}

bool ClipSpaceLineProjector::addSegment(Calligraphic2DBuffer* out,
    const Matrix4x4d& transform, const Vector3Dd& p0,
    const Vector3Dd& p1) const
{
    return addSegment(out, transform.multiply(p0), transform.multiply(p1));
}

bool ClipSpaceLineProjector::addPoint(Calligraphic2DBuffer* out,
                                      const Vector3Dd& p) const
{
    Vector4Dd clip = projection.multiply(Vector4Dd(p));

    if ( !HomogeneousClipper::contains(clip) ) {
        return false;
    }
    Vector4Dd ndc = clip.dividedByW();
    out->add2DLine(ndc.x(), ndc.y(), ndc.x(), ndc.y());
    return true;
}
