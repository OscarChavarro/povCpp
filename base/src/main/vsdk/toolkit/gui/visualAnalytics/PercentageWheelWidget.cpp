#include "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.h"

PercentageWheelWidget::PercentageWheelWidget(VisualVariableSet* dataset) :
    dataset(dataset),
    innerRadius(0.2), // 20%
    outerRadius(1.0 - 0.07),
    borderWidth(0.07), // 7%
    // Should be entirely divisible by dataset size!
    aproximationSteps(160.0),
    position(0, 0, 0),
    scale(1.0),
    selectedSector(-1),
    highligtedSector(-1),
    defaultTitle("Select Issue"),
    borderBackgroundColor(0.38671, 0.38671, 0.38671),
    borderSelectedColor(1, 1, 1),
    borderHighlightedColor(146.0/256.0, 146.0/256.0, 146.0/256.0),
    sectorForegroundColor(1, 1, 0),
    sectorLineColor(0.1289, 0.1289, 0.1289),
    wheelBackgroundColor(43.0/256.0, 43.0/256.0, 43.0/256.0),
    trackLineColor(60.0/256.0, 60.0/256.0, 60.0/256.0),
    selectedSectorColor(1, 1, 1),
    highlightedSectorColor(1, 1, 0.5)
{
}
