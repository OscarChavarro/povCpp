#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr int DoomTextureLumpPainter::MINI;
constexpr int DoomTextureLumpPainter::BIG;
constexpr int DoomTextureLumpPainter::ANIMATION;
constexpr int DoomTextureLumpPainter::MARGIN;
constexpr int DoomTextureLumpPainter::GAP;
constexpr int DoomTextureLumpPainter::FONT_SIZE;
constexpr int DoomTextureLumpPainter::LINE_HEIGHT;
constexpr double DoomTextureLumpPainter::FRAME_WIDTH;
constexpr double DoomTextureLumpPainter::ORIGIN_ARM;

java::ArrayList<java::String> DoomTextureLumpPainter::getLabels(const DoomTextureLump& texture)
{
    java::ArrayList<java::String> labels;
    labels.add(texture.getName());
    labels.add(java::String("Type: ") + texture.getKindName());
    labels.add(java::String::valueOf(texture.getWidth()) + " x " + java::String::valueOf(texture.getHeight()) +
               " pixels, " + java::String::valueOf(texture.getByteSize()) + " bytes");
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        addSpriteLabels(labels, texture);
        return labels;
    }
    if ( texture.getKind() == DoomTextureLump::HUD || texture.getKind() == DoomTextureLump::GUI ||
         texture.getKind() == DoomTextureLump::FONT ) {
        labels.add(getOffsetsLabel(texture));
    }
    if ( texture.isAnimated() ) {
        labels.add(java::String("Frame ") + java::String::valueOf(texture.getOwnFrame() + 1) + " of " +
                   java::String::valueOf(texture.getFrameCount()) + " of the animation " +
                   texture.getAnimationName());
        const java::String wallTexture = texture.getFrameTexture(texture.getOwnFrame());
        if ( !wallTexture.isEmpty() ) {
            labels.add(java::String("Patch of the wall texture ") + wallTexture);
        }
    }
    return labels;
}

java::String DoomTextureLumpPainter::getOffsetsLabel(const DoomTextureLump& texture)
{
    return java::String("Offsets: left ") + java::String::valueOf(texture.getPicture().getLeftOffset()) + ", top " +
        java::String::valueOf(texture.getPicture().getTopOffset());
}

void DoomTextureLumpPainter::addSpriteLabels(java::ArrayList<java::String>& labels, const DoomTextureLump& texture)
{
    const java::String& name = texture.getName();
    if ( texture.getAnimationName().isEmpty() ) {
        labels.add(getOffsetsLabel(texture));
        return;
    }
    const java::String angle = name.charAt(5) == '0' ? java::String("every angle") :
        java::String("angle ") + name.charAt(5);
    java::String mirror;
    if ( name.length() >= 8 ) {
        if ( name.charAt(6) != name.charAt(4) ) {
            mirror = java::String("frame ") + name.charAt(6) + ", ";
        }
        mirror = mirror + "angle " + name.charAt(7) + " mirrored";
    }
    labels.add(java::String("Sprite ") + texture.getAnimationName() + ", frame " + name.charAt(4) + ", " + angle +
               (mirror.isEmpty() ? java::String("") : java::String(" and ") + mirror));
    labels.add(getOffsetsLabel(texture));
    if ( texture.isAnimated() ) {
        labels.add(java::String("Frame ") + java::String::valueOf(texture.getOwnFrame() + 1) + " of " +
                   java::String::valueOf(texture.getFrameCount()) + " of " + texture.getAnimationName() +
                   " from the angle " + java::String::valueOf(texture.getAngle()));
    }
}

java::ArrayList<java::String> DoomTextureLumpPainter::getAnimationLabels(const DoomTextureLump& texture, int frame)
{
    java::ArrayList<java::String> labels;
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        labels.add(java::String("Sprite ") + texture.getAnimationName() + " from the angle " +
                   java::String::valueOf(texture.getAngle()) + ": " +
                   java::String::valueOf(texture.getFrameCount()) + " frames of " +
                   java::String::valueOf(DoomPictureAnimationRangeUtil::TICS_PER_FRAME) + " tics");
        labels.add(java::String("Frame ") + texture.getFrameLetter(frame) + ": " + texture.getFrameName(frame) +
                   (texture.isFrameMirrored(frame) ? " mirrored" : ""));
        return labels;
    }
    labels.add(java::String("Animation ") + texture.getAnimationName() + ": " +
               java::String::valueOf(texture.getFrameCount()) + " frames of " +
               java::String::valueOf(DoomPictureAnimationRangeUtil::TICS_PER_FRAME) + " tics");
    const java::String wallTexture = texture.getFrameTexture(frame);
    labels.add(java::String("Frame ") + java::String::valueOf(frame + 1) + ": " + texture.getFrameName(frame) +
               (wallTexture.isEmpty() ? java::String("") : java::String(" of ") + wallTexture));
    return labels;
}

java::String DoomTextureLumpPainter::getScaleLabel(int scale)
{
    return java::String("Scale ") + java::String::valueOf(scale) + ":1";
}

double DoomTextureLumpPainter::widestLabel(const java::ArrayList<java::String>& labels,
                                           const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double width = 0.0;
    for ( int i = 0; i < labels.size(); i++ ) {
        width = java::Math::max(width, static_cast<double>(measurer->getTextWidth(labels.get(i), FONT_SIZE)));
    }
    return width;
}

int DoomTextureLumpPainter::getMiniWidth(const DoomTextureLump& texture,
                                         const InputGizmo2DPainter::TextMeasurer* measurer)
{
    return static_cast<int>(java::Math::ceil(java::Math::max(static_cast<double>(texture.getWidth()),
        widestLabel(getLabels(texture), measurer))));
}

int DoomTextureLumpPainter::getAnimationWidth(const DoomTextureLump& texture,
                                              const InputGizmo2DPainter::TextMeasurer* measurer)
{
    if ( !texture.isAnimated() ) {
        return 0;
    }
    double width = 0.0;
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        int bounds[4];
        getSpriteBounds(texture, bounds);
        width = bounds[2];
    }
    for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
        width = java::Math::max(width, java::Math::max(static_cast<double>(texture.getFrame(frame).getWidth()),
            widestLabel(getAnimationLabels(texture, frame), measurer)));
    }
    return static_cast<int>(java::Math::ceil(width));
}

void DoomTextureLumpPainter::getSpriteBounds(const DoomTextureLump& texture, int outBounds[4])
{
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
    for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
        const DoomPicture& picture = texture.getFrame(frame);
        left = java::Math::max(left, picture.getLeftOffset());
        right = java::Math::max(right, picture.getWidth() - picture.getLeftOffset());
        top = java::Math::max(top, picture.getTopOffset());
        bottom = java::Math::max(bottom, picture.getHeight() - picture.getTopOffset());
    }
    outBounds[0] = left;
    outBounds[1] = top;
    outBounds[2] = left + right;
    outBounds[3] = top + bottom;
}

int DoomTextureLumpPainter::getColumnWidth(const DoomTextureLump& texture,
                                           const InputGizmo2DPainter::TextMeasurer* measurer)
{
    return java::Math::max(getMiniWidth(texture, measurer), getAnimationWidth(texture, measurer));
}

int DoomTextureLumpPainter::getAnimationTop(const DoomTextureLump& texture)
{
    return MARGIN + getLabels(texture).size() * LINE_HEIGHT + texture.getHeight() + GAP;
}

int DoomTextureLumpPainter::getScale(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurer)
{
    int room[4];
    getRoom(texture, viewportWidth, viewportHeight, measurer, room);
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return 1;
    }
    const int scale = static_cast<int>(java::Math::floor(java::Math::min(
        static_cast<double>(room[2] - room[0]) / texture.getWidth(),
        static_cast<double>(room[3] - room[1]) / texture.getHeight())));
    return java::Math::max(1, scale);
}

void DoomTextureLumpPainter::getRoom(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurer, int outRoom[4])
{
    const int left = MARGIN;
    const int right = viewportWidth - MARGIN - getColumnWidth(texture, measurer) - GAP;
    const int bottom = viewportHeight - MARGIN - LINE_HEIGHT;
    outRoom[0] = left;
    outRoom[1] = MARGIN;
    outRoom[2] = java::Math::max(left, right);
    outRoom[3] = java::Math::max(static_cast<int>(MARGIN), bottom);
}

void DoomTextureLumpPainter::calculateRectangle(const DoomTextureLump& texture, int image, long long tic,
                                                int viewportWidth, int viewportHeight,
                                                const InputGizmo2DPainter::TextMeasurer* measurer,
                                                int outRectangle[4])
{
    const int width = texture.getWidth();
    const int height = texture.getHeight();
    const int right = viewportWidth - MARGIN;
    if ( image == MINI ) {
        const int top = MARGIN + getLabels(texture).size() * LINE_HEIGHT;
        outRectangle[0] = right - width;
        outRectangle[1] = top;
        outRectangle[2] = right;
        outRectangle[3] = top + height;
        return;
    }
    if ( image == ANIMATION && texture.getKind() == DoomTextureLump::SPRITE ) {
        const DoomPicture& picture = texture.getFrame(texture.getFrameAt(tic));
        int origin[2];
        getAnimationOrigin(texture, viewportWidth, origin);
        outRectangle[0] = origin[0] - picture.getLeftOffset();
        outRectangle[1] = origin[1] - picture.getTopOffset();
        outRectangle[2] = outRectangle[0] + picture.getWidth();
        outRectangle[3] = outRectangle[1] + picture.getHeight();
        return;
    }
    if ( image == ANIMATION ) {
        const int frameWidth = texture.getFrame(texture.getFrameAt(tic)).getWidth();
        const int frameHeight = texture.getFrame(texture.getFrameAt(tic)).getHeight();
        const int top = getAnimationTop(texture) + 2 * LINE_HEIGHT;
        outRectangle[0] = right - frameWidth;
        outRectangle[1] = top;
        outRectangle[2] = right;
        outRectangle[3] = top + frameHeight;
        return;
    }
    int room[4];
    getRoom(texture, viewportWidth, viewportHeight, measurer, room);
    const int scale = getScale(texture, viewportWidth, viewportHeight, measurer);
    const int left = static_cast<int>(java::Math::round(room[0] +
        java::Math::max(0, room[2] - room[0] - scale * width) / 2.0));
    const int top = static_cast<int>(java::Math::round(room[1] +
        java::Math::max(0, room[3] - room[1] - scale * height) / 2.0));
    outRectangle[0] = left;
    outRectangle[1] = top;
    outRectangle[2] = left + scale * width;
    outRectangle[3] = top + scale * height;
}

void DoomTextureLumpPainter::getAnimationOrigin(const DoomTextureLump& texture, int viewportWidth, int outOrigin[2])
{
    int bounds[4];
    getSpriteBounds(texture, bounds);
    const int right = viewportWidth - MARGIN;
    outOrigin[0] = right - bounds[2] + bounds[0];
    outOrigin[1] = getAnimationTop(texture) + 2 * LINE_HEIGHT + bounds[1];
}

void DoomTextureLumpPainter::addOrigin(Gizmo2DDrawList* out, double x, double y)
{
    const ColorRgb cyan(0.0, 1.0, 1.0);
    out->addOverlayLine(x - ORIGIN_ARM, y, x + ORIGIN_ARM, y, cyan, FRAME_WIDTH);
    out->addOverlayLine(x, y - ORIGIN_ARM, x, y + ORIGIN_ARM, cyan, FRAME_WIDTH);
}

void DoomTextureLumpPainter::addLabel(Gizmo2DDrawList* out, const java::String& text, double x, double top,
                                      bool alignRight, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const double width = measurer->getTextWidth(text, FONT_SIZE);
    const double left = alignRight ? x - width : x;
    out->addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, LINE_HEIGHT - 4.0, ColorRgb(0.0, 0.0, 0.0));
    out->addOverlayLabel(left + width / 2.0, top + LINE_HEIGHT / 2.0, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomTextureLumpPainter::addFrame(Gizmo2DDrawList* out, const int r[4])
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double d = FRAME_WIDTH / 2.0;
    out->addOverlayLine(r[0] - d, r[1] - d, r[2] + d, r[1] - d, white, FRAME_WIDTH);
    out->addOverlayLine(r[2] + d, r[1] - d, r[2] + d, r[3] + d, white, FRAME_WIDTH);
    out->addOverlayLine(r[2] + d, r[3] + d, r[0] - d, r[3] + d, white, FRAME_WIDTH);
    out->addOverlayLine(r[0] - d, r[3] + d, r[0] - d, r[1] - d, white, FRAME_WIDTH);
}

void DoomTextureLumpPainter::paint(Gizmo2DDrawList* out, const DoomTextureLump& texture, long long tic,
                                   int viewportWidth, int viewportHeight,
                                   const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const java::ArrayList<java::String> labels = getLabels(texture);
    for ( int i = 0; i < labels.size(); i++ ) {
        addLabel(out, labels.get(i), viewportWidth - MARGIN, MARGIN + i * LINE_HEIGHT, true, measurer);
    }
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return;
    }
    int mini[4];
    calculateRectangle(texture, MINI, tic, viewportWidth, viewportHeight, measurer, mini);
    addFrame(out, mini);
    int big[4];
    calculateRectangle(texture, BIG, tic, viewportWidth, viewportHeight, measurer, big);
    addFrame(out, big);
    const java::String scaleLabel = getScaleLabel(getScale(texture, viewportWidth, viewportHeight, measurer));
    const double scaleWidth = measurer->getTextWidth(scaleLabel, FONT_SIZE);
    addLabel(out, scaleLabel, (big[0] + big[2] - scaleWidth) / 2.0, big[3] + 4.0, false, measurer);
    const bool sprite = texture.getKind() == DoomTextureLump::SPRITE;
    if ( sprite ) {
        const int scale = getScale(texture, viewportWidth, viewportHeight, measurer);
        addOrigin(out, big[0] + scale * texture.getPicture().getLeftOffset(),
            big[1] + scale * texture.getPicture().getTopOffset());
    }
    if ( !texture.isAnimated() ) {
        return;
    }
    const int frame = texture.getFrameAt(tic);
    const java::ArrayList<java::String> animationLabels = getAnimationLabels(texture, frame);
    const int animationTop = getAnimationTop(texture);
    for ( int i = 0; i < animationLabels.size(); i++ ) {
        addLabel(out, animationLabels.get(i), viewportWidth - MARGIN, animationTop + i * LINE_HEIGHT, true,
            measurer);
    }
    if ( texture.getFrame(frame).getWidth() > 0 ) {
        int animation[4];
        calculateRectangle(texture, ANIMATION, tic, viewportWidth, viewportHeight, measurer, animation);
        addFrame(out, animation);
    }
    if ( sprite ) {
        int origin[2];
        getAnimationOrigin(texture, viewportWidth, origin);
        addOrigin(out, origin[0], origin[1]);
    }
}
