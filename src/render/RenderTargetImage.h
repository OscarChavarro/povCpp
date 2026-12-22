#ifndef __RENDER_TARGET_IMAGE__
#define __RENDER_TARGET_IMAGE__

#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/common/color/ColorRgba.h"

class RenderTargetImage : public Image {
  private:
    int xSize;
    int ySize;
    ColorRgba *pixels;

  public:
    RenderTargetImage();
    ~RenderTargetImage() override;

    void allocate(int width, int height);

    bool init(int width, int height) override;
    bool initNoFill(int width, int height) override;

    void putPixelRgb(int x, int y, RGBPixel* p) override;
    RGBPixel* getPixelRgb(int x, int y) const override;
    void getPixelRgb(int x, int y, RGBPixel* p) const override;

    int getXSize() const override { return xSize; }
    int getYSize() const override { return ySize; }

    ColorRgba *rowPointer(int y) { return &pixels[(long)y * xSize]; }
    void setPixel(int x, int y, const ColorRgba &c) { pixels[(long)y * xSize + x] = c; }
};

#endif
