#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr double DoomLineSideElevationPainter::WIDTH_FRACTION;
constexpr double DoomLineSideElevationPainter::HEIGHT_FRACTION;
constexpr int DoomLineSideElevationPainter::MARGIN;
constexpr double DoomLineSideElevationPainter::FRAME_WIDTH;
constexpr int DoomLineSideElevationPainter::FONT_SIZE;
constexpr int DoomLineSideElevationPainter::NAME_HEIGHT;
constexpr int DoomLineSideElevationPainter::NAME_GAP;
constexpr int DoomLineSideElevationPainter::NAME_STEP;
constexpr const char* DoomLineSideElevationPainter::OPENING;

double DoomLineSideElevationPainter::getScale(
    const DoomLineSideElevation& elevation, int viewportWidth,
    int viewportHeight)
{
    const double byWidth = elevation.getLength() > 0.0 ?
        viewportWidth * WIDTH_FRACTION / elevation.getLength() : 0.0;
    const double byHeight = elevation.getHeight() > 0.0 ?
        viewportHeight * HEIGHT_FRACTION / elevation.getHeight() : byWidth;
    return byWidth < byHeight ? byWidth : byHeight;
}

double DoomLineSideElevationPainter::getLeft(
    const DoomLineSideElevation& elevation, int viewportWidth, double scale)
{
    return viewportWidth - MARGIN - elevation.getLength() * scale;
}

void DoomLineSideElevationPainter::calculateRectangle(
    const DoomLineSideElevation& elevation,
    const DoomLineSideElevationPart& part, int viewportWidth,
    int viewportHeight, double outRectangle[4])
{
    const double scale = getScale(elevation, viewportWidth, viewportHeight);
    const double left = getLeft(elevation, viewportWidth, scale);
    const double top = MARGIN + NAME_HEIGHT;
    outRectangle[0] = left + part.getStart() * scale;
    outRectangle[1] = top + (elevation.getCeiling() - part.getTop()) * scale;
    outRectangle[2] = left + part.getEnd() * scale;
    outRectangle[3] = top + (elevation.getCeiling() - part.getBottom()) * scale;
}

void DoomLineSideElevationPainter::calculateTextureCoordinates(
    const DoomLineSideElevationPart& part, int width, int height, int tic,
    double outCoordinates[4])
{
    const double scroll = part.isScrolling() ? tic % width : 0.0;
    outCoordinates[0] = (part.getFirstColumn() + scroll) / width;
    outCoordinates[1] = 1.0 - part.getTopRow() / height;
    outCoordinates[2] = (part.getLastColumn() + scroll) / width;
    outCoordinates[3] = 1.0 - part.getBottomRow() / height;
}

void DoomLineSideElevationPainter::paintBackground(
    Gizmo2DDrawList* out, const DoomLineSideElevation& elevation,
    int viewportWidth, int viewportHeight)
{
    const double scale = getScale(elevation, viewportWidth, viewportHeight);
    out->addOverlayRectangle(getLeft(elevation, viewportWidth, scale),
        MARGIN + NAME_HEIGHT, elevation.getLength() * scale,
        elevation.getHeight() * scale, ColorRgb(0.0, 0.0, 0.0));
    for ( int i = 0; i < elevation.getParts().size(); i++ ) {
        if ( elevation.getParts().get(i).getImage().isEmpty() ) {
            double r[4];
            calculateRectangle(elevation, elevation.getParts().get(i),
                viewportWidth, viewportHeight, r);
            out->addOverlayRectangle(r[0], r[1], r[2] - r[0], r[3] - r[1],
                ColorRgb(0.35, 0.35, 0.35));
        }
    }
}

void DoomLineSideElevationPainter::paintFrame(
    Gizmo2DDrawList* out, const DoomLineSideElevation& elevation,
    int viewportWidth, int viewportHeight,
    const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const ColorRgb yellow(1.0, 1.0, 0.0);
    const double scale = getScale(elevation, viewportWidth, viewportHeight);
    const double left = getLeft(elevation, viewportWidth, scale);
    const double right = viewportWidth - MARGIN;
    const double top = MARGIN + NAME_HEIGHT;
    const double bottom = top + elevation.getHeight() * scale;
    out->addOverlayLine(left, top, right, top, yellow, FRAME_WIDTH);
    out->addOverlayLine(right, top, right, bottom, yellow, FRAME_WIDTH);
    out->addOverlayLine(right, bottom, left, bottom, yellow, FRAME_WIDTH);
    out->addOverlayLine(left, bottom, left, top, yellow, FRAME_WIDTH);

    const java::String name = getName(elevation);
    const double half = measurer->getTextWidth(name, FONT_SIZE) / 2.0;
    const double center = (left + right) / 2.0;
    out->addOverlayLabel(center + half > right ? right - half : center,
        MARGIN + NAME_HEIGHT / 2.0, name, yellow, FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    double heights[3];
    calculateTextureNameHeights(elevation, scale, heights);
    paintTextureNames(out, elevation, left, heights, measurer);
    if ( elevation.getParts().isEmpty() ) {
        out->addOverlayLabel(center, (top + bottom) / 2.0,
            java::String(OPENING), yellow, FONT_SIZE,
            Gizmo2DDrawList::Alignment::CENTER);
    }
}

void DoomLineSideElevationPainter::calculateTextureNameHeights(
    const DoomLineSideElevation& elevation, double scale, double outHeights[3])
{
    double least = 0.0;
    for ( int i = DoomMapDynamicState::UPPER; i <= DoomMapDynamicState::LOWER;
          i++ ) {
        const double center = MARGIN + NAME_HEIGHT +
            (elevation.getCeiling() - elevation.getCenterOfSidePart(i)) * scale;
        outHeights[i] = center < least ? least : center;
        if ( !java::Double::isNaN(center) ) {
            least = outHeights[i] + NAME_STEP;
        }
    }
}

void DoomLineSideElevationPainter::paintTextureNames(
    Gizmo2DDrawList* out, const DoomLineSideElevation& elevation, double left,
    const double heights[3], const InputGizmo2DPainter::TextMeasurer* measurer)
{
    for ( int i = DoomMapDynamicState::UPPER; i <= DoomMapDynamicState::LOWER;
          i++ ) {
        if ( java::Double::isNaN(heights[i]) ) {
            continue;
        }
        const java::String& name = elevation.getTextureName(i);
        const double width = measurer->getTextWidth(name, FONT_SIZE);
        const double right = left - NAME_GAP;
        out->addOverlayRectangle(right - width - 4.0,
            heights[i] - NAME_STEP / 2.0, width + 8.0, NAME_STEP,
            ColorRgb(0.0, 0.0, 0.0));
        out->addOverlayLabel(right - width / 2.0, heights[i], name,
            ColorRgb(1.0, 1.0, 0.0), FONT_SIZE,
            Gizmo2DDrawList::Alignment::CENTER);
    }
}

java::String DoomLineSideElevationPainter::getName(
    const DoomLineSideElevation& elevation)
{
    return java::String("sideDef[") +
        java::String::valueOf(elevation.getLineSide()) + "]  " +
        java::String::valueOf(java::Math::round(elevation.getLength())) +
        " x " +
        java::String::valueOf(java::Math::round(elevation.getHeight()));
}
