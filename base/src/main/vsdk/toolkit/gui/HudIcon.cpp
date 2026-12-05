#include "java/io/File.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/HudIcon.h"
#include "vsdk/toolkit/gui/KeyEvent.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBPixel.h"

HudIcon::HudIcon(int x, int y, int xSize, int ySize,
    const char* imageFilename, int keyEvent) :
    image(nullptr), x(x), y(y), xSize(xSize), ySize(ySize), keyEvent(keyEvent)
{
    if ( imageFilename != nullptr ) {
        loadImage(imageFilename);
    }
}

HudIcon::~HudIcon()
{
    delete image;
}

void HudIcon::loadImage(const char* imageFilename)
{
    RGBAImageUncompressed* loaded = nullptr;
    try {
        loaded = ImagePersistence::importRGBA(java::File(imageFilename));
    }
    catch ( const java::Exception& e ) {
        Logger::reportMessageWithException("HudIcon", Logger::WARNING,
            "HudIcon", "Image not found", &e);
        return;
    }
    if ( loaded == nullptr ) {
        Logger::reportMessage("HudIcon", Logger::WARNING, "HudIcon",
            "Image not found");
        return;
    }
    image = loaded;
    if ( xSize == 0 ) {
        xSize = image->getXSize();
    }
    if ( ySize == 0 ) {
        ySize = image->getYSize();
    }
}

int HudIcon::effectiveXSize() const
{
    if ( xSize > 0 || image == nullptr ) {
        return xSize > 0 ? xSize : 0;
    }
    return image->getXSize();
}

int HudIcon::effectiveYSize() const
{
    if ( ySize > 0 || image == nullptr ) {
        return ySize > 0 ? ySize : 0;
    }
    return image->getYSize();
}

int HudIcon::resolve(int position, int size, int viewportSize)
{
    if ( position < 0 ) {
        return viewportSize - size + position;
    }
    return position;
}

bool HudIcon::doIntersection(int inX, int inY, const Camera& c) const
{
    return doIntersectionWithMargin(inX, inY, 0, c);
}

bool HudIcon::doIntersectionWithGravity(int inX, int inY, int gravity,
    const Camera& c) const
{
    return doIntersection(inX, inY, c) ||
        doIntersectionWithMargin(inX, inY, gravity, c);
}

bool HudIcon::doIntersectionWithMargin(int inX, int inY, int margin,
    const Camera& c) const
{
    int currentXSize = effectiveXSize();
    int currentYSize = effectiveYSize();
    int xx = resolve(x, currentXSize, (int)c.getViewportXSize());
    int yy = resolve(y, currentYSize, (int)c.getViewportYSize());

    return inX >= xx - margin && inX <= xx + margin + currentXSize &&
        inY >= yy - margin && inY <= yy + margin + currentYSize;
}

java::String HudIcon::getMapTag(const java::String& baseUrl) const
{
    return java::String("    <AREA SHAPE=\"rect\" COORDS=\"") +
        java::String::valueOf(getX()) + ", " +
        java::String::valueOf(getY()) + ", " +
        java::String::valueOf(getX() + xSize) + ", " +
        java::String::valueOf(getY() + ySize) + "\" HREF=\"" +
        baseUrl + KeyEvent::getKeyName(getKeyEvent()) + "\" " +
        "style=\"cursor: default;\"" +
        "/>";
}

void HudIcon::overWritePixels(Image* output) const
{
    if ( image == nullptr ) {
        return;
    }

    int myXSize = image->getXSize();
    int myYSize = image->getYSize();
    int left = resolve(x, myXSize, output->getXSize());
    int top = resolve(y, myYSize, output->getYSize());
    RGBAPixel origin;
    RGBPixel target;

    for ( int xi = 0; xi < myXSize; xi++ ) {
        int outX = xi + left;
        if ( outX < 0 || outX >= output->getXSize() ) {
            continue;
        }
        for ( int yi = 0; yi < myYSize; yi++ ) {
            int outY = yi + top;
            if ( outY < 0 || outY >= output->getYSize() ) {
                continue;
            }
            image->getPixelRgba(xi, yi, &origin);
            if ( (int)(unsigned char)origin.a > 250 ) {
                target.r = origin.r;
                target.g = origin.g;
                target.b = origin.b;
                output->putPixelRgb(outX, outY, &target);
            }
        }
    }
}

RGBAImageUncompressed* HudIcon::getImage() const
{
    return image;
}

void HudIcon::setImage(RGBAImageUncompressed* newImage)
{
    if ( newImage != image ) {
        delete image;
    }
    image = newImage;
}

java::String HudIcon::toString() const
{
    return java::String("ICON -> x:") + java::String::valueOf(getX()) +
        " y: " + java::String::valueOf(getY()) +
        " xSize: " + java::String::valueOf(xSize) +
        " ySize: " + java::String::valueOf(ySize) +
        " img: " + (image != nullptr ? "LOADED" : "null") +
        " keyEvent: " + KeyEvent::getKeyName(getKeyEvent()) + "\n";
}

int HudIcon::getX() const { return x; }
void HudIcon::setX(int value) { x = value; }
int HudIcon::getY() const { return y; }
void HudIcon::setY(int value) { y = value; }
int HudIcon::getKeyEvent() const { return keyEvent; }
