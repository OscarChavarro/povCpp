#ifndef __WRL_SCENE_EXPORTER__
#define __WRL_SCENE_EXPORTER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDocument.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeExporter.h"

class Background;
class Camera;
class Geometry;
class Image;
class Light;
class SimpleBody;
class SimpleMaterial;

/**
`SimpleScene` to `WrlDocument`, the inverse of `WrlSceneImporter`
(VRML 97 clause 6; plan section 7):

- a `WorldInfo` and a `NavigationInfo` when the configuration has them;
- the active background as a `Background`;
- the cameras as `Viewpoint`s, the active one first (it is the bound one);
- the lights as `PointLight`, `SpotLight` and `DirectionalLight`;
- one `Transform` per body, with a `Shape` of its geometry
  (`_WrlGeometryNodeExporter`), its material and its texture. A geometry,
  material or texture of several bodies is written once and then used
  again (`USE`).

The placement of a body becomes the fields of its Transform
(`WrlTransformDecomposition`). A placement with a reflection cannot be
written that way: the geometry is written already placed.

What the document cannot keep is reported as warnings, without a line.
*/
class WrlSceneExporter {
  private:
    static const double PROPORTION_TOLERANCE;
    static const char *const KEYWORDS[];

    const WrlExportConfiguration &configuration;
    java::ArrayList<WrlDiagnostic> *diagnostics;
    java::ArrayList<WrlNode *> nodes;
    java::ArrayList<WrlStatement> statements;
    _WrlGeometryNodeExporter geometryExporter;
    java::HashMap<const Geometry *, const WrlNode *> geometryNodes;
    java::HashMap<const Geometry *, Matrix4x4d> geometryLocals;
    java::HashMap<const SimpleMaterial *, const WrlNode *> materialNodes;
    java::HashMap<const Image *, const WrlNode *> textureNodes;

    WrlSceneExporter(const WrlExportConfiguration &inConfiguration, java::ArrayList<WrlDiagnostic> *inDiagnostics);

    void report(const java::String &message);
    void addRoot(const WrlNode *node);
    Matrix4x4d getToFile() const;

    void exportWorldInfo();
    void exportNavigationInfo();
    void exportBackground(Background *background);
    void exportViewpoint(const Camera *camera);
    void exportLight(const Light *light);
    void exportBody(SimpleBody *body);
    const WrlNode *appearanceOf(SimpleBody *body, bool linesOrPoints);
    const WrlNode *materialOf(const SimpleMaterial *material, bool linesOrPoints);
    const WrlNode *textureOf(Image *image);

    static void splitEmission(const ColorRgb &emission, ColorRgb *color, double *intensity);
    static bool isIdCharacter(char c);

  public:
    WrlSceneExporter(const WrlSceneExporter &) = delete;
    WrlSceneExporter &operator=(const WrlSceneExporter &) = delete;

    /**
    @param diagnostics where losses are added; may be nullptr
    @return a new document, owned by the caller
    */
    static WrlDocument *exportScene(
        const SimpleScene &scene,
        const WrlExportConfiguration &configuration,
        java::ArrayList<WrlDiagnostic> *diagnostics);

    /// From VITRAL coordinates (Z up) to VRML ones (Y up): -90 degrees about X, exactly
    static Matrix4x4d getZUpToYUp();

    /**
    A name as a VRML identifier (Annex A.3): characters that cannot be in
    one become '_', a leading digit, '+' or '-' gets a '_' before it, and
    a keyword one after it.
    */
    static java::String identifierOf(const java::String &name);
};

#endif
