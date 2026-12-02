#include "io/pov/material/LoadedImageRegistry.h"
#include "java/util/ArrayList.txx"

java::ArrayList<ControlledRGBAImageHDRUncompressed *> &
LoadedImageRegistry::loadedImages()
{
    static java::ArrayList<ControlledRGBAImageHDRUncompressed *> instances{};
    return instances;
}

void
LoadedImageRegistry::registerImage(ControlledRGBAImageHDRUncompressed *image)
{
    loadedImages().add(image);
}

void
LoadedImageRegistry::freeAll()
{
    java::ArrayList<ControlledRGBAImageHDRUncompressed *> &instances = loadedImages();
    for (long int i = 0; i < instances.size(); i++) {
        delete instances.get(i);
    }
    instances.clear();
}
