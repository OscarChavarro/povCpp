#ifndef __WRL_RESOURCE_PROVIDER__
#define __WRL_RESOURCE_PROVIDER__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/media/Image.h"

/**
Where the VRML package gets the files that a document names by URL
(Inline, EXTERNPROTO) and their images (ImageTexture, the Background
panorama). The package itself never opens nor decodes anything: an
application gives a provider over files, memory or a network, with the
image decoders it has. URLs are resolved by the package, with `resolve`,
before `open` and `readImage`.
*/
class WrlResourceProvider {
  public:
    virtual ~WrlResourceProvider();

    /**
    @param url a resolved URL, without fragment
    @return the data, to be deleted by the caller, or nullptr when it can
    not be had
    */
    virtual PersistenceElement *open(const java::String &url) = 0;

    /**
    The image of a file, as image decoders give it: row 0 is the top row of
    the picture. This one gives none: a provider without image decoders
    need not override it.
    @param url a resolved URL, without fragment
    @return the image, to be deleted by the caller, or nullptr when it can
    not be had or decoded
    */
    virtual Image *readImage(const java::String &url);

    /**
    The URL without its fragment, relative to the URL of the file that
    names it: a URL with a scheme ("http:", "file:", "urn:") or a leading
    "/" is kept, any other is taken from the folder of `baseUrl`
    */
    static java::String resolve(const java::String &url, const java::String &baseUrl);

    /// What follows "#" in the URL, or an empty text
    static java::String getFragment(const java::String &url);
};

#endif
