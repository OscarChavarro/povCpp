#include "vsdk/toolkit/render/doom/DoomSectorReachPairPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomSectorReachPair.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

namespace {

const ColorRgb WHITE(1.0, 1.0, 1.0);
const ColorRgb RED(1.0, 0.45, 0.40);
const ColorRgb GREEN(0.55, 1.0, 0.55);
const ColorRgb GRAY(0.75, 0.75, 0.75);

}

void DoomSectorReachPairPainter::paintHud(Gizmo2DDrawList* out,
                                          const DoomSectorReachPair& pair)
{
    const java::ArrayList<java::String> rows = getHudRows(pair);
    const ColorRgb& bitColor =
        !pair.isCovered() ? GRAY : (pair.isRejected() ? RED : GREEN);
    for ( int i = 0; i < rows.size(); i++ ) {
        out->addOverlayLabel(DoomBspLeafPainter::HUD_MARGIN,
            DoomBspLeafPainter::HUD_TOP +
                (i + 1) * DoomBspLeafPainter::HUD_ROW_HEIGHT,
            rows.get(i), i == 0 ? WHITE : bitColor,
            DoomBspLeafPainter::HUD_FONT_SIZE,
            Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}

java::ArrayList<java::String> DoomSectorReachPairPainter::getHudRows(
    const DoomSectorReachPair& pair)
{
    java::ArrayList<java::String> rows;
    rows.add(java::String("Reject: sector ") +
        java::String::valueOf(pair.getFrom()) + " to sector " +
        java::String::valueOf(pair.getTo()));
    if ( !pair.isCovered() ) {
        rows.add(java::String(
            "no bit: the lump is shorter than the sectors need"));
    }
    else if ( pair.isRejected() ) {
        rows.add(java::String("bit 1: rejected, the sight is not checked"));
    }
    else {
        rows.add(java::String("bit 0: the sight is checked"));
    }
    return rows;
}
