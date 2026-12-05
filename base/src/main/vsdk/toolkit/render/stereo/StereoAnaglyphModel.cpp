#include "vsdk/toolkit/render/stereo/StereoAnaglyphModel.h"

constexpr double StereoAnaglyphModel::COLOR_MASK_THRESHOLD;
const ColorRgb StereoAnaglyphModel::DEFAULT_LEFT_COLOR(1, 0, 0);
const ColorRgb StereoAnaglyphModel::DEFAULT_RIGHT_COLOR(0, 0, 1);

StereoAnaglyphModel::StereoAnaglyphModel() :
    colorBlendMethod(true),
    leftColor(DEFAULT_LEFT_COLOR),
    rightColor(DEFAULT_RIGHT_COLOR)
{
}

void StereoAnaglyphModel::setBlendingMethod(bool blendColorMethod,
                                            const ColorRgb& leftColor,
                                            const ColorRgb& rightColor)
{
    this->colorBlendMethod = blendColorMethod;
    this->leftColor = leftColor;
    this->rightColor = rightColor;
}

bool StereoAnaglyphModel::isColorBlendMethod() const
{
    return colorBlendMethod;
}

ColorRgb StereoAnaglyphModel::getLeftColor() const
{
    return leftColor;
}

ColorRgb StereoAnaglyphModel::getRightColor() const
{
    return rightColor;
}

ColorRgb StereoAnaglyphModel::getEyeColor(bool leftEye) const
{
    return leftEye ? leftColor : rightColor;
}

ColorRgb StereoAnaglyphModel::calculateBlendColor(bool leftEye) const
{
    ColorRgb c = getEyeColor(leftEye);
    return ColorRgb(1 - c.r(), 1 - c.g(), 1 - c.b());
}

void StereoAnaglyphModel::calculateColorMask(bool leftEye,
                                             bool outMask[3]) const
{
    ColorRgb c = getEyeColor(leftEye);
    outMask[0] = c.r() > COLOR_MASK_THRESHOLD;
    outMask[1] = c.g() > COLOR_MASK_THRESHOLD;
    outMask[2] = c.b() > COLOR_MASK_THRESHOLD;
}
