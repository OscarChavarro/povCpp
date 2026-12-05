#ifndef __LABEL_IMAGE_CACHE__
#define __LABEL_IMAGE_CACHE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

class ColorRgb;
class LabelImageProvider;
class RGBAImageUncompressed;

/**
Keeps the label images that a renderer draws as textures, so a text is
rasterized only when it appears, and forgets the ones it stops drawing.

A renderer asks for the image of each label it draws in a frame (`get`), and
calls `releaseUnused` once the frame is drawn: the images not asked for since
the previous call are returned, for the renderer to delete their textures.
The cache also measures texts as its images draw them (it is the
`TextMeasurer` of `InputGizmo2DPainter`), so the layout of a
`Gizmo2DDrawList` matches the labels drawn over it.

Labels with an empty text are given a blank image, as an empty text can not
be rasterized.

C++ port notes: the images returned by `releaseUnused` and `releaseAll` are
owned by the caller, and the destructor deletes the ones still kept. The
images and sizes of a frame are kept in lists, as `java::HashMap` can not be
walked (a frame draws few labels).
*/
class LabelImageCache : public InputGizmo2DPainter::TextMeasurer {
private:
    struct ImageEntry {
        java::String key;
        RGBAImageUncompressed* image;
    };
    struct SizeEntry {
        java::String key;
        int width;
        int height;
    };

    LabelImageProvider* provider;
    java::ArrayList<ImageEntry> images;
    java::ArrayList<ImageEntry> usedImages;
    // Measuring is a const query of the TextMeasurer that fills the caches
    mutable java::ArrayList<SizeEntry> sizes;
    mutable java::ArrayList<SizeEntry> usedSizes;

    static java::String keyOf(const java::String& text, const ColorRgb& color,
                              int fontSize);
    static java::String visibleText(const java::String& text);
    const SizeEntry& size(const java::String& text, int fontSize) const;

    LabelImageCache(const LabelImageCache& other);
    LabelImageCache& operator=(const LabelImageCache& other);

public:
    /**
    @param provider rasterizer of the texts (not owned)
    */
    explicit LabelImageCache(LabelImageProvider* provider);
    virtual ~LabelImageCache();

    /**
    @return the image of a label, created the first time it is asked for
    (owned by the cache)
    */
    RGBAImageUncompressed* get(const java::String& text, const ColorRgb& color,
                               int fontSize);

    virtual int getTextWidth(const java::String& text,
                             int fontSize) const override;
    virtual int getTextHeight(int fontSize) const override;

    /**
    Ends a frame: forgets the images (and the measures) not used since the
    previous call.
    @return the images forgotten, whose textures must be released (owned by
    the caller)
    */
    java::ArrayList<RGBAImageUncompressed*> releaseUnused();

    /**
    Forgets every image.
    @return the images forgotten, whose textures must be released (owned by
    the caller)
    */
    java::ArrayList<RGBAImageUncompressed*> releaseAll();
};

#endif
