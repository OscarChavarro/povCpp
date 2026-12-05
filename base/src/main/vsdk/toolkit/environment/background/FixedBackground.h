#ifndef __FIXED_BACKGROUND__
#define __FIXED_BACKGROUND__

#include "vsdk/toolkit/environment/background/Background.h"

class Camera;
class RGBAImageUncompressed;

/**
Background defined by a fixed image. Image and camera are referenced, not
owned.
*/
class FixedBackground : public Background {
private:
    RGBAImageUncompressed* image;
    Camera* camera;

public:
    FixedBackground(Camera* camera, RGBAImageUncompressed* image);
    virtual ~FixedBackground() {}

    void setImage(RGBAImageUncompressed* image);
    RGBAImageUncompressed* getImage() const;

    /**
    The image covers the viewport of the camera: the projector ray of the pixel
    (x, y) gives the texel at the same relative position of the image.

    PRE: updateVectors() must be called on the camera after changing it.
    @param d viewing direction
    @return color as viewed in given direction from the camera, black if that
    direction does not cross the viewport. All the projectors of an orthogonal
    camera have the same direction, which gives the center of the image.
    */
    virtual ColorRgb colorInDireccion(const Vector3Dd& d) override;

    Camera* getCamera() const;
};

#endif
