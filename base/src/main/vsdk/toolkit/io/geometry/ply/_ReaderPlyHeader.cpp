#include "java/io/IOException.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Integer.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "java/util/StringTokenizer.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyHeader.h"

_ReaderPlyProperty::_ReaderPlyProperty() : name(), list(false), countType(), type()
{
}

_ReaderPlyProperty::_ReaderPlyProperty(const java::String& name, const java::String& type)
    : name(name), list(false), countType(), type(type)
{
}

_ReaderPlyProperty::_ReaderPlyProperty(const java::String& name, const java::String& countType,
                                       const java::String& type)
    : name(name), list(true), countType(countType), type(type)
{
}

bool _ReaderPlyProperty::isFaceIndexList() const
{
    return list && (name.equals("vertex_indices") || name.equals("vertex_index"));
}

_ReaderPlyElement::_ReaderPlyElement() : name(), count(0), properties()
{
}

_ReaderPlyElement::_ReaderPlyElement(const java::String& name, int count)
    : name(name), count(count), properties()
{
}

_ReaderPlyHeader::_ReaderPlyHeader() : format(ASCII), elements()
{
}

static int plyFormat(const java::String& name)
{
    if ( name.equals("ascii") ) {
        return _ReaderPlyHeader::ASCII;
    }
    if ( name.equals("binary_little_endian") ) {
        return _ReaderPlyHeader::BINARY_LITTLE_ENDIAN;
    }
    if ( name.equals("binary_big_endian") ) {
        return _ReaderPlyHeader::BINARY_BIG_ENDIAN;
    }
    throw java::IllegalArgumentException(java::String("unsupported PLY format: ") + name);
}

static void requireTokens(const java::ArrayList<java::String>& tokens, int count,
                          const java::String& line)
{
    if ( tokens.size() < count ) {
        throw java::IOException(java::String("PLY header line \"") + line + "\" is malformed");
    }
}

/** `property type name` or `property list countType type name`. */
static _ReaderPlyProperty plyProperty(const java::ArrayList<java::String>& tokens,
                                      const java::String& line)
{
    if ( tokens.size() >= 2 && tokens.get(1).equals("list") ) {
        requireTokens(tokens, 5, line);
        return _ReaderPlyProperty(tokens.get(4), tokens.get(2), tokens.get(3));
    }
    requireTokens(tokens, 3, line);
    return _ReaderPlyProperty(tokens.get(2), tokens.get(1));
}

_ReaderPlyHeader _ReaderPlyHeader::read(java::InputStream& input)
{
    java::String line;
    if ( !readLine(input, &line) || !line.trim().equals("ply") ) {
        throw java::IllegalArgumentException("input is not a PLY stream");
    }

    _ReaderPlyHeader header;
    while ( readLine(input, &line) ) {
        java::ArrayList<java::String> tokens = splitWhitespace(line);
        if ( tokens.isEmpty() ) {
            continue;
        }
        java::String keyword = tokens.get(0).toLowerCase();
        if ( keyword.equals("end_header") ) {
            return header;
        }
        else if ( keyword.equals("format") ) {
            requireTokens(tokens, 2, line);
            header.format = plyFormat(tokens.get(1).toLowerCase());
        }
        else if ( keyword.equals("element") ) {
            requireTokens(tokens, 3, line);
            header.elements.add(_ReaderPlyElement(tokens.get(1),
                java::Integer::parseInt(tokens.get(2))));
        }
        else if ( keyword.equals("property") && !header.elements.isEmpty() ) {
            header.elements.get(header.elements.size() - 1).properties.add(
                plyProperty(tokens, line));
        }
        // comment, obj_info and properties before any element are ignored
    }
    throw java::IOException("PLY header ends before end_header");
}

bool _ReaderPlyHeader::readLine(java::InputStream& input, java::String* line)
{
    int value = input.read();
    if ( value < 0 ) {
        return false;
    }
    java::StringBuilder out;
    for ( ; value >= 0 && value != '\n'; value = input.read() ) {
        if ( value != '\r' ) {
            out.append((char)value);
        }
    }
    *line = out.toString();
    return true;
}

java::ArrayList<java::String> _ReaderPlyHeader::splitWhitespace(const java::String& line)
{
    java::ArrayList<java::String> tokens;
    java::StringTokenizer tokenizer(line);
    while ( tokenizer.hasMoreTokens() ) {
        tokens.add(tokenizer.nextToken());
    }
    return tokens;
}
