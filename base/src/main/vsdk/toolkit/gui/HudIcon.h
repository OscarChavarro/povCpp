#ifndef __HUD_ICON__
#define __HUD_ICON__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/media/Image.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"

/**
A button-like image of a head-up display: an image at a position of the
viewport, with an interaction area and the key that a click on it means.

The position follows the X11 geometry style: a negative coordinate is the
distance from the right (or bottom) border of the viewport to the right (or
bottom) border of the icon. The size of the interaction area is the given
one, or that of the image when it is 0 or less.

C++ port note: the icon owns its image, and deletes it when it is replaced
or when the icon is destroyed.
*/
class HudIcon : public PresentationElement {
private:
    /// Image to show, can be null
    RGBAImageUncompressed* image;

    /// Position in the viewport, with 0, 0 at its top left corner; a
    /// negative value is measured from the right or bottom border
    int x;
    int y;

    /// Size of the interaction area; 0 or less means the size of the image
    int xSize;
    int ySize;

    /// Key code (see `KeyEvent`) that a click on the icon means
    int keyEvent;

    HudIcon(const HudIcon& other);
    HudIcon& operator=(const HudIcon& other);

    void loadImage(const char* imageFilename);
    int effectiveXSize() const;
    int effectiveYSize() const;
    static int resolve(int position, int size, int viewportSize);
    bool doIntersectionWithMargin(int inX, int inY, int margin,
        const Camera& c) const;

public:
    /**
    @param x horizontal position, negative from the right border
    @param y vertical position, negative from the bottom border
    @param xSize width of the interaction area, 0 for that of the image
    @param ySize height of the interaction area, 0 for that of the image
    @param imageFilename image to show, or null for none
    @param keyEvent key code that a click on the icon means
    */
    HudIcon(int x, int y, int xSize, int ySize, const char* imageFilename,
        int keyEvent);
    virtual ~HudIcon();

    /**
    Given a (x, y) coordinate in screen reference system (with 0, 0
    coordinate on top left corner of screen), this method determines if that
    coordinate falls between current hud icon.
    @param inX horizontal coordinate
    @param inY vertical coordinate
    @param c camera whose viewport holds the icon
    @return true if current coordinate lies inside HudIcon with respect to
    camera's viewport configuration, false otherwise
    */
    bool doIntersection(int inX, int inY, const Camera& c) const;

    /**
    As `doIntersection`, taking into account a gravity range around the
    interaction area.
    @param gravity pixels added around the interaction area
    */
    bool doIntersectionWithGravity(int inX, int inY, int gravity,
        const Camera& c) const;

    /**
    Generates a segment of HTML1 code to encode current icon over a map for
    simple image interaction.
    @param baseUrl prefix of the link, followed by the name of the key
    @return a string representing contents
    */
    java::String getMapTag(const java::String& baseUrl) const;

    /**
    Draws the opaque pixels of the image (alpha over 250) over an output
    image, at the position of the icon in it; the pixels that fall outside
    the output image are skipped.
    @param output Image to where pixels will be drawn
    */
    void overWritePixels(Image* output) const;

    RGBAImageUncompressed* getImage() const;

    /**
    @param image the image to show, owned by the icon from now on; the
    previous one is deleted
    */
    void setImage(RGBAImageUncompressed* image);

    java::String toString() const;
    int getX() const;
    void setX(int x);
    int getY() const;
    void setY(int y);

    /**
    @return the key code that a click on the icon means
    */
    int getKeyEvent() const;
};

#endif
