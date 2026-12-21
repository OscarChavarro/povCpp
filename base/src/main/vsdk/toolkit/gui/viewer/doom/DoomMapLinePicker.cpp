#include "vsdk/toolkit/gui/viewer/doom/DoomMapLinePicker.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"

constexpr double DoomMapLinePicker::GRAVITY;
constexpr double DoomMapLinePicker::PREFERENCE;
constexpr double DoomMapLinePicker::SAME_PLACE;

DoomMapLinePicker::DoomMapLinePicker(
    const java::ArrayList<DoomMapLineFrame>& inFrames)
    : frames(inFrames), edgeStarts(), edgeEnds(), edgeKinds()
{
}

void DoomMapLinePicker::addSurface(const DoomSurface& surface)
{
    if ( !surface.isFlat() ) {
        return;
    }
    const java::ArrayList<Vector3Dd>& vertices = surface.getVertices();
    const int count = static_cast<int>(vertices.size());
    for ( int i = 0; i < count; i++ ) {
        addEdge(DoomMapLinePick::BSP_EDGE, vertices.get(i),
            vertices.get((i + 1) % count));
    }
    for ( int i = 2; i + 1 < count; i++ ) {
        addEdge(DoomMapLinePick::TRIANGULATION_EDGE, vertices.get(0),
            vertices.get(i));
    }
}

void DoomMapLinePicker::addEdge(int kind, const Vector3Dd& start,
                                const Vector3Dd& end)
{
    for ( int i = 0; i < frames.size(); i++ ) {
        if ( isOnLine(frames.get(i), start) && isOnLine(frames.get(i), end) ) {
            return;
        }
    }
    edgeStarts.add(start);
    edgeEnds.add(end);
    edgeKinds.add(kind);
}

bool DoomMapLinePicker::isOnLine(const DoomMapLineFrame& frame,
                                 const Vector3Dd& point)
{
    const double startX = frame.getStart().getPosition().x();
    const double startY = frame.getStart().getPosition().y();
    const double alongX = frame.getEnd().getPosition().x() - startX;
    const double alongY = frame.getEnd().getPosition().y() - startY;
    const double squaredLength = alongX * alongX + alongY * alongY;
    double t = 0.0;
    if ( squaredLength > 0.0 ) {
        t = ((point.x() - startX) * alongX + (point.y() - startY) * alongY) /
            squaredLength;
        t = java::Math::max(0.0, java::Math::min(1.0, t));
    }
    const double dx = startX + t * alongX - point.x();
    const double dy = startY + t * alongY - point.y();
    return dx * dx + dy * dy < SAME_PLACE * SAME_PLACE;
}

bool DoomMapLinePicker::pick(Camera* camera, double x, double y,
                             DoomMapLinePick* outPick) const
{
    return pickWith(camera, x, y, PREFERENCE, outPick);
}

bool DoomMapLinePicker::pickSide(Camera* camera, double x, double y,
                                 DoomMapLinePick* outPick) const
{
    return pickWith(camera, x, y, GRAVITY, outPick);
}

bool DoomMapLinePicker::pickWith(Camera* camera, double x, double y,
                                 double preference,
                                 DoomMapLinePick* outPick) const
{
    camera->updateVectors();
    const CameraRaySampler sampler(*camera);
    const Ray ray = sampler.generateRay(x, y);
    bool picked = false;
    double nearest = GRAVITY;

    for ( int i = 0; i < frames.size(); i++ ) {
        const DoomMapLineFrame& frame = frames.get(i);
        for ( int j = frame.getHeightCount() - 1; j >= 0; j-- ) {
            const Vector3Dd position = nearestPointOfSegment(ray,
                pointOf(frame.getStart(), j), pointOf(frame.getEnd(), j));
            const double distance = distanceInPixels(sampler, ray, position);
            if ( distance < nearest ) {
                nearest = distance;
                *outPick = DoomMapLinePick(DoomMapLinePick::MAP_LINE,
                    frame.getIndex(), sideOf(frame, position, ray), position);
                picked = true;
            }
        }
    }
    if ( picked ) {
        nearest -= preference;
    }
    for ( int i = 0; i < edgeKinds.size(); i++ ) {
        const Vector3Dd position = nearestPointOfSegment(ray,
            edgeStarts.get(i), edgeEnds.get(i));
        const double distance = distanceInPixels(sampler, ray, position);
        if ( distance < nearest ) {
            nearest = distance;
            *outPick = DoomMapLinePick(edgeKinds.get(i), -1, -1, position);
            picked = true;
        }
    }
    return picked;
}

int DoomMapLinePicker::sideOf(const DoomMapLineFrame& frame,
                              const Vector3Dd& position, const Ray& ray)
{
    const double alongX = frame.getEnd().getPosition().x() -
        frame.getStart().getPosition().x();
    const double alongY = frame.getEnd().getPosition().y() -
        frame.getStart().getPosition().y();
    const Vector3Dd fromRay = position.subtract(ray.getOrigin());
    const Vector3Dd& direction = ray.getDirection();
    double t = fromRay.dotProduct(direction);
    if ( java::Math::abs(direction.z()) > 1.0e-6 ) {
        t = fromRay.z() / direction.z();
    }
    const Vector3Dd away = direction.multiply(t).subtract(fromRay);
    return alongX * away.y() - alongY * away.x() <= 0.0 ? 0 : 1;
}

Vector3Dd DoomMapLinePicker::pointOf(const DoomMapVertexColumn& column,
                                     int height)
{
    return Vector3Dd(column.getPosition().x(), column.getPosition().y(),
        column.getHeight(height));
}

Vector3Dd DoomMapLinePicker::nearestPointOfSegment(const Ray& ray,
                                                   const Vector3Dd& start,
                                                   const Vector3Dd& end)
{
    const Vector3Dd along = end.subtract(start);
    const Vector3Dd fromRay = start.subtract(ray.getOrigin());
    // What the segment moves away from the ray, without its part along the ray
    const Vector3Dd across = along.subtract(
        ray.getDirection().multiply(along.dotProduct(ray.getDirection())));
    const double squaredLength = across.dotProduct(across);
    if ( squaredLength < 1.0e-12 ) {
        return start;
    }
    const double t = java::Math::max(0.0, java::Math::min(1.0,
        -fromRay.dotProduct(across) / squaredLength));
    return start.add(along.multiply(t));
}

double DoomMapLinePicker::distanceInPixels(const CameraRaySampler& sampler,
                                           const Ray& ray,
                                           const Vector3Dd& point)
{
    const double depth =
        point.subtract(sampler.getEyePosition()).dotProduct(sampler.getFront());
    if ( depth <= 0.0 ) {
        return java::Double::MAX_VALUE;
    }
    double unitsPerPixel = sampler.getViewPlaneHeight() /
        java::Math::max(1.0, sampler.getViewportYSize());
    if ( sampler.getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        unitsPerPixel *= depth;
    }
    const Vector3Dd fromRay = point.subtract(ray.getOrigin());
    const double alongRay = fromRay.dotProduct(ray.getDirection());
    return fromRay.subtract(ray.getDirection().multiply(alongRay)).length() /
        unitsPerPixel;
}
