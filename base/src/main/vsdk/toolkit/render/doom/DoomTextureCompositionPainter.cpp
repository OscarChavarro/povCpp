#include "vsdk/toolkit/render/doom/DoomTextureCompositionPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/media/doom/DoomPatchPlacement.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomTextureComposition.h"
#include "vsdk/toolkit/media/doom/DoomTextureDefinition.h"
#include "vsdk/toolkit/render/doom/DoomTextureCompositionLayout.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr double DoomTextureCompositionPainter::FRAME_WIDTH;
constexpr double DoomTextureCompositionPainter::SELECTED_FRAME_WIDTH;

ColorRgb DoomTextureCompositionPainter::getPatchColor(int patch)
{
    return PastelColors::colorOf(0.0, patch);
}

java::ArrayList<java::String> DoomTextureCompositionPainter::getLabels(const DoomTextureComposition& composition)
{
    const DoomTextureDefinition& definition = composition.getDefinition();
    const int count = composition.getPatchCount();
    java::ArrayList<java::String> labels;
    labels.add(definition.getName());
    labels.add("Type: WALL TEXTURE");
    labels.add(java::String::valueOf(definition.getWidth()) + " x " + java::String::valueOf(definition.getHeight()) +
               " pixels, " + java::String::valueOf(count) + (count == 1 ? " patch" : " patches"));
    labels.add(composition.getLump() + ", texture[" + java::String::valueOf(composition.getIndex()) + "]");
    return labels;
}

java::ArrayList<java::String> DoomTextureCompositionPainter::getPatchLabels(const DoomTextureComposition& composition,
                                                                            int patch)
{
    const DoomPicture& picture = composition.getPatchPicture(patch);
    java::ArrayList<java::String> labels;
    labels.add(java::String("patch[") + java::String::valueOf(patch) + "]: " +
               composition.getPlacement(patch).getPatchName());
    labels.add(getPlaceLabel(composition, patch));
    labels.add(picture.isEmpty() ? java::String("not in the WAD") :
        java::String::valueOf(picture.getWidth()) + " x " + java::String::valueOf(picture.getHeight()) + " pixels");
    return labels;
}

java::String DoomTextureCompositionPainter::getPlaceLabel(const DoomTextureComposition& composition, int patch)
{
    const DoomPatchPlacement& placement = composition.getPlacement(patch);
    return java::String("PNAMES[") + java::String::valueOf(placement.getPatchIndex()) + "] at (" +
        java::String::valueOf(placement.getOriginX()) + ", " + java::String::valueOf(placement.getOriginY()) + ")";
}

java::ArrayList<java::String> DoomTextureCompositionPainter::getTileLabels(const DoomTextureComposition& composition,
                                                                           int patch, bool detailed)
{
    java::ArrayList<java::String> labels;
    if ( !detailed ) {
        labels.add(java::String::valueOf(patch));
        return labels;
    }
    labels.add(java::String::valueOf(patch) + ": " + composition.getPlacement(patch).getPatchName());
    labels.add(getPlaceLabel(composition, patch));
    return labels;
}

java::String DoomTextureCompositionPainter::getScaleLabel(const DoomTextureCompositionLayout& layout)
{
    const double patchScale = layout.getPatchScale();
    const java::String label = java::String("Scale ") + java::String::valueOf(layout.getTextureScale()) + ":1";
    if ( patchScale == layout.getTextureScale() ) {
        return label;
    }
    return label + ", patches " + (patchScale < 1.0 ?
        java::String("1:") + java::String::valueOf(static_cast<int>(java::Math::round(1.0 / patchScale))) :
        java::String::valueOf(static_cast<int>(patchScale)) + ":1");
}

void DoomTextureCompositionPainter::addLabel(Gizmo2DDrawList* out, const java::String& text, double left, double top,
                                             const ColorRgb& color, int fontSize, int lineHeight,
                                             const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const double width = measurer->getTextWidth(text, fontSize);
    out->addOverlayRectangle(left - 3.0, top + 1.0, width + 6.0, lineHeight - 2.0, ColorRgb(0.0, 0.0, 0.0));
    out->addOverlayLabel(left + width / 2.0, top + lineHeight / 2.0, text, color, fontSize,
        Gizmo2DDrawList::Alignment::CENTER);
}

double DoomTextureCompositionPainter::addColumn(Gizmo2DDrawList* out, const java::ArrayList<java::String>& labels,
                                                double top, const ColorRgb& color, int viewportWidth,
                                                const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const int fontSize = DoomTextureLumpPainter::FONT_SIZE;
    const int lineHeight = DoomTextureLumpPainter::LINE_HEIGHT;
    double lineTop = top;
    for ( int i = 0; i < labels.size(); i++ ) {
        const double width = measurer->getTextWidth(labels.get(i), fontSize);
        addLabel(out, labels.get(i), viewportWidth - DoomTextureLumpPainter::MARGIN - width, lineTop, color, fontSize,
            lineHeight, measurer);
        lineTop += lineHeight;
    }
    return lineTop;
}

void DoomTextureCompositionPainter::addFrame(Gizmo2DDrawList* out, const int r[4], double distance,
                                             const ColorRgb& color, double width)
{
    const double left = r[0] - distance;
    const double top = r[1] - distance;
    const double right = r[2] + distance;
    const double bottom = r[3] + distance;
    const double corner = width / 2.0;
    out->addOverlayLine(left - corner, top, right + corner, top, color, width);
    out->addOverlayLine(right, top, right, bottom, color, width);
    out->addOverlayLine(right + corner, bottom, left - corner, bottom, color, width);
    out->addOverlayLine(left, bottom, left, top, color, width);
}

bool DoomTextureCompositionPainter::overlaps(const java::ArrayList<int>& rectangles, const int r[4])
{
    for ( int i = 0; i + 3 < rectangles.size(); i += 4 ) {
        if ( r[0] < rectangles.get(i + 2) && rectangles.get(i) < r[2] && r[1] < rectangles.get(i + 3) &&
             rectangles.get(i + 1) < r[3] ) {
            return true;
        }
    }
    return false;
}

void DoomTextureCompositionPainter::addNumbers(Gizmo2DDrawList* out, const DoomTextureComposition& composition,
                                               const DoomTextureCompositionLayout& layout, int selectedPatch,
                                               const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const int fontSize = DoomTextureCompositionLayout::TILE_FONT_SIZE;
    const int lineHeight = DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
    java::ArrayList<int> numbers;
    for ( int p = 0; p < composition.getPatchCount(); p++ ) {
        int frame[4];
        if ( !layout.getPatchFrame(p, frame) ) {
            continue;
        }
        const java::String text = java::String::valueOf(p);
        const int width = measurer->getTextWidth(text, fontSize) + 6;
        int number[4] = { frame[0] + 3, frame[1] + 3, frame[0] + 3 + width, frame[1] + 3 + lineHeight };
        while ( number[2] <= frame[2] && overlaps(numbers, number) ) {
            number[0] += width;
            number[2] += width;
        }
        if ( number[2] <= frame[2] && number[3] <= frame[3] ) {
            for ( int i = 0; i < 4; i++ ) {
                numbers.add(number[i]);
            }
            addLabel(out, text, number[0] + 3.0, number[1],
                p == selectedPatch ? ColorRgb(1.0, 1.0, 1.0) : getPatchColor(p), fontSize, lineHeight, measurer);
        }
    }
}

void DoomTextureCompositionPainter::paint(Gizmo2DDrawList* out, const DoomTextureComposition& composition,
                                          const DoomTextureCompositionLayout& layout, int selectedPatch,
                                          int viewportWidth, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const int fontSize = DoomTextureLumpPainter::FONT_SIZE;
    const int lineHeight = DoomTextureLumpPainter::LINE_HEIGHT;
    const bool selected = selectedPatch >= 0 && selectedPatch < composition.getPatchCount();
    const double top =
        addColumn(out, getLabels(composition), DoomTextureLumpPainter::MARGIN, white, viewportWidth, measurer);
    if ( selected ) {
        addColumn(out, getPatchLabels(composition, selectedPatch), top + lineHeight / 2.0,
            getPatchColor(selectedPatch), viewportWidth, measurer);
    }

    int texture[4];
    layout.getTextureRectangle(texture);
    const java::String scale = getScaleLabel(layout);
    addFrame(out, texture, FRAME_WIDTH / 2.0, white, FRAME_WIDTH);
    addLabel(out, scale, (texture[0] + texture[2] - measurer->getTextWidth(scale, fontSize)) / 2.0,
        texture[3] + 4.0, white, fontSize, lineHeight, measurer);
    for ( int p = 0; p < composition.getPatchCount(); p++ ) {
        const ColorRgb color = getPatchColor(p);
        int frame[4];
        if ( layout.getPatchFrame(p, frame) ) {
            addFrame(out, frame, -FRAME_WIDTH / 2.0, color, FRAME_WIDTH);
        }
        int tile[4];
        layout.getPatchRectangle(p, tile);
        const java::ArrayList<java::String> lines = getTileLabels(composition, p, layout.isDetailed());
        const int tileLine = DoomTextureCompositionLayout::TILE_LINE_HEIGHT;
        for ( int i = 0; i < lines.size(); i++ ) {
            addLabel(out, lines.get(i), tile[0], tile[1] - 3.0 - (lines.size() - i) * tileLine,
                p == selectedPatch ? white : color, DoomTextureCompositionLayout::TILE_FONT_SIZE, tileLine, measurer);
        }
        if ( tile[2] > tile[0] && p != selectedPatch ) {
            addFrame(out, tile, FRAME_WIDTH / 2.0, color, FRAME_WIDTH);
        }
    }
    if ( selected ) {
        int frame[4];
        if ( layout.getPatchFrame(selectedPatch, frame) ) {
            addFrame(out, frame, -SELECTED_FRAME_WIDTH / 2.0, white, SELECTED_FRAME_WIDTH);
        }
        int tile[4];
        layout.getPatchRectangle(selectedPatch, tile);
        if ( tile[2] > tile[0] ) {
            addFrame(out, tile, SELECTED_FRAME_WIDTH / 2.0, white, SELECTED_FRAME_WIDTH);
        }
    }
    addNumbers(out, composition, layout, selectedPatch, measurer);
}
