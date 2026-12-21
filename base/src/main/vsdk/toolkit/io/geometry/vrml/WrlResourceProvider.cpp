#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

WrlResourceProvider::~WrlResourceProvider()
{
}

Image *
WrlResourceProvider::readImage(const java::String &)
{
    return nullptr;
}

namespace {

bool
hasScheme(const java::String &url)
{
    for ( int i = 0; i < url.length(); i++ ) {
        char c = url.charAt(i);
        if ( c == ':' ) {
            return i > 1;
        }
        bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        bool other = i > 0 && ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.');
        if ( !letter && !other ) {
            return false;
        }
    }
    return false;
}

}

java::String
WrlResourceProvider::resolve(const java::String &url, const java::String &baseUrl)
{
    int hash = url.indexOf('#');
    java::String path = hash >= 0 ? url.substring(0, hash) : url;
    if ( path.isEmpty() ) {
        return baseUrl;
    }
    if ( hasScheme(path) || path.charAt(0) == '/' ) {
        return path;
    }
    int slash = -1;
    for ( int i = 0; i < baseUrl.length(); i++ ) {
        if ( baseUrl.charAt(i) == '/' ) {
            slash = i;
        }
    }
    return slash < 0 ? path : baseUrl.substring(0, slash + 1) + path;
}

java::String
WrlResourceProvider::getFragment(const java::String &url)
{
    int hash = url.indexOf('#');
    return hash >= 0 ? url.substring(hash + 1) : java::String();
}
