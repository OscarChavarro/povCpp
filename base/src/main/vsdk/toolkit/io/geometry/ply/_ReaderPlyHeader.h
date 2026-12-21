#ifndef __READER_PLY_HEADER__
#define __READER_PLY_HEADER__

#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
A property of an element: a scalar of a type, or a list of values of a type
preceded by their count, of the count type.
*/
class _ReaderPlyProperty {
  public:
    java::String name;
    bool list;
    java::String countType;
    java::String type;

    // Only used by ArrayList
    _ReaderPlyProperty();
    /** A scalar property. */
    _ReaderPlyProperty(const java::String& name, const java::String& type);
    /** A list property. */
    _ReaderPlyProperty(const java::String& name, const java::String& countType,
                       const java::String& type);

    /** True for the list of vertex indices of a face. */
    bool isFaceIndexList() const;
};

class _ReaderPlyElement {
  public:
    java::String name;
    int count;
    java::ArrayList<_ReaderPlyProperty> properties;

    // Only used by ArrayList
    _ReaderPlyElement();
    _ReaderPlyElement(const java::String& name, int count);
};

/**
The header of a PLY file: its format and its elements, each with a number of
records and the properties of a record. Keywords are read in any case.
*/
class _ReaderPlyHeader {
  public:
    static const int ASCII = 0;
    static const int BINARY_LITTLE_ENDIAN = 1;
    static const int BINARY_BIG_ENDIAN = 2;

    int format;
    java::ArrayList<_ReaderPlyElement> elements;

    _ReaderPlyHeader();

    /**
    Reads the header up to its `end_header` line.
    @throws java::IllegalArgumentException when the stream is not PLY or its
    format is not supported
    @throws java::IOException when the header ends early or has a malformed
    line
    */
    static _ReaderPlyHeader read(java::InputStream& input);

    /**
    The next line, without its end (`\n`, and `\r` anywhere); false at the
    end of the stream. The bytes are read one by one, since binary data may
    follow.
    */
    static bool readLine(java::InputStream& input, java::String* line);

    static java::ArrayList<java::String> splitWhitespace(const java::String& line);
};

#endif
