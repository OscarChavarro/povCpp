#ifndef __PERCENTAGE_WHEEL_WIDGET_PAINTER__
#define __PERCENTAGE_WHEEL_WIDGET_PAINTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class GizmoPrimitiveSink;
class PercentageWheelWidget;

/**
Presentation of a `PercentageWheelWidget`, shared by every adapter that
draws it. The wheel has one sector for each variable of its dataset, and is
given in the space of the widget (centered at the origin, before its
position and scale are applied), over the plane z = 0, in layers that must
be drawn in order without the depth test (`paintWheel`):

1. The border of each sector, from the outer radius, in the border color
   (or the one of the selected or highlighted sector).
2. The background of each sector, from the center to the outer radius.
3. The value of each sector, from the inner radius to the fraction of the
   ring the value of its variable gives, in the foreground color (or the
   one of the selected or highlighted sector).
4. The scale: circles at each tenth of the ring.
5. The external track and the lines that separate the sectors.

The texts are given as placements of single line texts (`TextPlacement`):
the name of each variable, one character at a time, along the border of its
sector (`layoutSectorTexts`), and the title at the center (`layoutTitle`):
the default title of the widget, or the value of the selected variable and
the lines of its description. Each adapter draws them with its own fonts.
*/
class PercentageWheelWidgetPainter {
public:
    /// Size, in pixels, of the font whose glyphs give the proportions of the
    /// characters of the sector texts
    static const int SECTOR_TEXT_FONT_SIZE = 20;
    static const ColorRgb SECTOR_TEXT_COLOR;
    static const ColorRgb TITLE_COLOR;

    /**
    A text, drawn with its baseline starting at a position of the space of
    the widget, turned and scaled.
    */
    class TextPlacement {
    private:
        java::String text;
        double x;
        double y;
        double rotation;
        double scale;
        bool big;
        ColorRgb color;

    public:
        // Only used by ArrayList
        TextPlacement();
        TextPlacement(const java::String& text, double x, double y,
                      double rotation, double scale, bool big,
                      const ColorRgb& color);

        const java::String& getText() const { return text; }
        double getX() const { return x; }
        double getY() const { return y; }
        /**
        @return angle, in degrees, of the rotation of the text around the
        z axis, clockwise
        */
        double getRotation() const { return rotation; }
        double getScale() const { return scale; }
        /**
        @return true for the texts drawn with the big font (the value or the
        default title at the center), false for the small one
        */
        bool isBig() const { return big; }
        const ColorRgb& getColor() const { return color; }
    };

private:
    PercentageWheelWidgetPainter();

    static const ColorRgb& sectorColor(const PercentageWheelWidget* widget,
                                       int i, const ColorRgb& normal,
                                       const ColorRgb& selected,
                                       const ColorRgb& highlighted);
    static Vector3Dd pointAt(double r, double angle);
    static void addCircle(GizmoPrimitiveSink* out, double delta, double r,
                          const ColorRgb& lineColor);
    static void addSector(GizmoPrimitiveSink* out, double startAngle,
                          double endAngle, double innerRadius,
                          double outerRadius, double currentValue,
                          double delta, const ColorRgb& color);
    static void layoutSectorText(java::ArrayList<TextPlacement>& placements,
                                 const java::String& msg, double startAngle,
                                 double endAngle, double outerRadius,
                                 double borderWidth,
                                 const InputGizmo2DPainter::TextMeasurer* measurer);

public:
    /**
    Adds the layers of the wheel, in drawing order (see the class
    description).
    @param out sink receiving the primitives, one pixel wide lines and
    triangle strips
    @param widget widget to present
    */
    static void paintWheel(GizmoPrimitiveSink* out,
                           const PercentageWheelWidget* widget);

    /**
    Lays out the names of the variables, one character at a time, along the
    border of their sectors, from the end angle of each sector backwards,
    each character taking a part of the sector proportional to its width.
    @param widget widget to present
    @param measurer measures the characters, with `SECTOR_TEXT_FONT_SIZE`
    @return the characters, in `SECTOR_TEXT_COLOR` and the small font
    */
    static java::ArrayList<TextPlacement> layoutSectorTexts(
        const PercentageWheelWidget* widget,
        const InputGizmo2DPainter::TextMeasurer* measurer);

    /**
    Lays out the title at the center of the wheel: the default title of the
    widget when no sector is selected, or else the value, in percent, of the
    selected variable and, under it, the lines of its description.
    @param widget widget to present
    @return the texts, in `TITLE_COLOR`, without rotation
    */
    static java::ArrayList<TextPlacement> layoutTitle(
        const PercentageWheelWidget* widget);
};

#endif
