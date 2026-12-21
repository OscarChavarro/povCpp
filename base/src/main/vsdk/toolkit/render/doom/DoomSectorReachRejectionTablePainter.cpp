#include "vsdk/toolkit/render/doom/DoomSectorReachRejectionTablePainter.h"

#include "java/lang/Integer.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachRejectionTable.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr int DoomSectorReachRejectionTablePainter::NO_CELL;
constexpr int DoomSectorReachRejectionTablePainter::FONT_SIZE;
constexpr double DoomSectorReachRejectionTablePainter::GRID_SIZE;
constexpr double DoomSectorReachRejectionTablePainter::SELECTION_WIDTH;
constexpr double DoomSectorReachRejectionTablePainter::SELECTION_SIZE;
constexpr double DoomSectorReachRejectionTablePainter::LABEL_GAP;

namespace {

const ColorRgb REJECTED_COLOR(0.78, 0.22, 0.20);
const ColorRgb CHECKED_COLOR(0.82, 0.92, 0.80);
const ColorRgb DIAGONAL_COLOR(0.45, 0.47, 0.50);
const ColorRgb MISSING_COLOR(0.88, 0.88, 0.88);
const ColorRgb GRID_COLOR(1.0, 1.0, 1.0);
const ColorRgb FRAME_COLOR(0.25, 0.27, 0.30);
const ColorRgb TEXT_COLOR(0.34, 0.38, 0.42);
const ColorRgb SELECTED_TEXT_COLOR(0.80, 0.40, 0.0);
const ColorRgb YELLOW(1.0, 1.0, 0.0);
const ColorRgb BLACK(0.0, 0.0, 0.0);
const int STEPS[] = {1, 2, 5};
const int NUMBER_OF_STEPS = 3;

}

void DoomSectorReachRejectionTablePainter::paintTable(
    Gizmo2DDrawList* out, const DoomSectorReachRejectionTable& table,
    int selectedFrom, int selectedTo, double centerX, double centerY,
    double scale, int viewWidth, int viewHeight)
{
    const int count = table.getSectorCount();
    if ( count <= 0 ) {
        return;
    }
    const double left = toView(0.0, centerX, scale, viewWidth);
    const double top = toView(0.0, centerY, scale, viewHeight);
    const int firstColumn =
        java::Math::max(0, static_cast<int>(java::Math::floor(-left / scale)));
    const int lastColumn = java::Math::min(count - 1,
        static_cast<int>(java::Math::floor((viewWidth - left) / scale)));
    const int firstRow =
        java::Math::max(0, static_cast<int>(java::Math::floor(-top / scale)));
    const int lastRow = java::Math::min(count - 1,
        static_cast<int>(java::Math::floor((viewHeight - top) / scale)));
    const double side = count * scale;

    out->addOverlayRectangle(left - 1.0, top - 1.0, side + 2.0, side + 2.0,
                             FRAME_COLOR);
    for ( int row = firstRow; row <= lastRow; row++ ) {
        int start = firstColumn;
        while ( start <= lastColumn ) {
            const ColorRgb& color = getCellColor(table, row, start);
            int end = start + 1;
            while ( end <= lastColumn &&
                    &getCellColor(table, row, end) == &color ) {
                end++;
            }
            out->addOverlayRectangle(left + start * scale, top + row * scale,
                                     (end - start) * scale, scale, color);
            start = end;
        }
    }
    if ( scale >= GRID_SIZE ) {
        for ( int column = firstColumn + 1; column <= lastColumn; column++ ) {
            const double x = left + column * scale;
            out->addOverlayLine(x, top + firstRow * scale, x,
                                top + (lastRow + 1) * scale, GRID_COLOR, 1.0);
        }
        for ( int row = firstRow + 1; row <= lastRow; row++ ) {
            const double y = top + row * scale;
            out->addOverlayLine(left + firstColumn * scale, y,
                                left + (lastColumn + 1) * scale, y,
                                GRID_COLOR, 1.0);
        }
    }
    paintIndexes(out, count, selectedFrom, selectedTo, left, top, scale,
                 viewWidth, viewHeight);
    if ( selectedFrom >= 0 && selectedTo >= 0 && selectedFrom < count &&
         selectedTo < count ) {
        const double size = java::Math::max(scale, SELECTION_SIZE);
        const double x = left + (selectedTo + 0.5) * scale - size / 2.0;
        const double y = top + (selectedFrom + 0.5) * scale - size / 2.0;
        paintFrame(out, x, y, size, BLACK, SELECTION_WIDTH + 2.0);
        paintFrame(out, x, y, size, YELLOW, SELECTION_WIDTH);
    }
}

const ColorRgb& DoomSectorReachRejectionTablePainter::getCellColor(
    const DoomSectorReachRejectionTable& table, int from, int to)
{
    if ( from == to ) {
        return DIAGONAL_COLOR;
    }
    if ( !table.covers(from, to) ) {
        return MISSING_COLOR;
    }
    return table.isRejected(from, to) ? REJECTED_COLOR : CHECKED_COLOR;
}

int DoomSectorReachRejectionTablePainter::pickCell(
    const DoomSectorReachRejectionTable& table, double x, double y)
{
    const int count = table.getSectorCount();
    if ( x < 0.0 || y < 0.0 || x >= count || y >= count ) {
        return NO_CELL;
    }
    const int to = static_cast<int>(java::Math::floor(x));
    const int from = static_cast<int>(java::Math::floor(y));
    return from == to ? NO_CELL : from * count + to;
}

void DoomSectorReachRejectionTablePainter::toDrawing(
    double pixelX, double pixelY, double centerX, double centerY,
    double scale, int viewWidth, int viewHeight, double outPoint[2])
{
    outPoint[0] = centerX + (pixelX - viewWidth / 2.0) / scale;
    outPoint[1] = centerY + (pixelY - viewHeight / 2.0) / scale;
}

int DoomSectorReachRejectionTablePainter::getIndexStep(double scale,
                                                       double room)
{
    int power = 1;
    while ( power < java::Integer::MAX_VALUE / 10 ) {
        for ( int i = 0; i < NUMBER_OF_STEPS; i++ ) {
            if ( STEPS[i] * power * scale >= room ) {
                return STEPS[i] * power;
            }
        }
        power *= 10;
    }
    return power;
}

void DoomSectorReachRejectionTablePainter::paintIndexes(
    Gizmo2DDrawList* out, int count, int selectedFrom, int selectedTo,
    double left, double top, double scale, int viewWidth, int viewHeight)
{
    const int digits =
        static_cast<int>(java::String::valueOf(count - 1).length());
    const double textWidth = 0.62 * FONT_SIZE * digits;
    const int rowStep = getIndexStep(scale, 1.4 * FONT_SIZE);
    const int columnStep = getIndexStep(scale, textWidth + 2.0 * LABEL_GAP);
    const double rowX = left - LABEL_GAP - textWidth / 2.0;
    const double columnY = top - LABEL_GAP - FONT_SIZE / 2.0;
    for ( int row = 0; row < count; row += rowStep ) {
        if ( row != selectedFrom ) {
            paintIndex(out, row, rowX, top + (row + 0.5) * scale, TEXT_COLOR,
                       viewWidth, viewHeight);
        }
    }
    for ( int column = 0; column < count; column += columnStep ) {
        if ( column != selectedTo ) {
            paintIndex(out, column, left + (column + 0.5) * scale, columnY,
                       TEXT_COLOR, viewWidth, viewHeight);
        }
    }
    if ( selectedFrom >= 0 && selectedFrom < count ) {
        paintIndex(out, selectedFrom, rowX, top + (selectedFrom + 0.5) * scale,
                   SELECTED_TEXT_COLOR, viewWidth, viewHeight);
    }
    if ( selectedTo >= 0 && selectedTo < count ) {
        paintIndex(out, selectedTo, left + (selectedTo + 0.5) * scale, columnY,
                   SELECTED_TEXT_COLOR, viewWidth, viewHeight);
    }
}

void DoomSectorReachRejectionTablePainter::paintIndex(
    Gizmo2DDrawList* out, int index, double x, double y,
    const ColorRgb& color, int viewWidth, int viewHeight)
{
    if ( x < -FONT_SIZE * 4 || y < -FONT_SIZE || x > viewWidth + FONT_SIZE * 4 ||
         y > viewHeight + FONT_SIZE ) {
        return;
    }
    out->addOverlayLabel(x, y, java::String::valueOf(index), color, FONT_SIZE,
                         Gizmo2DDrawList::Alignment::CENTER);
}

void DoomSectorReachRejectionTablePainter::paintFrame(
    Gizmo2DDrawList* out, double x, double y, double size,
    const ColorRgb& color, double width)
{
    out->addOverlayLine(x, y, x + size, y, color, width);
    out->addOverlayLine(x + size, y, x + size, y + size, color, width);
    out->addOverlayLine(x + size, y + size, x, y + size, color, width);
    out->addOverlayLine(x, y + size, x, y, color, width);
}

double DoomSectorReachRejectionTablePainter::toView(double drawing,
                                                    double center,
                                                    double scale,
                                                    int viewSize)
{
    return (drawing - center) * scale + viewSize / 2.0;
}
