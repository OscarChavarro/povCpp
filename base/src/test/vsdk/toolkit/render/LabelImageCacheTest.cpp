#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/LabelImageProvider.h"

/*
C++ counterpart of Java's `LabelImageCacheTest`. The images released by the
cache are owned by the caller, so the tests delete them.
*/
namespace {

/**
Rasterizes each character as a block of 7 x (font size) pixels, and keeps
the texts it was asked for.
*/
class FakeProvider : public LabelImageProvider {
public:
    java::ArrayList<java::String> texts;

    virtual RGBAImageUncompressed* createLabelImage(const java::String& text,
        const ColorRgb& /*color*/, int fontSize) override
    {
        RGBAImageUncompressed* image = new RGBAImageUncompressed();

        texts.add(text);
        image->init(7 * (int)text.length(), fontSize);
        return image;
    }
};

void deleteAll(const java::ArrayList<RGBAImageUncompressed*>& images)
{
    for ( long i = 0; i < images.size(); i++ ) {
        delete images.get(i);
    }
}

}

TEST(LabelImageCacheTest, given_labelAskedTwice_when_got_then_isRasterizedOnce)
{
    // 1. Arrange
    FakeProvider provider;
    LabelImageCache cache(&provider);
    ColorRgb red(1, 0, 0);

    // Action
    RGBAImageUncompressed* first = cache.get("X", red, 14);
    RGBAImageUncompressed* second = cache.get("X", red, 14);
    deleteAll(cache.releaseUnused());
    RGBAImageUncompressed* third = cache.get("X", red, 14);

    // Assert
    EXPECT_EQ(second, first);
    EXPECT_EQ(third, first);
    ASSERT_EQ(provider.texts.size(), 1);
    EXPECT_TRUE(provider.texts.get(0).equals("X"));
}

TEST(LabelImageCacheTest, given_otherColorOrSize_when_got_then_isAnotherImage)
{
    // 1. Arrange
    FakeProvider provider;
    LabelImageCache cache(&provider);

    // Action
    RGBAImageUncompressed* a = cache.get("X", ColorRgb(1, 0, 0), 14);
    RGBAImageUncompressed* b = cache.get("X", ColorRgb(0, 1, 0), 14);
    RGBAImageUncompressed* c = cache.get("X", ColorRgb(1, 0, 0), 20);

    // Assert
    EXPECT_NE(b, a);
    EXPECT_NE(c, a);
    EXPECT_EQ(c->getYSize(), 20);
}

TEST(LabelImageCacheTest, given_labelNotDrawnInAFrame_when_released_then_isReturnedOnce)
{
    // 1. Arrange
    FakeProvider provider;
    LabelImageCache cache(&provider);
    ColorRgb white(1, 1, 1);
    RGBAImageUncompressed* kept = cache.get("kept", white, 14);
    RGBAImageUncompressed* dropped = cache.get("dropped", white, 14);
    deleteAll(cache.releaseUnused());

    // Action
    cache.get("kept", white, 14);
    java::ArrayList<RGBAImageUncompressed*> unused = cache.releaseUnused();
    java::ArrayList<RGBAImageUncompressed*> unusedAgain =
        cache.releaseUnused();
    java::ArrayList<RGBAImageUncompressed*> all = cache.releaseAll();

    // Assert
    ASSERT_EQ(unused.size(), 1);
    EXPECT_EQ(unused.get(0), dropped);
    ASSERT_EQ(unusedAgain.size(), 1);
    EXPECT_EQ(unusedAgain.get(0), kept);
    EXPECT_EQ(all.size(), 0);
    deleteAll(unused);
    deleteAll(unusedAgain);
}

TEST(LabelImageCacheTest, given_texts_when_measured_then_sizesComeFromTheirImages)
{
    // 1. Arrange
    FakeProvider provider;
    LabelImageCache cache(&provider);

    // Action
    int width = cache.getTextWidth("12.5", 14);
    int widthAgain = cache.getTextWidth("12.5", 14);
    int height = cache.getTextHeight(16);

    // Assert
    EXPECT_EQ(width, 28);
    EXPECT_EQ(widthAgain, 28);
    EXPECT_EQ(height, 16);
    ASSERT_EQ(provider.texts.size(), 2);
    EXPECT_TRUE(provider.texts.get(0).equals("12.5"));
    EXPECT_TRUE(provider.texts.get(1).equals("0"));
}

TEST(LabelImageCacheTest, given_emptyText_when_got_then_aBlankImageIsRasterized)
{
    // 1. Arrange
    FakeProvider provider;
    LabelImageCache cache(&provider);

    // Action
    RGBAImageUncompressed* image = cache.get("", ColorRgb(1, 1, 1), 14);

    // Assert
    EXPECT_EQ(image->getXSize(), 7);
    ASSERT_EQ(provider.texts.size(), 1);
    EXPECT_TRUE(provider.texts.get(0).equals(" "));
}
