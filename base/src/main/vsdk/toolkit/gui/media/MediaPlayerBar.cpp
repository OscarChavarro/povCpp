#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"

constexpr int MediaPlayerBar::STOPPED;
constexpr int MediaPlayerBar::PLAYING;
constexpr int MediaPlayerBar::PAUSED;
constexpr int MediaPlayerBar::NONE;
constexpr int MediaPlayerBar::PLAY_PAUSE;
constexpr int MediaPlayerBar::STOP;
constexpr int MediaPlayerBar::TRACK;
constexpr int MediaPlayerBar::KNOB;
constexpr int MediaPlayerBar::BASE;
constexpr double MediaPlayerBar::VIEW_ELEVATION;
constexpr int MediaPlayerBar::PANEL_HEIGHT;
constexpr double MediaPlayerBar::PANEL_HEIGHT_PART;
constexpr int MediaPlayerBar::TEXT_SPACE;
constexpr int MediaPlayerBar::MARGIN;
constexpr double MediaPlayerBar::FILL;
constexpr double MediaPlayerBar::PLATE_LENGTH;
constexpr double MediaPlayerBar::PLATE_DEPTH;
constexpr double MediaPlayerBar::PLATE_THICKNESS;
constexpr double MediaPlayerBar::BUTTON_HEIGHT;
constexpr double MediaPlayerBar::PRESSED_DEPTH;
constexpr double MediaPlayerBar::PLAY_PAUSE_CENTER;
constexpr double MediaPlayerBar::BUTTON_HALF_WIDTH;
constexpr double MediaPlayerBar::TRACK_START;
constexpr double MediaPlayerBar::TRACK_END;
constexpr double MediaPlayerBar::TRACK_WIDTH;
constexpr double MediaPlayerBar::TRACK_HEIGHT;
constexpr double MediaPlayerBar::PLAYED_HEIGHT;
constexpr double MediaPlayerBar::KNOB_RADIUS;
constexpr double MediaPlayerBar::KNOB_HEIGHT;
constexpr double MediaPlayerBar::STOP_CENTER;
constexpr int MediaPlayerBar::KNOB_SIDES;
constexpr double MediaPlayerBar::CAMERA_DISTANCE;

MediaPlayerBar::MediaPlayerBar()
    : scene(new SimpleScene()), camera(new Camera()),
      light(new PointLight(Vector3Dd(), ColorRgb(1.0, 1.0, 1.0))), quality(), bodies(), parts(), playBody(nullptr),
      pauseBodies(), playedBody(nullptr), knobBody(nullptr), title(), duration(0.0), position(0.0), state(STOPPED),
      hoveredPart(NONE), pressedPart(NONE), scrubbing(false), surfaceWidth(1), surfaceHeight(1), panelX(0),
      panelY(0), panelWidth(1), panelHeight(1)
{
    camera->setProjectionMode(Camera::PROJECTION_MODE_ORTHOGONAL);
    scene->addCamera(camera);
    scene->setActiveCameraIndex(0);
    scene->addLight(light);
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
    quality.setSurfaces(true);
    quality.setWires(false);
    quality.setTexture(false);

    addBody(box(0.0, -PLATE_DEPTH / 2.0, -PLATE_THICKNESS, PLATE_LENGTH, PLATE_DEPTH, PLATE_THICKNESS), BASE);
    java::ArrayList<Vector3Dd> triangle;
    triangle.add(Vector3Dd(PLAY_PAUSE_CENTER - 0.7, -0.8, 0.0));
    triangle.add(Vector3Dd(PLAY_PAUSE_CENTER + 0.7, 0.0, 0.0));
    triangle.add(Vector3Dd(PLAY_PAUSE_CENTER - 0.7, 0.8, 0.0));
    playBody = addBody(PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(triangle, BUTTON_HEIGHT),
        PLAY_PAUSE);
    pauseBodies.add(addBody(box(PLAY_PAUSE_CENTER - 0.65, -0.8, 0.0, 0.45, 1.6, BUTTON_HEIGHT), PLAY_PAUSE));
    pauseBodies.add(addBody(box(PLAY_PAUSE_CENTER + 0.2, -0.8, 0.0, 0.45, 1.6, BUTTON_HEIGHT), PLAY_PAUSE));
    addBody(box(TRACK_START, -TRACK_WIDTH / 2.0, 0.0, TRACK_END - TRACK_START, TRACK_WIDTH, TRACK_HEIGHT), TRACK);
    playedBody = addBody(box(0.0, -TRACK_WIDTH / 2.0, 0.0, 1.0, TRACK_WIDTH, PLAYED_HEIGHT), TRACK);
    knobBody = addBody(PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(
        circle(KNOB_RADIUS, KNOB_SIDES), KNOB_HEIGHT), KNOB);
    addBody(box(STOP_CENTER - 0.7, -0.7, 0.0, 1.4, 1.4, BUTTON_HEIGHT), STOP);

    reshape(640, 480);
    updateScene();
}

MediaPlayerBar::~MediaPlayerBar()
{
    delete scene;
}

SimpleBody* MediaPlayerBar::addBody(PolyhedralBoundedSolid* solid, int part)
{
    SimpleBody* body = new SimpleBody();
    body->setGeometry(solid);
    bodies.add(body);
    parts.add(part);
    scene->addBody(body);
    return body;
}

PolyhedralBoundedSolid* MediaPlayerBar::box(double x, double y, double z, double length, double depth, double height)
{
    java::ArrayList<Vector3Dd> outline;
    outline.add(Vector3Dd(x, y, z));
    outline.add(Vector3Dd(x + length, y, z));
    outline.add(Vector3Dd(x + length, y + depth, z));
    outline.add(Vector3Dd(x, y + depth, z));
    return PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(outline, height);
}

java::ArrayList<Vector3Dd> MediaPlayerBar::circle(double radius, int sides)
{
    java::ArrayList<Vector3Dd> outline;
    for ( int i = 0; i < sides; i++ ) {
        const double angle = 2.0 * java::Math::PI * i / sides;
        outline.add(Vector3Dd(radius * java::Math::cos(angle), radius * java::Math::sin(angle), 0.0));
    }
    return outline;
}

int MediaPlayerBar::getBodyCount() const
{
    return static_cast<int>(bodies.size());
}

SimpleBody* MediaPlayerBar::getBody(int index) const
{
    return bodies.get(index);
}

java::ArrayList<SimpleBody*> MediaPlayerBar::getVisibleBodies() const
{
    java::ArrayList<SimpleBody*> visible;
    for ( int i = 0; i < bodies.size(); i++ ) {
        if ( isBodyVisible(i) ) {
            visible.add(bodies.get(i));
        }
    }
    return visible;
}

int MediaPlayerBar::getPartOf(int index) const
{
    return parts.get(index);
}

bool MediaPlayerBar::isBodyVisible(int index) const
{
    const SimpleBody* body = bodies.get(index);
    if ( body == playBody ) {
        return state != PLAYING;
    }
    for ( int i = 0; i < pauseBodies.size(); i++ ) {
        if ( pauseBodies.get(i) == body ) {
            return state == PLAYING;
        }
    }
    return true;
}

void MediaPlayerBar::setTitle(const java::String& inTitle)
{
    title = inTitle;
}

void MediaPlayerBar::setDuration(double inDuration)
{
    duration = java::Math::max(0.0, inDuration);
    setPosition(position);
}

void MediaPlayerBar::setPosition(double inPosition)
{
    position = java::Math::max(0.0, java::Math::min(duration, inPosition));
    updateScene();
}

void MediaPlayerBar::setState(int inState)
{
    state = inState;
    updateScene();
}

void MediaPlayerBar::reshape(int inSurfaceWidth, int inSurfaceHeight)
{
    surfaceWidth = java::Math::max(1, inSurfaceWidth);
    surfaceHeight = java::Math::max(1, inSurfaceHeight);
    placeCamera();
    double halfWidth = 0.0;
    double halfHeight = 0.0;
    sceneExtent(&halfWidth, &halfHeight);
    panelHeight = static_cast<int>(java::Math::max(1.0,
        java::Math::min(static_cast<double>(PANEL_HEIGHT), surfaceHeight * PANEL_HEIGHT_PART)));
    panelWidth = static_cast<int>(java::Math::max(1.0,
        java::Math::min(static_cast<double>(surfaceWidth - 2 * MARGIN - TEXT_SPACE),
                        java::Math::floor(panelHeight * halfWidth / halfHeight + 0.5))));
    panelX = java::Math::max(0, (surfaceWidth - panelWidth - TEXT_SPACE) / 2);
    panelY = surfaceHeight - MARGIN - panelHeight;
    camera->updateViewportResize(panelWidth, panelHeight);
    const double aspect = static_cast<double>(panelWidth) / static_cast<double>(panelHeight);
    camera->setOrthogonalZoom(FILL / java::Math::max(halfHeight, halfWidth / aspect));
}

bool MediaPlayerBar::contains(double x, double y) const
{
    return x >= panelX && x < panelX + panelWidth && y >= panelY && y < panelY + panelHeight;
}

void MediaPlayerBar::placeCamera()
{
    const double elevation = java::Math::toRadians(VIEW_ELEVATION);
    const Vector3Dd center(PLATE_LENGTH / 2.0, 0.0, 0.0);
    const Vector3Dd towardsCamera(0.0, -java::Math::cos(elevation), java::Math::sin(elevation));
    camera->setPosition(center.add(towardsCamera.multiply(CAMERA_DISTANCE)));
    camera->setUpDirect(Vector3Dd(0.0, 0.0, 1.0));
    camera->setFocusedPositionMaintainingOrthogonality(center);
    camera->setNearPlaneDistance(1.0);
    camera->setFarPlaneDistance(2.0 * CAMERA_DISTANCE);
    light->setPosition(center.add(Vector3Dd(-CAMERA_DISTANCE / 2.0, -CAMERA_DISTANCE, CAMERA_DISTANCE * 2.0)));
}

void MediaPlayerBar::sceneExtent(double* halfWidth, double* halfHeight) const
{
    const Vector3Dd center(PLATE_LENGTH / 2.0, 0.0, 0.0);
    const Vector3Dd left = camera->getLeft();
    const Vector3Dd up = camera->getUp();
    *halfWidth = 0.0;
    *halfHeight = 0.0;
    for ( int i = 0; i < 8; i++ ) {
        const Vector3Dd corner = Vector3Dd((i & 1) == 0 ? 0.0 : PLATE_LENGTH,
            (i & 2) == 0 ? -PLATE_DEPTH / 2.0 : PLATE_DEPTH / 2.0,
            (i & 4) == 0 ? -PLATE_THICKNESS : KNOB_HEIGHT).subtract(center);
        *halfWidth = java::Math::max(*halfWidth, java::Math::abs(corner.dotProduct(left)));
        *halfHeight = java::Math::max(*halfHeight, java::Math::abs(corner.dotProduct(up)));
    }
}

Ray MediaPlayerBar::rayAt(double x, double y) const
{
    const double viewX = x - panelX;
    const double viewY = y - panelY;
    return CameraRaySampler(*camera).generateRay(viewX, viewY);
}

int MediaPlayerBar::pickPart(double x, double y) const
{
    if ( !contains(x, y) ) {
        return NONE;
    }
    const Ray ray = rayAt(x, y);
    int nearestPart = NONE;
    double nearest = java::Double::MAX_VALUE;
    for ( int i = 0; i < bodies.size(); i++ ) {
        if ( !isBodyVisible(i) ) {
            continue;
        }
        RayHit hit(RayHit::DETAIL_NONE, true);
        if ( bodies.get(i)->doIntersectionFirstHit(ray, &hit) && hit.getHitDistance() < nearest ) {
            nearest = hit.getHitDistance();
            nearestPart = parts.get(i);
        }
    }
    if ( nearestPart == BASE ) {
        return controlOfPlateAt(ray.getOrigin().x() + ray.getDirection().x() * nearest);
    }
    return nearestPart;
}

int MediaPlayerBar::controlOfPlateAt(double x)
{
    if ( java::Math::abs(x - PLAY_PAUSE_CENTER) <= BUTTON_HALF_WIDTH ) {
        return PLAY_PAUSE;
    }
    if ( java::Math::abs(x - STOP_CENTER) <= BUTTON_HALF_WIDTH ) {
        return STOP;
    }
    if ( x >= TRACK_START - KNOB_RADIUS && x <= TRACK_END + KNOB_RADIUS ) {
        return TRACK;
    }
    return BASE;
}

double MediaPlayerBar::positionAt(double x, double y) const
{
    const InfinitePlane top(Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(0.0, 0.0, TRACK_HEIGHT));
    RayHit hit(RayHit::DETAIL_NONE, true);
    const Ray ray = rayAt(x, y);
    if ( !top.doIntersectionFirstHit(ray, &hit) ) {
        return -1.0;
    }
    const double along = ray.getOrigin().x() + ray.getDirection().x() * hit.getHitDistance();
    const double fraction =
        java::Math::max(0.0, java::Math::min(1.0, (along - TRACK_START) / (TRACK_END - TRACK_START)));
    return fraction * duration;
}

int MediaPlayerBar::press(double x, double y)
{
    pressedPart = pickPart(x, y);
    scrubbing = pressedPart == TRACK || pressedPart == KNOB;
    if ( scrubbing ) {
        scrub(x, y);
    }
    updateScene();
    return pressedPart;
}

bool MediaPlayerBar::drag(double x, double y)
{
    return scrubbing && scrub(x, y);
}

bool MediaPlayerBar::scrub(double x, double y)
{
    const double at = positionAt(x, y);
    if ( at < 0.0 || at == position ) {
        return false;
    }
    setPosition(at);
    return true;
}

int MediaPlayerBar::release(double x, double y)
{
    const int pressed = pressedPart;
    const bool wasScrubbing = scrubbing;
    pressedPart = NONE;
    scrubbing = false;
    // The button rises before the pointer is checked against it
    updateScene();
    hoveredPart = pickPart(x, y);
    updateScene();
    if ( wasScrubbing ) {
        return pressed;
    }
    if ( (pressed == PLAY_PAUSE || pressed == STOP) && hoveredPart == pressed ) {
        return pressed;
    }
    return NONE;
}

bool MediaPlayerBar::hover(double x, double y)
{
    const int part = pickPart(x, y);
    if ( part == hoveredPart ) {
        return false;
    }
    hoveredPart = part;
    updateScene();
    return true;
}

ColorRgb MediaPlayerBar::getColor(int part) const
{
    ColorRgb color;
    switch ( part ) {
        case PLAY_PAUSE:
            color = state == PAUSED ? ColorRgb(1.0, 0.7, 0.1) : ColorRgb(0.8, 0.8, 0.83);
            break;
        case STOP:
            color = ColorRgb(0.85, 0.25, 0.2);
            break;
        case TRACK:
            color = ColorRgb(0.25, 0.25, 0.3);
            break;
        case KNOB:
            color = ColorRgb(1.0, 1.0, 1.0);
            break;
        default:
            color = ColorRgb(0.12, 0.12, 0.15);
            break;
    }
    if ( part != BASE && (part == hoveredPart || part == pressedPart) ) {
        color = ColorRgb(java::Math::min(1.0, color.r() * 0.6 + 0.4), java::Math::min(1.0, color.g() * 0.6 + 0.4),
            java::Math::min(1.0, color.b() * 0.6 + 0.4));
    }
    return color;
}

SimpleMaterial* MediaPlayerBar::materialOf(const ColorRgb& color)
{
    return new SimpleMaterial("mediaPlayerBar", color.multiply(0.45), color, ColorRgb(0.0, 0.0, 0.0), false, 0.0,
        0.0, 1.0, 1.0);
}

void MediaPlayerBar::updateScene()
{
    if ( knobBody == nullptr ) {
        return;
    }
    const double fraction = duration > 0.0 ? position / duration : 0.0;
    const double knobX = TRACK_START + fraction * (TRACK_END - TRACK_START);
    knobBody->setPosition(Vector3Dd(knobX, 0.0, 0.0));
    playedBody->setPosition(Vector3Dd(TRACK_START, 0.0, 0.0));
    playedBody->setScale(Vector3Dd(java::Math::max(1.0e-3, knobX - TRACK_START), 1.0, 1.0));
    for ( int i = 0; i < bodies.size(); i++ ) {
        const int part = parts.get(i);
        SimpleBody* body = bodies.get(i);
        if ( part == PLAY_PAUSE || part == STOP ) {
            body->setPosition(Vector3Dd(0.0, 0.0, part == pressedPart ? -PRESSED_DEPTH : 0.0));
        }
        body->setMaterial(materialOf(body == playedBody ? ColorRgb(0.0, 0.8, 1.0) : getColor(part)));
    }
}

java::String MediaPlayerBar::formatTime(double seconds)
{
    const int hundredths = static_cast<int>(java::Math::floor(java::Math::max(0.0, seconds) * 100.0 + 0.5));
    const int rest = hundredths % 6000;
    const int wholeSeconds = rest / 100;
    const int fraction = rest % 100;
    return java::String::valueOf(hundredths / 6000) + ":" + (wholeSeconds < 10 ? "0" : "") +
        java::String::valueOf(wholeSeconds) + "." + (fraction < 10 ? "0" : "") + java::String::valueOf(fraction);
}
