#include "java/lang/Integer.h"
#include "java/lang/NumberFormatException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.h"

_ReaderObjVertex::_ReaderObjVertex() : position(0), textureCoordinate(0), normal(0)
{
}

_ReaderObjVertex::_ReaderObjVertex(int position, int textureCoordinate, int normal)
    : position(position), textureCoordinate(textureCoordinate), normal(normal)
{
}

/** The index at the place of the parts, or 0. */
static int index(const java::ArrayList<java::String>& parts, int at)
{
    if ( at >= parts.size() ) {
        return 0;
    }
    try {
        return java::Integer::parseInt(parts.get(at));
    }
    catch ( const java::NumberFormatException& ) {
        return 0;
    }
}

_ReaderObjVertex _ReaderObjVertex::parse(const java::String& token)
{
    java::ArrayList<java::String> parts;
    int start = 0;
    for ( int end = token.indexOf('/'); end >= 0; end = token.indexOf('/', start) ) {
        parts.add(token.substring(start, end));
        start = end + 1;
    }
    parts.add(token.substring(start));
    return _ReaderObjVertex(index(parts, 0), index(parts, 1), index(parts, 2));
}

int _ReaderObjVertex::resolve(int index, int count)
{
    int at = index > 0 ? index - 1 : count + index;
    return index == 0 || at < 0 || at >= count ? -1 : at;
}

java::String _ReaderObjVertex::key() const
{
    return java::String::valueOf(position) + "/" + java::String::valueOf(textureCoordinate) +
           "/" + java::String::valueOf(normal);
}
