#include "vsdk/toolkit/render/doom/DoomMapVertexPainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double DoomMapVertexPainter::BOX_SIZE;
constexpr double DoomMapVertexPainter::MINIMUM_BOX_PIXELS;
constexpr double DoomMapVertexPainter::POINT_SIZE;
constexpr double DoomMapVertexPainter::EMPHASIZED_POINT_SIZE;
constexpr double DoomMapVertexPainter::LINE_WIDTH;
constexpr double DoomMapVertexPainter::EMPHASIZED_LINE_WIDTH;
constexpr int DoomMapVertexPainter::FONT_SIZE;
constexpr int DoomMapVertexPainter::EMPHASIZED_FONT_SIZE;
constexpr double DoomMapVertexPainter::LABEL_GAP;
constexpr int DoomMapVertexPainter::NOTE_FONT_SIZE;
constexpr double DoomMapVertexPainter::NOTE_GAP;
constexpr double DoomMapVertexPainter::POINT_DEPTH_BIAS;
constexpr double DoomMapVertexPainter::LINE_DEPTH_BIAS;

double DoomMapVertexPainter::getBoxSize(const Camera& camera)
{
    if ( camera.getProjectionMode() != Camera::PROJECTION_MODE_ORTHOGONAL ) {
        return BOX_SIZE;
    }
    const double unitsPerPixel = 2.0 / (camera.getOrthogonalZoom() *
        java::Math::max(1.0, camera.getViewportYSize()));
    return java::Math::max(BOX_SIZE, MINIMUM_BOX_PIXELS * unitsPerPixel);
}

void DoomMapVertexPainter::paintBox(Gizmo3DDrawList* out,
                                    const DoomMapVertexColumn& column,
                                    double boxSize, bool emphasized)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double half = boxSize / 2.0;
    const double x = column.getPosition().x();
    const double y = column.getPosition().y();
    const double width = emphasized ? EMPHASIZED_LINE_WIDTH : LINE_WIDTH;
    double cornerX[4];
    double cornerY[4];

    cornerX[0] = cornerX[3] = x - half;
    cornerX[1] = cornerX[2] = x + half;
    cornerY[0] = cornerY[1] = y - half;
    cornerY[2] = cornerY[3] = y + half;
    for ( int i = 0; i < 4; i++ ) {
        const int next = (i + 1) % 4;
        const Vector3Dd low(cornerX[i], cornerY[i], column.getLowest());
        const Vector3Dd high(cornerX[i], cornerY[i], column.getHighest());
        out->addSegment(low, Vector3Dd(cornerX[next], cornerY[next],
            column.getLowest()), white, width, LINE_DEPTH_BIAS);
        out->addSegment(high, Vector3Dd(cornerX[next], cornerY[next],
            column.getHighest()), white, width, LINE_DEPTH_BIAS);
        out->addSegment(low, high, white, width, LINE_DEPTH_BIAS);
    }
}

void DoomMapVertexPainter::paintPoints(Gizmo3DDrawList* out,
                                       const DoomMapVertexColumn& column,
                                       bool emphasized)
{
    const ColorRgb red(1.0, 0.0, 0.0);

    for ( int i = 0; i < column.getHeightCount(); i++ ) {
        out->addPoint(Vector3Dd(column.getPosition().x(),
            column.getPosition().y(), column.getHeight(i)), red,
            emphasized ? EMPHASIZED_POINT_SIZE : POINT_SIZE,
            POINT_DEPTH_BIAS);
    }
}

void DoomMapVertexPainter::paintLabel(Gizmo2DDrawList* out,
                                      const DoomMapVertexColumn& column,
                                      Camera* camera, double boxSize,
                                      bool emphasized)
{
    const Vector3Dd top(column.getPosition().x(), column.getPosition().y(),
        column.getHighest());
    Vector3Dd pixel;

    if ( !camera->projectPoint(top, &pixel) ) {
        return;
    }
    double gap = LABEL_GAP;
    if ( camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        gap += boxSize / 2.0 * camera->getOrthogonalZoom() *
            camera->getViewportYSize() / 2.0;
    }
    const java::String text = java::String::valueOf(column.getIndex());
    out->addOverlayLabel(pixel.x() + gap, pixel.y(), text,
        ColorRgb(1.0, 1.0, 1.0),
        emphasized ? EMPHASIZED_FONT_SIZE : FONT_SIZE,
        Gizmo2DDrawList::Alignment::LOWER_LEFT);
}

void DoomMapVertexPainter::paintNote(
    Gizmo2DDrawList* out, const Vector3Dd& position, const java::String& text,
    Camera* camera, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    Vector3Dd pixel;

    if ( !camera->projectPoint(position, &pixel) ) {
        return;
    }
    const double half =
        measurer->getTextWidth(text, NOTE_FONT_SIZE) / 2.0 + NOTE_GAP;
    const double x = java::Math::max(half,
        java::Math::min(camera->getViewportXSize() - half, pixel.x()));
    const double distance =
        NOTE_GAP + measurer->getTextHeight(NOTE_FONT_SIZE) / 2.0;
    const double y = pixel.y() < 2.0 * distance ?
        pixel.y() + distance : pixel.y() - distance;
    out->addOverlayLabel(x, y, text, ColorRgb(1.0, 1.0, 1.0), NOTE_FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}
