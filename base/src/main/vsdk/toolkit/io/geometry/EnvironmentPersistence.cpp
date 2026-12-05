#include <cctype>
#include <cstdlib>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "java/io/IOException.h"
#include "vsdk/toolkit/io/geometry/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/WriterGts.h"
#include "vsdk/toolkit/io/geometry/WriterObj.h"
#include "vsdk/toolkit/io/geometry/WriterVtk.h"

/**
Reads a 3DS file with the texture images of its folder.
@throws java::IOException when it cannot be read or is not a 3DS file, with
the problem of `Reader3ds`
*/
static void import3ds(const java::File& sceneFile, SimpleScene* scene)
{
    java::String path = sceneFile.getAbsolutePath();
    int slash = path.lastIndexOf('/');
    java::String folder = slash < 0 ? java::String(".") : path.substring(0, slash);
    FilePersistenceElement* source =
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        throw java::IOException(java::String("3DS file \"") + path + "\" cannot be read");
    }
    Reader3ds reader;
    bool read = reader.importEnvironment(source, folder, sceneFile.getName(), scene);
    source->close();
    delete source;
    if ( !read ) {
        throw java::IOException(reader.getReadProblem());
    }
}

void
EnvironmentPersistence::importEnvironment(const java::File& sceneFile, SimpleScene* scene)
{
    char* extC = extractExtensionFromFile(sceneFile);
    java::String ext = (extC != 0) ? java::String(extC) : java::String();
    if ( extC != 0 ) free(extC);
    ext = ext.toLowerCase();

    if (ext.equals("obj")) {
        ReaderObj::importEnvironment(sceneFile, scene);
        return;
    }
    if (ext.equals("ply")) {
        ReaderPly::importEnvironment(sceneFile, scene);
        return;
    }
    if (ext.equals("3ds")) {
        import3ds(sceneFile, scene);
        return;
    }

    Logger::reportMessage("EnvironmentPersistence", 1,
                          "importEnvironment",
                          "Unsupported scene extension in C++ port");
}

void
EnvironmentPersistence::exportEnvironmentObj(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterObj::exportEnvironment(outputStream, scene);
}

void
EnvironmentPersistence::exportEnvironmentGts(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterGts::exportEnvironment(outputStream, scene);
}

void
EnvironmentPersistence::exportEnvironmentVtk(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterVtk::exportEnvironment(outputStream, scene);
}
