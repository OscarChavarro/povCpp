#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"

bool
PersistenceWrl::importEnvironment(
    PersistenceElement *source,
    const java::String &baseUrl,
    WrlResourceProvider *provider,
    SimpleScene *scene,
    java::ArrayList<WrlDiagnostic> *diagnostics)
{
    java::ArrayList<WrlDiagnostic> found;
    WrlDocument *document = ReaderWrl::readDocument(source, &found);
    bool readable = document != nullptr && !ReaderWrl::hasErrors(found);
    if ( readable ) {
        WrlSceneImporter::importScene(*document, baseUrl, provider, scene, &found);
    }
    delete document;
    if ( diagnostics != nullptr ) {
        for ( long i = 0; i < found.size(); i++ ) {
            diagnostics->add(found.get(i));
        }
    }
    return readable;
}

bool
PersistenceWrl::exportEnvironment(
    PersistenceElement *destination,
    const SimpleScene &scene,
    const WrlExportConfiguration &configuration,
    java::ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlDocument *document = WrlSceneExporter::exportScene(scene, configuration, diagnostics);
    bool written = WriterWrl::writeDocument(*document, destination, configuration.getSignificantDigits());
    delete document;
    return written;
}
