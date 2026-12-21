#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/render/MediaPlayerBarPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr int MediaPlayerBarPainter::FONT_SIZE;
constexpr double MediaPlayerBarPainter::PADDING;
constexpr double MediaPlayerBarPainter::LINE_HEIGHT;
constexpr double MediaPlayerBarPainter::SHADOW_OFFSET;

java::String MediaPlayerBarPainter::getStateName(int state)
{
    switch ( state ) {
        case MediaPlayerBar::PLAYING:
            return "playing";
        case MediaPlayerBar::PAUSED:
            return "paused";
        default:
            return "stopped";
    }
}

java::String MediaPlayerBarPainter::getTimeText(const MediaPlayerBar& bar)
{
    return MediaPlayerBar::formatTime(bar.getPosition()) + " / " + MediaPlayerBar::formatTime(bar.getDuration()) +
        "  " + getStateName(bar.getState());
}

void MediaPlayerBarPainter::paint(Gizmo2DDrawList* out, const MediaPlayerBar& bar,
                                  const InputGizmo2DPainter::TextMeasurer& measurer)
{
    const double left = bar.getPanelX() + bar.getPanelWidth() + PADDING;
    const double middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
    const java::String& title = bar.getTitle();
    if ( title.isEmpty() ) {
        addText(out, measurer, getTimeText(bar), left, middle);
        return;
    }
    addText(out, measurer, title, left, middle - LINE_HEIGHT / 2.0);
    addText(out, measurer, getTimeText(bar), left, middle + LINE_HEIGHT / 2.0);
}

void MediaPlayerBarPainter::addText(Gizmo2DDrawList* out, const InputGizmo2DPainter::TextMeasurer& measurer,
                                    const java::String& text, double left, double middle)
{
    const double x = left + measurer.getTextWidth(text, FONT_SIZE) / 2.0;
    out->addOverlayLabel(x + SHADOW_OFFSET, middle + SHADOW_OFFSET, text, ColorRgb(0.0, 0.0, 0.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
    out->addOverlayLabel(x, middle, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE, Gizmo2DDrawList::Alignment::CENTER);
}
