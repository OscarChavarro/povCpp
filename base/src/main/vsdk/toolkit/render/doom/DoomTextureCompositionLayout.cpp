#include "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

constexpr int DoomTextureCompositionLayout::SMALLEST_FRACTION;
constexpr int DoomTextureCompositionLayout::TILE_FONT_SIZE;
constexpr int DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
constexpr int DoomTextureCompositionLayout::TILE_GAP;

DoomTextureCompositionLayout::DoomTextureCompositionLayout(const DoomTextureComposition& inComposition,
                                                           int viewportWidth, int viewportHeight,
                                                           const InputGizmo2DPainter::TextMeasurer* measurer)
    : composition(&inComposition), columnWidth(0), lineWidths(), numberWidths(), roomWidth(1), roomHeight(1),
      tiles(), textureScale(1), patchScale(1.0), detailed(false), beside(true), rowsWidth(0), rowsHeight(0)
{
    const int margin = DoomTextureLumpPainter::MARGIN;
    const int count = composition->getPatchCount();
    double widest = widestOf(DoomTextureCompositionPainter::getLabels(*composition),
        DoomTextureLumpPainter::FONT_SIZE, measurer);
    for ( int p = 0; p < count; p++ ) {
        // The lines of the selected patch are in the column: it does not change of width with the selection
        widest = java::Math::max(widest, widestOf(DoomTextureCompositionPainter::getPatchLabels(*composition, p),
            DoomTextureLumpPainter::FONT_SIZE, measurer));
        lineWidths.add(widestOf(DoomTextureCompositionPainter::getTileLabels(*composition, p, true),
            TILE_FONT_SIZE, measurer));
        numberWidths.add(widestOf(DoomTextureCompositionPainter::getTileLabels(*composition, p, false),
            TILE_FONT_SIZE, measurer));
    }
    columnWidth = static_cast<int>(java::Math::ceil(widest));
    roomWidth = java::Math::max(1, viewportWidth - 2 * margin - columnWidth - DoomTextureLumpPainter::GAP);
    roomHeight = java::Math::max(1, viewportHeight - 2 * margin);
    chooseScales();

    fits(textureScale, patchScale, detailed, beside);
    const int gap = DoomTextureLumpPainter::GAP;
    const int textureWidth = textureScale * composition->getTexture().getWidth();
    const int textureHeight = textureScale * composition->getTexture().getHeight();
    const int textureBlock = textureHeight + DoomTextureLumpPainter::LINE_HEIGHT;
    const int totalWidth = beside ? textureWidth + gap + rowsWidth : java::Math::max(textureWidth, rowsWidth);
    const int totalHeight =
        beside ? java::Math::max(textureBlock, rowsHeight) : textureBlock + gap + rowsHeight;
    const int left = margin + java::Math::max(0, roomWidth - totalWidth) / 2;
    const int top = margin + java::Math::max(0, roomHeight - totalHeight) / 2;
    const int textureLeft = beside ? left : left + (totalWidth - textureWidth) / 2;
    const int textureTop = beside ? top + (totalHeight - textureBlock) / 2 : top;
    texture[0] = textureLeft;
    texture[1] = textureTop;
    texture[2] = textureLeft + textureWidth;
    texture[3] = textureTop + textureHeight;
    const int rowsLeft = beside ? left + textureWidth + gap : left + (totalWidth - rowsWidth) / 2;
    const int rowsTop = beside ? top + (totalHeight - rowsHeight) / 2 : top + textureBlock + gap;
    for ( int i = 0; i < 4 * count; i++ ) {
        tiles.set(i, tiles.get(i) + (i % 2 == 0 ? rowsLeft : rowsTop));
    }
}

double DoomTextureCompositionLayout::widestOf(const java::ArrayList<java::String>& labels, int fontSize,
                                              const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double width = 0.0;
    for ( int i = 0; i < labels.size(); i++ ) {
        width = java::Math::max(width, static_cast<double>(measurer->getTextWidth(labels.get(i), fontSize)));
    }
    return width;
}

void DoomTextureCompositionLayout::chooseScales()
{
    const DoomPicture& picture = composition->getTexture();
    const int largest = picture.isEmpty() ? 1 :
        java::Math::max(1, java::Math::min(roomWidth / picture.getWidth(), roomHeight / picture.getHeight()));
    for ( int lines = 1; lines >= 0; lines-- ) {
        for ( int scale = largest; scale >= 1; scale-- ) {
            if ( choose(scale, scale, lines == 1, largest) ) {
                return;
            }
        }
    }
    for ( int fraction = 2; fraction <= SMALLEST_FRACTION; fraction *= 2 ) {
        if ( choose(1, 1.0 / fraction, false, 1) ) {
            return;
        }
    }
    textureScale = 1;
    patchScale = 1.0 / SMALLEST_FRACTION;
    detailed = false;
    beside = true;
}

bool DoomTextureCompositionLayout::choose(int scale, double ofPatches, bool withLines, int largest)
{
    bool chosen = false;
    for ( int side = 1; side >= 0; side-- ) {
        int candidate = scale;
        if ( !fits(candidate, ofPatches, withLines, side == 1) ) {
            continue;
        }
        while ( candidate < largest && fits(candidate + 1, ofPatches, withLines, side == 1) ) {
            candidate++;
        }
        if ( !chosen || candidate > textureScale ) {
            textureScale = candidate;
            patchScale = ofPatches;
            detailed = withLines;
            beside = side == 1;
            chosen = true;
        }
    }
    return chosen;
}

bool DoomTextureCompositionLayout::fits(int scale, double ofPatches, bool withLines, bool atTheSide)
{
    const int width = scale * composition->getTexture().getWidth();
    const int height = scale * composition->getTexture().getHeight() + DoomTextureLumpPainter::LINE_HEIGHT;
    const int gap = DoomTextureLumpPainter::GAP;
    const int freeWidth = atTheSide ? roomWidth - width - gap : roomWidth;
    const int freeHeight = atTheSide ? roomHeight : roomHeight - height - gap;
    return arrange(java::Math::max(1, freeWidth), ofPatches, withLines) && width <= roomWidth &&
        height <= roomHeight && rowsHeight <= freeHeight;
}

bool DoomTextureCompositionLayout::arrange(int width, double scale, bool withLines)
{
    const int linesHeight = (withLines ? 2 : 1) * TILE_LINE_HEIGHT;
    bool narrow = true;
    int x = 0;
    int y = 0;
    int rowHeight = 0;
    tiles.clear();
    rowsWidth = 0;
    for ( int p = 0; p < composition->getPatchCount(); p++ ) {
        const DoomPicture& picture = composition->getPatchPicture(p);
        const int pictureWidth = static_cast<int>(java::Math::ceil(scale * picture.getWidth()));
        const int pictureHeight = static_cast<int>(java::Math::ceil(scale * picture.getHeight()));
        const int tileWidth = java::Math::max(pictureWidth,
            static_cast<int>(java::Math::ceil(withLines ? lineWidths.get(p) : numberWidths.get(p))));
        if ( x > 0 && x + tileWidth > width ) {
            x = 0;
            y += rowHeight + TILE_GAP;
            rowHeight = 0;
        }
        narrow = narrow && tileWidth <= width;
        tiles.add(x);
        tiles.add(y + linesHeight);
        tiles.add(x + pictureWidth);
        tiles.add(y + linesHeight + pictureHeight);
        rowsWidth = java::Math::max(rowsWidth, x + tileWidth);
        rowHeight = java::Math::max(rowHeight, linesHeight + pictureHeight);
        x += tileWidth + TILE_GAP;
    }
    rowsHeight = y + rowHeight;
    return narrow;
}

void DoomTextureCompositionLayout::getTextureRectangle(int outRectangle[4]) const
{
    for ( int i = 0; i < 4; i++ ) {
        outRectangle[i] = texture[i];
    }
}

void DoomTextureCompositionLayout::getPatchRectangle(int patch, int outRectangle[4]) const
{
    for ( int i = 0; i < 4; i++ ) {
        outRectangle[i] = tiles.get(4 * patch + i);
    }
}

bool DoomTextureCompositionLayout::getPatchFrame(int patch, int outRectangle[4]) const
{
    const DoomPicture& picture = composition->getPatchPicture(patch);
    const int x = composition->getPlacement(patch).getOriginX();
    const int y = composition->getPlacement(patch).getOriginY();
    const int left = java::Math::max(0, x);
    const int top = java::Math::max(0, y);
    const int right = java::Math::min(composition->getTexture().getWidth(), x + picture.getWidth());
    const int bottom = java::Math::min(composition->getTexture().getHeight(), y + picture.getHeight());
    if ( right <= left || bottom <= top ) {
        return false;
    }
    outRectangle[0] = texture[0] + textureScale * left;
    outRectangle[1] = texture[1] + textureScale * top;
    outRectangle[2] = texture[0] + textureScale * right;
    outRectangle[3] = texture[1] + textureScale * bottom;
    return true;
}
