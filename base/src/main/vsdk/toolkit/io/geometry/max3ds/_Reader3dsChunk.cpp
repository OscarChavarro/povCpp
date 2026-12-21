#include <climits>

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"

const char* const _Reader3dsChunk::TYPE =
    "vsdk.toolkit.io.geometry._Reader3dsChunk";

_Reader3dsChunk::_Reader3dsChunk() : data(nullptr), id(0), end(0)
{
}

int _Reader3dsChunk::read(PersistenceElement* data, long limit,
                          _Reader3dsChunk* outChunk)
{
    long start = 0;
    int chunkId = 0;
    unsigned int length = 0;

    PersistenceLabel* label = data->startLabel(TYPE, "header");
    int status = data->position(&start);
    if ( status == PERSISTENCE_OK ) {
        status = data->readUInt16LE(&chunkId);
    }
    if ( status == PERSISTENCE_OK ) {
        status = data->readUInt32LE(&length);
    }
    data->endLabel(label);
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    long chunkEnd = (unsigned long)length >= (unsigned long)(limit - start) ?
        limit : start + (long)length;
    if ( chunkEnd < start + HEADER_SIZE ) {
        chunkEnd = start + HEADER_SIZE;
    }
    outChunk->data = data;
    outChunk->id = chunkId;
    outChunk->end = chunkEnd;
    return PERSISTENCE_OK;
}

int _Reader3dsChunk::readMain(PersistenceElement* data,
                              _Reader3dsChunk* outChunk)
{
    long length = -1;
    long here = 0;

    if ( data->length(&length) != PERSISTENCE_OK ) {
        length = -1;
    }
    int status = data->position(&here);
    if ( status == PERSISTENCE_OK && here != 0 ) {
        status = data->seek(0);
    }
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    return read(data, length < 0 ? LONG_MAX : length, outChunk);
}

int _Reader3dsChunk::hasSubChunk(bool* outHasSubChunk) const
{
    long here = 0;
    int status = data->position(&here);
    *outHasSubChunk = status == PERSISTENCE_OK && here + HEADER_SIZE <= end;
    return status;
}

int _Reader3dsChunk::nextSubChunk(_Reader3dsChunk* outChunk) const
{
    return read(data, end, outChunk);
}

int _Reader3dsChunk::remaining(long* outRemaining) const
{
    long here = 0;
    int status = data->position(&here);
    *outRemaining = end - here;
    return status;
}

int _Reader3dsChunk::skipRest() const
{
    long rest = 0;
    int status = remaining(&rest);
    if ( status == PERSISTENCE_OK && rest > 0 ) {
        status = data->skip(rest);
    }
    return status;
}
