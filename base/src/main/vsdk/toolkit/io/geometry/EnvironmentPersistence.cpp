#include <cctype>
#include <cstdlib>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "java/io/ByteArrayOutputStream.h"
#include "java/io/IOException.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/obj/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.h"
#include "vsdk/toolkit/io/geometry/gts/WriterGts.h"
#include "vsdk/toolkit/io/geometry/obj/WriterObj.h"
#include "vsdk/toolkit/io/geometry/vtk/WriterVtk.h"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"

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

/**
Sends a warning to `messages`, or to the log when there is no list.
*/
static void reportWarning(java::ArrayList<java::String>* messages, const java::String& text)
{
    if ( messages != nullptr ) {
        messages->add(text);
        return;
    }
    Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "importEnvironment", text);
}

/**
@param inflated where the bytes of a gzip-compressed file go: it must live
as long as the element
@return the element of a VRML file to read: the file, or the bytes it
inflates to when it is gzip-compressed, to be deleted by the caller
@throws java::IOException when it cannot be read, or is compressed and
cannot be inflated
*/
static PersistenceElement* openWrl(const java::String& path, java::ByteArrayOutputStream& inflated)
{
    FilePersistenceElement* file =
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == nullptr ) {
        throw java::IOException(java::String("VRML file \"") + path + "\" cannot be read");
    }
    if ( !GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return file;
    }
    if ( !GzipPersistenceElement::isAvailable() ) {
        file->close();
        delete file;
        throw java::IOException(java::String("VRML file \"") + path +
            "\" is compressed with gzip, and this build of VITRAL has no zlib");
    }
    // Inflated whole before reading, so a corrupt stream is found before
    // anything is added to the scene
    GzipPersistenceElement* gzip = GzipPersistenceElement::of(file);
    int value = 0;
    while ( gzip->readUInt8(&value) == PERSISTENCE_OK ) {
        inflated.write(value);
    }
    java::String problem = gzip->getProblem();
    gzip->close();
    delete gzip;
    if ( !problem.isEmpty() ) {
        throw java::IOException(path + ": " + problem);
    }
    return FilePersistenceElement::ofBytes(inflated.toByteArray(), inflated.size());
}

/**
Reads a VRML 97 file (plain or gzip-compressed), with the files and images
it names from the local file system.
@throws java::IOException when it cannot be read or has an error, with the
first error and its line; nothing is added to the scene then
*/
static void importWrl(const java::File& sceneFile, SimpleScene* scene,
                      java::ArrayList<java::String>* messages)
{
    java::String path = sceneFile.getAbsolutePath();
    java::ByteArrayOutputStream inflated;
    PersistenceElement* source = openWrl(path, inflated);
    WrlFileResourceProvider provider;
    java::ArrayList<WrlDiagnostic> diagnostics;
    bool read = PersistenceWrl::importEnvironment(source, path, &provider, scene, &diagnostics);
    source->close();
    delete source;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        const WrlDiagnostic& diagnostic = diagnostics.get(i);
        if ( !read && diagnostic.isError() ) {
            throw java::IOException(sceneFile.getName() + ": " + diagnostic.toString());
        }
    }
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        reportWarning(messages, sceneFile.getName() + ": " + diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::importEnvironment(const java::File& sceneFile, SimpleScene* scene)
{
    importEnvironment(sceneFile, scene, nullptr);
}

void
EnvironmentPersistence::importEnvironment(const java::File& sceneFile, SimpleScene* scene,
                                          java::ArrayList<java::String>* messages)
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
    if ( ext.equals("wrl") || ext.equals("wrz") ||
         (ext.equals("gz") && sceneFile.getName().toLowerCase().endsWith(".wrl.gz")) ) {
        importWrl(sceneFile, scene, messages);
        return;
    }

    reportWarning(messages, sceneFile.getName() + ": unsupported scene extension in C++ port");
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
EnvironmentPersistence::exportEnvironmentWrl(java::OutputStream& outputStream, SimpleScene* scene)
{
    FilePersistenceElement destination(&outputStream);
    java::ArrayList<WrlDiagnostic> diagnostics;
    PersistenceWrl::exportEnvironment(&destination, *scene, WrlExportConfiguration(), &diagnostics);
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "exportEnvironmentWrl",
                              diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::exportEnvironmentVtk(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterVtk::exportEnvironment(outputStream, scene);
}
