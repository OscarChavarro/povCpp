#ifndef __PERCENTAGE_WHEEL_WIDGET__
#define __PERCENTAGE_WHEEL_WIDGET__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.h"

/**
A wheel of sectors, one per variable of a `VisualVariableSet`, each filled
in proportion to its value, as used by visual analytics displays. Holds the
geometry (radii, border, position and scale), the selected and highlighted
sectors and the colors; renderers draw it and
`PercentageWheelWidgetController` changes its selection.

C++ port note: the widget does not own its dataset.
*/
class PercentageWheelWidget : public PresentationElement {
private:
    VisualVariableSet* dataset;

    /// A number in the range (0.0, outerRadius)
    double innerRadius;

    /// A number in the range (innerRadius, 1.0-borderWidth]
    double outerRadius;

    /// Width of the wheel border in the range (0.0, 1.0)
    double borderWidth;

    /// A number to split 360.0 degrees on used to draw wheel
    double aproximationSteps;

    /// Geometric configuration
    Vector3Dd position;
    double scale;

    /// Interaction control. -1 means "no selection"
    int selectedSector;
    int highligtedSector;
    java::String defaultTitle;

    /// Graphic design configuration
    ColorRgb borderBackgroundColor;
    ColorRgb borderSelectedColor;
    ColorRgb borderHighlightedColor;
    ColorRgb sectorForegroundColor;
    ColorRgb sectorLineColor;
    ColorRgb wheelBackgroundColor;
    ColorRgb trackLineColor;
    ColorRgb selectedSectorColor;
    ColorRgb highlightedSectorColor;

public:
    explicit PercentageWheelWidget(VisualVariableSet* dataset);
    virtual ~PercentageWheelWidget() {}

    double getInnerRadius() const { return innerRadius; }
    void setInnerRadius(double value) { innerRadius = value; }
    double getOuterRadius() const { return outerRadius; }
    void setOuterRadius(double value) { outerRadius = value; }
    double getAproximationSteps() const { return aproximationSteps; }
    void setAproximationSteps(double value) { aproximationSteps = value; }
    double getBorderWidth() const { return borderWidth; }
    void setBorderWidth(double value) { borderWidth = value; }
    VisualVariableSet* getDataset() const { return dataset; }
    void setDataset(VisualVariableSet* value) { dataset = value; }
    const Vector3Dd& getPosition() const { return position; }
    void setPosition(const Vector3Dd& value) { position = value; }
    double getScale() const { return scale; }
    void setScale(double value) { scale = value; }
    int getSelectedSector() const { return selectedSector; }
    void setSelectedSector(int value) { selectedSector = value; }
    int getHighligtedSector() const { return highligtedSector; }
    void setHighligtedSector(int value) { highligtedSector = value; }
    const java::String& getDefaultTitle() const { return defaultTitle; }
    void setDefaultTitle(const java::String& value) { defaultTitle = value; }

    const ColorRgb& getBorderBackgroundColor() const { return borderBackgroundColor; }
    void setBorderBackgroundColor(const ColorRgb& c) { borderBackgroundColor = c; }
    const ColorRgb& getBorderSelectedColor() const { return borderSelectedColor; }
    void setBorderSelectedColor(const ColorRgb& c) { borderSelectedColor = c; }
    const ColorRgb& getBorderHighlightedColor() const { return borderHighlightedColor; }
    void setBorderHighlightedColor(const ColorRgb& c) { borderHighlightedColor = c; }
    const ColorRgb& getSectorForegroundColor() const { return sectorForegroundColor; }
    void setSectorForegroundColor(const ColorRgb& c) { sectorForegroundColor = c; }
    const ColorRgb& getSectorLineColor() const { return sectorLineColor; }
    void setSectorLineColor(const ColorRgb& c) { sectorLineColor = c; }
    const ColorRgb& getWheelBackgroundColor() const { return wheelBackgroundColor; }
    void setWheelBackgroundColor(const ColorRgb& c) { wheelBackgroundColor = c; }
    const ColorRgb& getTrackLineColor() const { return trackLineColor; }
    void setTrackLineColor(const ColorRgb& c) { trackLineColor = c; }
    const ColorRgb& getSelectedSectorColor() const { return selectedSectorColor; }
    void setSelectedSectorColor(const ColorRgb& c) { selectedSectorColor = c; }
    const ColorRgb& getHighlightedSectorColor() const { return highlightedSectorColor; }
    void setHighlightedSectorColor(const ColorRgb& c) { highlightedSectorColor = c; }
};

#endif
