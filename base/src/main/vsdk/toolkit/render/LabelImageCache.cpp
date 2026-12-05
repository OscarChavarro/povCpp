#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/LabelImageProvider.h"

namespace {
/// Text whose image gives the height of the labels of a font size
const char* const HEIGHT_REFERENCE_TEXT = "0";
}

LabelImageCache::LabelImageCache(LabelImageProvider* provider)
    : provider(provider)
{
}

LabelImageCache::~LabelImageCache()
{
    java::ArrayList<RGBAImageUncompressed*> all = releaseAll();

    for ( long i = 0; i < all.size(); i++ ) {
        delete all.get(i);
    }
}

java::String LabelImageCache::keyOf(const java::String& text,
                                    const ColorRgb& color, int fontSize)
{
    return java::String::valueOf(fontSize) + "|" +
        java::String::valueOf(color.r()) + "," +
        java::String::valueOf(color.g()) + "," +
        java::String::valueOf(color.b()) + "|" + text;
}

java::String LabelImageCache::visibleText(const java::String& text)
{
    return text.isEmpty() ? java::String(" ") : text;
}

RGBAImageUncompressed* LabelImageCache::get(const java::String& text,
    const ColorRgb& color, int fontSize)
{
    java::String key = keyOf(text, color, fontSize);
    long i;

    for ( i = 0; i < usedImages.size(); i++ ) {
        if ( usedImages.get(i).key.equals(key) ) {
            return usedImages.get(i).image;
        }
    }
    ImageEntry entry;
    entry.key = key;
    entry.image = nullptr;
    for ( i = 0; i < images.size(); i++ ) {
        if ( images.get(i).key.equals(key) ) {
            entry.image = images.get(i).image;
            images.remove(i);
            break;
        }
    }
    if ( entry.image == nullptr ) {
        entry.image = provider->createLabelImage(visibleText(text), color,
                                                 fontSize);
    }
    usedImages.add(entry);
    return entry.image;
}

const LabelImageCache::SizeEntry& LabelImageCache::size(
    const java::String& text, int fontSize) const
{
    java::String key = java::String::valueOf(fontSize) + "|" + text;
    long i;

    for ( i = 0; i < usedSizes.size(); i++ ) {
        if ( usedSizes.get(i).key.equals(key) ) {
            return usedSizes.get(i);
        }
    }
    SizeEntry entry;
    bool found = false;
    entry.key = key;
    entry.width = 0;
    entry.height = 0;
    for ( i = 0; i < sizes.size(); i++ ) {
        if ( sizes.get(i).key.equals(key) ) {
            entry = sizes.get(i);
            sizes.remove(i);
            found = true;
            break;
        }
    }
    if ( !found ) {
        RGBAImageUncompressed* image = provider->createLabelImage(
            visibleText(text), ColorRgb(1, 1, 1), fontSize);
        if ( image != nullptr ) {
            entry.width = image->getXSize();
            entry.height = image->getYSize();
            delete image;
        }
    }
    usedSizes.add(entry);
    return usedSizes.get(usedSizes.size() - 1);
}

int LabelImageCache::getTextWidth(const java::String& text,
                                  int fontSize) const
{
    return size(text, fontSize).width;
}

int LabelImageCache::getTextHeight(int fontSize) const
{
    return size(java::String(HEIGHT_REFERENCE_TEXT), fontSize).height;
}

java::ArrayList<RGBAImageUncompressed*> LabelImageCache::releaseUnused()
{
    java::ArrayList<RGBAImageUncompressed*> unused;

    for ( long i = 0; i < images.size(); i++ ) {
        unused.add(images.get(i).image);
    }
    images = usedImages;
    usedImages.clear();
    sizes = usedSizes;
    usedSizes.clear();
    return unused;
}

java::ArrayList<RGBAImageUncompressed*> LabelImageCache::releaseAll()
{
    java::ArrayList<RGBAImageUncompressed*> all;
    long i;

    for ( i = 0; i < images.size(); i++ ) {
        all.add(images.get(i).image);
    }
    for ( i = 0; i < usedImages.size(); i++ ) {
        all.add(usedImages.get(i).image);
    }
    images.clear();
    usedImages.clear();
    sizes.clear();
    usedSizes.clear();
    return all;
}
