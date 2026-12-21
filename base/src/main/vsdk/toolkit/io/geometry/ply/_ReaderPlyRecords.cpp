#include <math.h>
#include <string.h>

#include "java/io/IOException.h"
#include "java/lang/Double.h"
#include "java/lang/Integer.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/ply/_ReaderPlyRecords.h"

_ReaderPlyRecords* _ReaderPlyRecords::of(const _ReaderPlyHeader& header, java::InputStream& input)
{
    if ( header.format == _ReaderPlyHeader::ASCII ) {
        return new _ReaderPlyAsciiRecords(input);
    }
    return new _ReaderPlyBinaryRecords(input, header.format == _ReaderPlyHeader::BINARY_BIG_ENDIAN);
}

_ReaderPlyRecords::~_ReaderPlyRecords()
{
}

void _ReaderPlyRecords::skipList(const _ReaderPlyProperty& property)
{
    int count = readInt(property.countType);
    for ( int i = 0; i < count && hasMore(); i++ ) {
        skip(property.type);
    }
}

_ReaderPlyAsciiRecords::_ReaderPlyAsciiRecords(java::InputStream& input)
    : input(input), values(), next(0)
{
}

void _ReaderPlyAsciiRecords::begin()
{
    java::String line;
    if ( !_ReaderPlyHeader::readLine(input, &line) ) {
        throw java::IOException("PLY file ends before its data");
    }
    values = _ReaderPlyHeader::splitWhitespace(line);
    next = 0;
}

bool _ReaderPlyAsciiRecords::hasMore() const
{
    return next < values.size();
}

double _ReaderPlyAsciiRecords::readDouble(const java::String&)
{
    return java::Double::parseDouble(values.get(next++));
}

int _ReaderPlyAsciiRecords::readInt(const java::String&)
{
    return java::Integer::parseInt(values.get(next++));
}

void _ReaderPlyAsciiRecords::skip(const java::String&)
{
    next++;
}

void _ReaderPlyAsciiRecords::skipRest(const _ReaderPlyElement&)
{
}

_ReaderPlyBinaryRecords::_ReaderPlyBinaryRecords(java::InputStream& input, bool bigEndian)
    : input(input), bigEndian(bigEndian)
{
}

void _ReaderPlyBinaryRecords::begin()
{
}

bool _ReaderPlyBinaryRecords::hasMore() const
{
    return true;
}

static int plyTypeSize(const java::String& type)
{
    if ( type.equals("char") || type.equals("int8") || type.equals("uchar") ||
         type.equals("uint8") ) {
        return 1;
    }
    if ( type.equals("short") || type.equals("int16") || type.equals("ushort") ||
         type.equals("uint16") ) {
        return 2;
    }
    if ( type.equals("int") || type.equals("int32") || type.equals("uint") ||
         type.equals("uint32") || type.equals("float") || type.equals("float32") ) {
        return 4;
    }
    if ( type.equals("double") || type.equals("float64") ) {
        return 8;
    }
    throw java::IOException(java::String("PLY type \"") + type + "\" is not supported");
}

unsigned long long _ReaderPlyBinaryRecords::read(const java::String& type)
{
    const int size = plyTypeSize(type);
    unsigned char bytes[8];
    if ( FilePersistenceElement::readBytesChecked(input, bytes, size) != PERSISTENCE_OK ) {
        throw java::IOException("PLY file ends before its data");
    }
    unsigned long long value = 0;
    for ( int i = 0; i < size; i++ ) {
        value = (value << 8) | bytes[bigEndian ? i : size - 1 - i];
    }
    return value;
}

double _ReaderPlyBinaryRecords::readDouble(const java::String& type)
{
    unsigned long long value = read(type);
    if ( type.equals("char") || type.equals("int8") ) {
        return (signed char)value;
    }
    if ( type.equals("uchar") || type.equals("uint8") ) {
        return (double)value;
    }
    if ( type.equals("short") || type.equals("int16") ) {
        return (short)value;
    }
    if ( type.equals("ushort") || type.equals("uint16") ) {
        return (double)value;
    }
    if ( type.equals("int") || type.equals("int32") ) {
        return (int)value;
    }
    if ( type.equals("uint") || type.equals("uint32") ) {
        return (double)value;
    }
    if ( type.equals("float") || type.equals("float32") ) {
        unsigned int bits = (unsigned int)value;
        float out;
        memcpy(&out, &bits, sizeof(out));
        return out;
    }
    double out;
    memcpy(&out, &value, sizeof(out));
    return out;
}

int _ReaderPlyBinaryRecords::readInt(const java::String& type)
{
    double value = readDouble(type);
    if ( isnan(value) ) {
        return 0;
    }
    if ( value >= 2147483647.0 ) {
        return 2147483647;
    }
    if ( value <= -2147483648.0 ) {
        return (int)(-2147483647 - 1);
    }
    return (int)value;
}

void _ReaderPlyBinaryRecords::skip(const java::String& type)
{
    read(type);
}

void _ReaderPlyBinaryRecords::skipRest(const _ReaderPlyElement& element)
{
    for ( long int i = 0; i < element.properties.size(); i++ ) {
        const _ReaderPlyProperty& property = element.properties.get(i);
        if ( property.list ) {
            skipList(property);
        }
        else {
            skip(property.type);
        }
    }
}
