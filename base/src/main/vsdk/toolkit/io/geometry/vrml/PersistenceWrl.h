#ifndef __PERSISTENCE_WRL__
#define __PERSISTENCE_WRL__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

/**
Entry point of the VRML 97 package: a `.wrl` file to a `SimpleScene` and
back, through `PersistenceElement`s only. The files and images that a
document names come from a `WrlResourceProvider`. Callers that want the
document itself use `ReaderWrl`, `WriterWrl`, `WrlSceneImporter` and
`WrlSceneExporter`.
*/
class PersistenceWrl {
  public:
    PersistenceWrl() = delete;

    /**
    Reads a VRML 97 document and adds its scene to `scene`
    (`WrlSceneImporter`). A document with an error adds nothing.
    @param baseUrl the URL of the document, for the URLs it names
    @param provider gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnostics where problems and losses are added, with their
    lines; may be nullptr
    @return false when the document has an error and the scene was left as
    it was
    */
    static bool importEnvironment(
        PersistenceElement *source,
        const java::String &baseUrl,
        WrlResourceProvider *provider,
        SimpleScene *scene,
        java::ArrayList<WrlDiagnostic> *diagnostics);

    /**
    Writes the scene as a VRML 97 document (`WrlSceneExporter`, then
    `WriterWrl` with the significant digits of the configuration).
    @param diagnostics where the losses of the export are added; may be
    nullptr
    @return false when the destination can not be written
    */
    static bool exportEnvironment(
        PersistenceElement *destination,
        const SimpleScene &scene,
        const WrlExportConfiguration &configuration,
        java::ArrayList<WrlDiagnostic> *diagnostics);
};

#endif
