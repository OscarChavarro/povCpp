#include "java/io/File.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"

java::String
WrlFileResourceProvider::pathOf(const java::String &url)
{
    if ( url.startsWith("file://") ) {
        return url.substring(7);
    }
    if ( url.startsWith("file:") ) {
        return url.substring(5);
    }
    // A scheme is two or more letters before ':'; one letter is a drive (C:)
    int colon = url.indexOf(':');
    if ( colon > 1 ) {
        bool scheme = true;
        for ( int i = 0; i < colon && scheme; i++ ) {
            char c = url.charAt(i);
            scheme = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (i > 0 && ((c >= '0' && c <= '9') ||
                c == '+' || c == '-' || c == '.'));
        }
        if ( scheme ) {
            return java::String();
        }
    }
    return url;
}

PersistenceElement *
WrlFileResourceProvider::open(const java::String &url)
{
    java::String path = pathOf(url);
    if ( path.isEmpty() ) {
        return nullptr;
    }
    FilePersistenceElement *file = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == nullptr || !GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return file;
    }
    // nullptr (the file closed) when this build has no zlib
    return GzipPersistenceElement::of(file);
}

Image *
WrlFileResourceProvider::readImage(const java::String &url)
{
    java::String path = pathOf(url);
    if ( path.isEmpty() || !java::File(path.c_str()).exists() ) {
        return nullptr;
    }
    return ImagePersistence::importRGBA(java::File(path.c_str()));
}
