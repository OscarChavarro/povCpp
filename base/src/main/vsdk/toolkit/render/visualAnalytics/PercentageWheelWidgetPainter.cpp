#include "vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainter.h"

#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb PercentageWheelWidgetPainter::SECTOR_TEXT_COLOR(0, 0, 0);
const ColorRgb PercentageWheelWidgetPainter::TITLE_COLOR(1, 1, 1);

PercentageWheelWidgetPainter::TextPlacement::TextPlacement()
    : text(""), x(0), y(0), rotation(0), scale(1), big(false), color()
{
}

PercentageWheelWidgetPainter::TextPlacement::TextPlacement(
    const java::String& text, double x, double y, double rotation,
    double scale, bool big, const ColorRgb& color)
    : text(text), x(x), y(y), rotation(rotation), scale(scale), big(big),
      color(color)
{
}

const ColorRgb& PercentageWheelWidgetPainter::sectorColor(
    const PercentageWheelWidget* widget, int i, const ColorRgb& normal,
    const ColorRgb& selected, const ColorRgb& highlighted)
{
    if ( i == widget->getSelectedSector() ) {
        return selected;
    }
    else if ( i == widget->getHighligtedSector() ) {
        return highlighted;
    }
    return normal;
}

void PercentageWheelWidgetPainter::paintWheel(GizmoPrimitiveSink* out,
                                              const PercentageWheelWidget* widget)
{
    if ( out == nullptr || widget == nullptr ) {
        return;
    }
    java::ArrayList<VisualDoubleVariable*>& dataset =
        widget->getDataset()->getDoubles();
    double delta = 360.0 / (widget->getAproximationSteps());
    double da = 360.0 / ((double)dataset.size());
    double angle;
    int i;

    // Layer 1: border
    for ( i = 0, angle = 0.0; i < (int)dataset.size(); i++, angle += da ) {
        addSector(out, angle, angle + da, widget->getOuterRadius(),
            widget->getOuterRadius() + widget->getBorderWidth(), 1.0, delta,
            sectorColor(widget, i, widget->getBorderBackgroundColor(),
                widget->getBorderSelectedColor(),
                widget->getBorderHighlightedColor()));
    }
    // Layer 2: background
    for ( i = 0, angle = 0.0; i < (int)dataset.size(); i++, angle += da ) {
        addSector(out, angle, angle + da, 0.0, widget->getOuterRadius(),
            1.0, delta, widget->getWheelBackgroundColor());
    }
    // Layer 3: data
    for ( i = 0, angle = 0.0; i < (int)dataset.size(); i++, angle += da ) {
        addSector(out, angle, angle + da, widget->getInnerRadius(),
            widget->getOuterRadius(), dataset.get(i)->getCurrentValue(),
            delta, sectorColor(widget, i, widget->getSectorForegroundColor(),
                widget->getSelectedSectorColor(),
                widget->getHighlightedSectorColor()));
    }
    // Layer 4: scale lines
    double p;
    double r;
    for ( p = 0; p < 1.0 - VSDK::EPSILON; p += 0.1 ) {
        r = widget->getInnerRadius() +
            p * (widget->getOuterRadius() - widget->getInnerRadius());
        addCircle(out, delta, r, widget->getTrackLineColor());
    }
    // Layer 5: external border and sector separators
    addSector(out, 0.0, 360.0, widget->getOuterRadius(),
        widget->getOuterRadius() + widget->getBorderWidth() / 5.0, 1.0,
        delta, widget->getSectorLineColor());
    double r1 = widget->getInnerRadius();
    double r2 = widget->getOuterRadius() + widget->getBorderWidth();
    for ( i = 0, angle = 0.0; i < (int)dataset.size(); i++, angle += da ) {
        out->addSegment(pointAt(r1, angle), pointAt(r2, angle),
            widget->getSectorLineColor(), 1.0, 0.0);
    }
}

Vector3Dd PercentageWheelWidgetPainter::pointAt(double r, double angle)
{
    return Vector3Dd(r*std::cos(java::Math::toRadians(angle)),
        r*std::sin(java::Math::toRadians(angle)), 0.0);
}

void PercentageWheelWidgetPainter::addCircle(GizmoPrimitiveSink* out,
                                             double delta, double r,
                                             const ColorRgb& lineColor)
{
    java::ArrayList<Vector3Dd> points;
    double angle;

    for ( angle = 0.0; angle < 360.0 - VSDK::EPSILON; angle += delta ) {
        points.add(pointAt(r, angle));
    }
    for ( int i = 0; i < (int)points.size(); i++ ) {
        out->addSegment(points.get(i), points.get((i + 1) % (int)points.size()),
            lineColor, 1.0, 0.0);
    }
}

/**
Adds the part of a ring between two angles, from the inner radius to the
fraction (clamped to [0, 1]) of the ring given by a value.
*/
void PercentageWheelWidgetPainter::addSector(GizmoPrimitiveSink* out,
                                             double startAngle,
                                             double endAngle,
                                             double innerRadius,
                                             double outerRadius,
                                             double currentValue,
                                             double delta,
                                             const ColorRgb& color)
{
    java::ArrayList<Vector3Dd> strip;
    double angle;
    double dataRadius;

    if ( currentValue < 0.0 ) {
        currentValue = 0.0;
    }
    if ( currentValue > 1.0 ) {
        currentValue = 1.0;
    }
    dataRadius = innerRadius + currentValue*(outerRadius-innerRadius);
    for ( angle = startAngle; angle < endAngle + VSDK::EPSILON; angle += delta ) {
        strip.add(pointAt(innerRadius, angle));
        strip.add(pointAt(dataRadius, angle));
    }
    out->addStrip(strip, color, 1.0);
}

java::ArrayList<PercentageWheelWidgetPainter::TextPlacement>
PercentageWheelWidgetPainter::layoutSectorTexts(
    const PercentageWheelWidget* widget,
    const InputGizmo2DPainter::TextMeasurer* measurer)
{
    java::ArrayList<TextPlacement> placements;

    if ( widget == nullptr || measurer == nullptr ) {
        return placements;
    }
    java::ArrayList<VisualDoubleVariable*>& dataset =
        widget->getDataset()->getDoubles();
    double da = 360.0 / ((double)dataset.size());
    double angle;
    int i;

    for ( i = 0, angle = 0.0; i < (int)dataset.size(); i++, angle += da ) {
        layoutSectorText(placements, dataset.get(i)->getName(), angle,
            angle + da, widget->getOuterRadius(), widget->getBorderWidth(),
            measurer);
    }
    return placements;
}

void PercentageWheelWidgetPainter::layoutSectorText(
    java::ArrayList<TextPlacement>& placements, const java::String& msg,
    double startAngle, double endAngle, double outerRadius,
    double borderWidth, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double scale = borderWidth * 0.8;
    double r = outerRadius + borderWidth/3;
    double da = endAngle - startAngle;
    int n = (int)msg.length();
    java::ArrayList<double> widthProportions;
    double totalWidth = 0;
    double angle;
    int i;

    // Relative width proportions of the glyphs
    for ( i = 0; i < n; i++ ) {
        widthProportions.add((double)measurer->getTextWidth(
            java::String("") + msg.charAt(i), SECTOR_TEXT_FONT_SIZE) /
            (double)measurer->getTextHeight(SECTOR_TEXT_FONT_SIZE));
        totalWidth = totalWidth + widthProportions.get(i);
    }
    for ( i = 0; i < n; i++ ) {
        widthProportions.set(i, widthProportions.get(i) / totalWidth);
    }
    for ( i = 0, angle = endAngle; i < n; i++ ) {
        Vector3Dd p = pointAt(r, angle);
        placements.add(TextPlacement(java::String("") + msg.charAt(i), p.x(),
            p.y(), 90 - angle, scale, false, SECTOR_TEXT_COLOR));
        angle -= da*widthProportions.get(i);
    }
}

java::ArrayList<PercentageWheelWidgetPainter::TextPlacement>
PercentageWheelWidgetPainter::layoutTitle(const PercentageWheelWidget* widget)
{
    java::ArrayList<TextPlacement> placements;

    if ( widget == nullptr ) {
        return placements;
    }
    double scale = 0.1 * widget->getInnerRadius();
    double xx;
    double yy;

    if ( widget->getSelectedSector() == -1 ) {
        xx = -widget->getInnerRadius() + 0.05;
        yy = -0.025;
        placements.add(TextPlacement(widget->getDefaultTitle(), xx, yy, 0,
            scale, true, TITLE_COLOR));
        return placements;
    }
    VisualDoubleVariable* variable =
        widget->getDataset()->getDoubles().get(widget->getSelectedSector());
    double val = variable->getCurrentValue()*100.0;
    double x0 = -widget->getInnerRadius() + 0.13;
    double y0 = 0.065;

    placements.add(TextPlacement(VSDK::formatDouble(val, 1) + "%", x0, y0, 0,
        scale, true, TITLE_COLOR));

    // The lines of the description are placed relative to the value
    xx = -widget->getInnerRadius() + 0.05;
    yy = 0.02;
    double lineScale = 0.1 * widget->getInnerRadius() * 2;
    java::StringTokenizer parser(variable->getDescription(), "\n");
    while ( parser.hasMoreTokens() ) {
        java::String token = parser.nextToken();

        placements.add(TextPlacement(token, x0 + scale*xx, y0 + scale*yy, 0,
            scale*lineScale, false, TITLE_COLOR));
        yy -= 0.05;
    }
    return placements;
}
