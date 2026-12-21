#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h"

static const char* const MAPPING_TYPE =
    "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

_Reader3dsMaterialMapping::_Reader3dsMaterialMapping() :
    materialName(), triangles()
{
}

int _Reader3dsMaterialMapping::read(const _Reader3dsChunk& chunk,
                                    _Reader3dsMaterialMapping* outMapping)
{
    PersistenceElement* data = chunk.data;
    int count = 0;

    PersistenceLabel* label = data->startLabel(MAPPING_TYPE,
        "materialMapping");
    int status = data->readAsciiString(&outMapping->materialName);
    if ( status == PERSISTENCE_OK ) {
        status = data->readUInt16LE(&count);
    }
    outMapping->triangles.clear();
    if ( status == PERSISTENCE_OK ) {
        outMapping->triangles.ensureCapacity(count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        int triangle = 0;
        status = data->readUInt16LE(&triangle);
        if ( status == PERSISTENCE_OK ) {
            outMapping->triangles.add(triangle);
        }
    }
    data->endLabel(label);
    return status;
}
