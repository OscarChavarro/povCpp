#include <cmath>
#include "vsdk/toolkit/environment/background/FixedBackground.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"

FixedBackground::FixedBackground(Camera* camera, RGBAImageUncompressed* image)
    : image(image), camera(camera)
{
}

void FixedBackground::setImage(RGBAImageUncompressed* image)
{
    this->image = image;
}

RGBAImageUncompressed* FixedBackground::getImage() const
{
    return image;
}

// Image sampling is periodic, so the position is kept between the first and
// the last texel: one border does not bleed in to the opposite one.
static double toTexel(double position, int size)
{
    double last = ((double)(size - 1))/size;

    return position < 0.0 ? 0.0 : (position > last ? last : position);
}

ColorRgb FixedBackground::colorInDireccion(const Vector3Dd& d)
{
    Vector3Dd right = camera->getRightWithScale();
    Vector3Dd up = camera->getUpWithScale();
    double depth = d.dotProduct(camera->getFront());

    if ( depth < VSDK::EPSILON*d.length() ) {
        return ColorRgb();
    }

    // Inverse of CameraRaySampler::generateRay, (u, v) in the range [-0.5, 0.5]
    double u = d.dotProduct(right) / (2*depth*right.dotProduct(right));
    double v = d.dotProduct(up) / (2*depth*up.dotProduct(up));

    if ( std::abs(u) > 0.5 + VSDK::EPSILON || std::abs(v) > 0.5 + VSDK::EPSILON ) {
        return ColorRgb();
    }
    ColorRgb *sample = image->getColorRgbBiLinear(
        toTexel(u + 0.5, image->getXSize()),
        toTexel(0.5 - v - 1.0/camera->getViewportYSize(), image->getYSize()));
    ColorRgb color = *sample;

    delete sample;
    return color;
}

Camera* FixedBackground::getCamera() const
{
    return camera;
}
