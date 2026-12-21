#ifndef __WRL_FILE_RESOURCE_PROVIDER__
#define __WRL_FILE_RESOURCE_PROVIDER__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

/**
The resources of a VRML document from local files: a URL is a path, with
or without "file:", a file compressed with gzip is inflated by
`GzipPersistenceElement` (when VITRAL is built with zlib), and images are
decoded by `ImagePersistence` (with the formats it was built with). URLs of other schemes ("http:", "urn:")
give nothing.
*/
class WrlFileResourceProvider : public WrlResourceProvider {
  public:
    PersistenceElement *open(const java::String &url) override;
    Image *readImage(const java::String &url) override;

    /// The local path of a URL, without "file:" or "file://"; an empty text for another scheme
    static java::String pathOf(const java::String &url);
};

#endif
