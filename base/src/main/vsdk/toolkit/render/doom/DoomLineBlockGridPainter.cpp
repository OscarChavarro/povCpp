#include "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/doom/DoomBspNodePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

constexpr double DoomLineBlockGridPainter::GRID_WIDTH;
constexpr double DoomLineBlockGridPainter::BORDER_WIDTH;
constexpr double DoomLineBlockGridPainter::BLOCK_FRAME_WIDTH;
constexpr double DoomLineBlockGridPainter::BLOCK_VEIL_OPACITY;
constexpr double DoomLineBlockGridPainter::LINE_WIDTH;
constexpr double DoomLineBlockGridPainter::BLOCK_LINE_WIDTH;
constexpr double DoomLineBlockGridPainter::ORIGIN_SIZE;
constexpr int DoomLineBlockGridPainter::FONT_SIZE;
constexpr double DoomLineBlockGridPainter::LABEL_GAP;
constexpr int DoomLineBlockGridPainter::NUMBERS_PER_ROW;

namespace {

const ColorRgb GRAY(0.55, 0.55, 0.55);
const ColorRgb WHITE(1.0, 1.0, 1.0);
const ColorRgb CYAN(0.0, 1.0, 1.0);
const ColorRgb YELLOW(1.0, 1.0, 0.0);
const ColorRgb RED(1.0, 0.3, 0.25);

}

java::ArrayList<int> DoomLineBlockGridPainter::getSelectedBlocks(
    const DoomLineBlockGrid& grid, int block, int list)
{
    java::ArrayList<int> blocks;
    if ( list >= 0 ) {
        return grid.getBlocksOfList(list);
    }
    if ( block >= 0 ) {
        if ( block < grid.getBlockCount() ) {
            blocks.add(block);
        }
        return blocks;
    }
    for ( int i = 0; i < grid.getBlockCount(); i++ ) {
        blocks.add(i);
    }
    return blocks;
}

int DoomLineBlockGridPainter::getSelectedLine(const DoomLineBlockGrid& grid,
                                              int list, int word)
{
    const java::ArrayList<int> starts = grid.getListStarts();
    if ( list < 0 || list >= starts.size() || word < 0 ) {
        return -1;
    }
    const java::ArrayList<int> words = grid.getListWords(starts.get(list));
    return word < words.size() ? words.get(word) : -1;
}

bool DoomLineBlockGridPainter::isOneSided(const DoomMap& map, int line)
{
    return map.getLineSector(line, 0) == DoomMap::NO_SECTOR ||
        map.getLineSector(line, 1) == DoomMap::NO_SECTOR;
}

void DoomLineBlockGridPainter::paintGrid(Gizmo3DDrawList* out,
                                         const DoomLineBlockGrid& grid,
                                         double height, const Camera* camera)
{
    if ( grid.getBlockCount() <= 0 ) {
        return;
    }
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    const Bounds2Di bounds = grid.getBounds();
    const double left = bounds.getMinimum().x();
    const double bottom = bounds.getMinimum().y();
    const double right = bounds.getMaximum().x();
    const double top = bounds.getMaximum().y();
    java::ArrayList<Vector3Dd> triangles;

    for ( int column = 1; column < grid.getColumns(); column++ ) {
        const double x = left + column * DoomLineBlockGrid::BLOCK_SIZE;
        DoomBspNodePainter::addBand(&triangles, Vector2Dd(x, bottom),
            Vector2Dd(x, top), height, GRID_WIDTH, false, view, near);
    }
    for ( int row = 1; row < grid.getRows(); row++ ) {
        const double y = bottom + row * DoomLineBlockGrid::BLOCK_SIZE;
        DoomBspNodePainter::addBand(&triangles, Vector2Dd(left, y),
            Vector2Dd(right, y), height, GRID_WIDTH, false, view, near);
    }
    addAll(out, &triangles, GRAY, 1.0);

    addFrame(&triangles, bounds, height, BORDER_WIDTH, view, near);
    const Vector2Dd origin(left, bottom);
    const double half = ORIGIN_SIZE / 2.0 *
        DoomBspNodePainter::unitsPerPixel(origin, height, view, near);
    addSquare(&triangles, origin, half, height);
    addAll(out, &triangles, WHITE, 1.0);
}

void DoomLineBlockGridPainter::paintBlocks(Gizmo3DDrawList* out,
                                           const DoomLineBlockGrid& grid,
                                           const java::ArrayList<int>& blocks,
                                           double height,
                                           const Camera* camera)
{
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    java::ArrayList<Vector3Dd> triangles;
    for ( int i = 0; i < blocks.size(); i++ ) {
        const Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
        const Vector2Dd minimum(bounds.getMinimum().x(),
            bounds.getMinimum().y());
        const Vector2Dd maximum(bounds.getMaximum().x(),
            bounds.getMaximum().y());
        addQuadrilateral(&triangles, height, minimum,
            Vector2Dd(maximum.x, minimum.y), maximum,
            Vector2Dd(minimum.x, maximum.y));
    }
    addAll(out, &triangles, CYAN, BLOCK_VEIL_OPACITY);
    for ( int i = 0; i < blocks.size(); i++ ) {
        addFrame(&triangles, grid.getBlockBounds(blocks.get(i)), height,
            BLOCK_FRAME_WIDTH, view, near);
    }
    addAll(out, &triangles, CYAN, 1.0);
}

void DoomLineBlockGridPainter::paintLines(Gizmo3DDrawList* out,
                                          const DoomMap& map,
                                          const java::ArrayList<int>& lines,
                                          int selectedLine, double width,
                                          double height, const Camera* camera)
{
    const CameraRaySampler view(*camera);
    const double near = camera->getNearPlaneDistance();
    java::ArrayList<Vector3Dd> triangles;
    for ( int pass = 0; pass < 2; pass++ ) {
        for ( int i = 0; i < lines.size(); i++ ) {
            const int line = lines.get(i);
            if ( line < map.getLines().size() && line != selectedLine &&
                 isOneSided(map, line) == (pass == 1) ) {
                addLine(&triangles, map, line, height, width, view, near);
            }
        }
        addAll(out, &triangles, pass == 0 ? YELLOW : RED, 1.0);
    }
    if ( selectedLine >= 0 && selectedLine < map.getLines().size() ) {
        addLine(&triangles, map, selectedLine, height, width, view, near);
        addAll(out, &triangles, WHITE, 1.0);
    }
}

void DoomLineBlockGridPainter::paintLabels(Gizmo2DDrawList* out,
                                           const DoomLineBlockGrid& grid,
                                           const DoomMap& map,
                                           const java::ArrayList<int>& blocks,
                                           const java::ArrayList<int>& lines,
                                           int selectedLine, double height,
                                           Camera* camera)
{
    if ( grid.getBlockCount() <= 0 ) {
        return;
    }
    const Vector2Di origin = grid.getOrigin();
    addLabel(out, origin.x(), origin.y(), height, camera,
        java::String("origin (") + java::String::valueOf(origin.x()) + ", " +
            java::String::valueOf(origin.y()) + ")", WHITE);
    for ( int i = 0; i < blocks.size(); i++ ) {
        const Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
        addLabel(out, bounds.getMinimum().x(), bounds.getMinimum().y(), height,
            camera, java::String("block ") + java::String::valueOf(blocks.get(i)),
            CYAN);
    }
    for ( int i = 0; i < lines.size(); i++ ) {
        const int line = lines.get(i);
        if ( line >= map.getLines().size() ) {
            continue;
        }
        const DoomLine& l = map.getLines().get(line);
        const Vector2Di& start = map.getVertices().get(l.getStartVertex());
        const Vector2Di& end = map.getVertices().get(l.getEndVertex());
        const ColorRgb& color = line == selectedLine ? WHITE :
            (isOneSided(map, line) ? RED : YELLOW);
        addLabel(out, (start.x() + end.x()) / 2.0, (start.y() + end.y()) / 2.0,
            height, camera, java::String::valueOf(line), color);
    }
}

void DoomLineBlockGridPainter::paintHud(Gizmo2DDrawList* out,
                                        const DoomLineBlockGrid& grid,
                                        const DoomMap& map, int block,
                                        int list, int word)
{
    java::ArrayList<java::String> rows;
    java::ArrayList<ColorRgb> colors;
    addHudRows(&rows, &colors, grid, map, block, list, word);
    for ( int i = 0; i < rows.size(); i++ ) {
        out->addOverlayLabel(DoomBspLeafPainter::HUD_MARGIN,
            DoomBspLeafPainter::HUD_TOP +
                (i + 1) * DoomBspLeafPainter::HUD_ROW_HEIGHT,
            rows.get(i), colors.get(i), DoomBspLeafPainter::HUD_FONT_SIZE,
            Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

java::ArrayList<java::String> DoomLineBlockGridPainter::getHudRows(
    const DoomLineBlockGrid& grid, const DoomMap& map, int block, int list,
    int word)
{
    java::ArrayList<java::String> rows;
    java::ArrayList<ColorRgb> colors;
    addHudRows(&rows, &colors, grid, map, block, list, word);
    return rows;
}

void DoomLineBlockGridPainter::addHudRows(java::ArrayList<java::String>* rows,
                                          java::ArrayList<ColorRgb>* colors,
                                          const DoomLineBlockGrid& grid,
                                          const DoomMap& map, int block,
                                          int list, int word)
{
    if ( !grid.hasHeader() ) {
        addRow(rows, colors,
            java::String("Block map: no header, the lump is too short"), GRAY);
        return;
    }
    if ( block < 0 && list < 0 ) {
        const Bounds2Di bounds = grid.getBounds();
        addRow(rows, colors, java::String("Block map: ") +
            java::String::valueOf(grid.getColumns()) + " x " +
            java::String::valueOf(grid.getRows()) + " blocks of " +
            java::String::valueOf(DoomLineBlockGrid::BLOCK_SIZE) + " x " +
            java::String::valueOf(DoomLineBlockGrid::BLOCK_SIZE), WHITE);
        addRow(rows, colors, java::String("from ") +
            pointName(bounds.getMinimum()) + " to " +
            pointName(bounds.getMaximum()) + ", " +
            java::String::valueOf(
                static_cast<int>(grid.getListStarts().size())) + " lists",
            WHITE);
        addRow(rows, colors, java::String("yellow: two sided lines"), YELLOW);
        addRow(rows, colors,
            java::String("red: one sided lines, which stop every body"), RED);
        return;
    }

    const java::ArrayList<int> blocks = getSelectedBlocks(grid, block, list);
    const int shown = list >= 0 ? list : (block < grid.getBlockCount() ?
        grid.getListIndexOf(grid.getListOffsetOf(block)) : -1);
    if ( list >= 0 ) {
        addRow(rows, colors, java::String("List ") +
            java::String::valueOf(list) + ": " +
            (blocks.isEmpty() ? java::String("no block points to it") :
                java::String(blocks.size() == 1 ? "block " : "blocks ") +
                numbers(blocks, 0, static_cast<int>(blocks.size()))), CYAN);
    }
    for ( int i = 0; i < blocks.size() && i < 2; i++ ) {
        const int b = blocks.get(i);
        const Bounds2Di bounds = grid.getBlockBounds(b);
        addRow(rows, colors, java::String("Block ") + java::String::valueOf(b) +
            ": column " + java::String::valueOf(grid.getColumnOf(b)) +
            ", row " + java::String::valueOf(grid.getRowOf(b)) + ", " +
            pointName(bounds.getMinimum()) + " to " +
            pointName(bounds.getMaximum()) + ", offset " +
            java::String::valueOf(grid.getListOffsetOf(b)), CYAN);
    }
    if ( blocks.size() > 2 ) {
        addRow(rows, colors, java::String("and ") +
            java::String::valueOf(static_cast<int>(blocks.size()) - 2) +
            " blocks more", CYAN);
    }
    if ( shown < 0 ) {
        addRow(rows, colors, java::String("the offset is out of the lists"),
            GRAY);
        return;
    }
    if ( list < 0 ) {
        addRow(rows, colors, java::String("list ") +
            java::String::valueOf(shown), WHITE);
    }
    const java::ArrayList<int> words =
        grid.getListWords(grid.getListStarts().get(shown));
    if ( !words.isEmpty() && words.get(0) == DoomLineBlockGrid::LIST_START ) {
        addRow(rows, colors,
            java::String("head 0: the engine checks the line 0 too"), GRAY);
    }
    const java::ArrayList<int> lines = grid.getLinesOf(blocks);
    java::ArrayList<int> oneSided;
    java::ArrayList<int> twoSided;
    for ( int i = 0; i < lines.size(); i++ ) {
        const int line = lines.get(i);
        if ( line < map.getLines().size() && isOneSided(map, line) ) {
            oneSided.add(line);
        }
        else {
            twoSided.add(line);
        }
    }
    if ( lines.isEmpty() ) {
        addRow(rows, colors, java::String("no lines"), GRAY);
    }
    addNumberRows(rows, colors, java::String("one sided: "), oneSided, RED);
    addNumberRows(rows, colors, java::String("two sided: "), twoSided, YELLOW);
    if ( list >= 0 && word >= 0 ) {
        addRow(rows, colors, wordName(grid, list, word), WHITE);
    }
}

java::String DoomLineBlockGridPainter::wordName(const DoomLineBlockGrid& grid,
                                                int list, int word)
{
    const java::ArrayList<int> words =
        grid.getListWords(grid.getListStarts().get(list));
    if ( word >= words.size() ) {
        return java::String("word ") + java::String::valueOf(word) + ": " +
            java::String::valueOf(DoomLineBlockGrid::LIST_END) +
            ", the end of the list";
    }
    if ( word == 0 && words.get(0) == DoomLineBlockGrid::LIST_START ) {
        return java::String("word 0: 0, the head of the list, read as the line 0");
    }
    return java::String("word ") + java::String::valueOf(word) + ": line " +
        java::String::valueOf(words.get(word));
}

void DoomLineBlockGridPainter::addNumberRows(
    java::ArrayList<java::String>* rows, java::ArrayList<ColorRgb>* colors,
    const java::String& title, const java::ArrayList<int>& numbers,
    const ColorRgb& color)
{
    const int count = static_cast<int>(numbers.size());
    for ( int first = 0; first < count; first += NUMBERS_PER_ROW ) {
        const int last = java::Math::min(count, first + NUMBERS_PER_ROW);
        addRow(rows, colors, (first == 0 ? title : java::String()) +
            DoomLineBlockGridPainter::numbers(numbers, first, last), color);
    }
}

java::String DoomLineBlockGridPainter::numbers(
    const java::ArrayList<int>& numbers, int first, int last)
{
    java::String text;
    for ( int i = first; i < last; i++ ) {
        text = text + (i == first ? "" : ", ") +
            java::String::valueOf(numbers.get(i));
    }
    return text;
}

java::String DoomLineBlockGridPainter::pointName(const Vector2Di& point)
{
    return java::String("(") + java::String::valueOf(point.x()) + ", " +
        java::String::valueOf(point.y()) + ")";
}

void DoomLineBlockGridPainter::addRow(java::ArrayList<java::String>* rows,
                                      java::ArrayList<ColorRgb>* colors,
                                      const java::String& row,
                                      const ColorRgb& color)
{
    rows->add(row);
    colors->add(color);
}

void DoomLineBlockGridPainter::addLabel(Gizmo2DDrawList* out, double x,
                                        double y, double height,
                                        Camera* camera,
                                        const java::String& text,
                                        const ColorRgb& color)
{
    Vector3Dd point;
    if ( camera->projectPoint(Vector3Dd(x, y, height), &point) ) {
        out->addOverlayLabel(point.x() + LABEL_GAP, point.y() - LABEL_GAP,
            text, color, FONT_SIZE, Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

void DoomLineBlockGridPainter::addAll(Gizmo3DDrawList* out,
                                      java::ArrayList<Vector3Dd>* triangles,
                                      const ColorRgb& color, double opacity)
{
    if ( !triangles->isEmpty() ) {
        out->addTriangles(*triangles, color, opacity);
    }
    triangles->clear();
}

void DoomLineBlockGridPainter::addLine(java::ArrayList<Vector3Dd>* triangles,
                                       const DoomMap& map, int line,
                                       double height, double width,
                                       const CameraRaySampler& view,
                                       double near)
{
    const DoomLine& l = map.getLines().get(line);
    const Vector2Di& start = map.getVertices().get(l.getStartVertex());
    const Vector2Di& end = map.getVertices().get(l.getEndVertex());
    DoomBspNodePainter::addBand(triangles, Vector2Dd(start.x(), start.y()),
        Vector2Dd(end.x(), end.y()), height, width, true, view, near);
}

void DoomLineBlockGridPainter::addFrame(java::ArrayList<Vector3Dd>* triangles,
                                        const Bounds2Di& bounds, double height,
                                        double width,
                                        const CameraRaySampler& view,
                                        double near)
{
    const Vector2Dd corners[4] = {
        Vector2Dd(bounds.getMinimum().x(), bounds.getMinimum().y()),
        Vector2Dd(bounds.getMaximum().x(), bounds.getMinimum().y()),
        Vector2Dd(bounds.getMaximum().x(), bounds.getMaximum().y()),
        Vector2Dd(bounds.getMinimum().x(), bounds.getMaximum().y())
    };
    for ( int i = 0; i < 4; i++ ) {
        DoomBspNodePainter::addBand(triangles, corners[i],
            corners[(i + 1) % 4], height, width, true, view, near);
    }
}

void DoomLineBlockGridPainter::addSquare(java::ArrayList<Vector3Dd>* triangles,
                                         const Vector2Dd& center, double half,
                                         double height)
{
    addQuadrilateral(triangles, height,
        Vector2Dd(center.x - half, center.y - half),
        Vector2Dd(center.x + half, center.y - half),
        Vector2Dd(center.x + half, center.y + half),
        Vector2Dd(center.x - half, center.y + half));
}

void DoomLineBlockGridPainter::addQuadrilateral(
    java::ArrayList<Vector3Dd>* triangles, double height, const Vector2Dd& a,
    const Vector2Dd& b, const Vector2Dd& c, const Vector2Dd& d)
{
    triangles->add(Vector3Dd(a.x, a.y, height));
    triangles->add(Vector3Dd(b.x, b.y, height));
    triangles->add(Vector3Dd(c.x, c.y, height));
    triangles->add(Vector3Dd(a.x, a.y, height));
    triangles->add(Vector3Dd(c.x, c.y, height));
    triangles->add(Vector3Dd(d.x, d.y, height));
}
