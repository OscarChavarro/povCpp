#include <cmath>
#include <cstdio>
#include <cstring>

#include "java/lang/String.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/environment/geometry/volume/BlobSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Torus.h"
#include "vsdk/toolkit/environment/geometry/volume/Prism.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitQuadGroup.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/NormalMap.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "java/io/File.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/io/geometry/ReaderAltimetry.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitTriangleGroup.h"
ReaderMitScene::ReaderMitScene()
    : yaw(0), pitch(0), roll(0), currentTexture(nullptr), currentNormalMap(nullptr)
{
}

void ReaderMitScene::resetState(const char* fileName)
{
    const char* slash = strrchr(fileName, '/');
    sceneDirectory = slash == nullptr ? java::String("") :
        java::String(fileName).substring(0, (size_t)(slash - fileName) + 1);
    yaw = 0;
    pitch = 0;
    roll = 0;
    currentTexture = nullptr;
    currentNormalMap = nullptr;
    texturePaths.clear();
    textures.clear();
    normalMapKeys.clear();
    normalMaps.clear();
}

bool ReaderMitScene::hasRotation() const
{
    return yaw != 0 || pitch != 0 || roll != 0;
}

java::String ReaderMitScene::resolveResource(const java::String& path) const
{
    if (path.isEmpty() || path.charAt(0) == '/' || sceneDirectory.isEmpty()) return path;
    const java::String fromScene = sceneDirectory + path;
    FILE* probe = fopen(fromScene.c_str(), "rb");
    if (probe != nullptr) {
        fclose(probe);
        return fromScene;
    }
    return path;
}

Image* ReaderMitScene::loadTexture(const java::String& path, SimpleScene* scene)
{
    for (long int i = 0; i < texturePaths.size(); ++i)
        if (texturePaths.get(i).equals(path)) return textures.get(i);
    RGBImageUncompressed* texture = ImagePersistence::importRGB(java::File(resolveResource(path)));
    // Unreadable files come back as empty images.
    if (texture != nullptr && (texture->getXSize() <= 0 || texture->getYSize() <= 0)) {
        delete texture;
        texture = nullptr;
    }
    if (texture == nullptr) return nullptr;
    scene->addImage(texture);
    texturePaths.add(path);
    textures.add(texture);
    return texture;
}

NormalMap* ReaderMitScene::loadNormalMap(const java::String& path, const Vector3Dd& scale,
    SimpleScene* scene)
{
    char suffix[128];
    snprintf(suffix, sizeof(suffix), "|%.17g|%.17g|%.17g", scale.x(), scale.y(), scale.z());
    const java::String key = path + suffix;
    for (long int i = 0; i < normalMapKeys.size(); ++i)
        if (normalMapKeys.get(i).equals(key)) return normalMaps.get(i);
    IndexedColorImageUncompressed* bumpMap =
        ImagePersistence::importIndexedColor(java::File(resolveResource(path)));
    if (bumpMap != nullptr && (bumpMap->getXSize() <= 0 || bumpMap->getYSize() <= 0)) {
        delete bumpMap;
        bumpMap = nullptr;
    }
    if (bumpMap == nullptr) return nullptr;
    NormalMap* normalMap = new NormalMap();
    normalMap->importBumpMap(bumpMap, scale);
    delete bumpMap;
    scene->addNormalMap(normalMap);
    normalMapKeys.add(key);
    normalMaps.add(normalMap);
    return normalMap;
}

void ReaderMitScene::applyRotation(SimpleBody* body) const
{
    if (!hasRotation()) return;
    const Matrix4x4d rotation = Matrix4x4d().eulerAnglesRotation(yaw, pitch, roll);
    body->setRotation(rotation);
    body->setRotationInverse(rotation.inverse());
}

void ReaderMitScene::dressBody(SimpleBody* body) const
{
    applyRotation(body);
    if (currentTexture != nullptr) body->setTextureReference(currentTexture);
    if (currentNormalMap != nullptr) body->setNormalMapReference(currentNormalMap);
}

bool ReaderMitScene::importObj(const java::String& path, const Vector3Dd& translation,
    double uniformScale, const SimpleMaterial* fallbackMaterial, SimpleScene* scene) const
{
    const java::String resolved = resolveResource(path);
    FILE* probe = fopen(resolved.c_str(), "rb");
    if (probe == nullptr) return false;
    fclose(probe);
    SimpleScene imported;
    EnvironmentPersistence::importEnvironment(java::File(resolved), &imported);
    java::ArrayList<SimpleBody*>& bodies = imported.getSimpleBodies();
    if (bodies.isEmpty()) return false;
    const Matrix4x4d sceneRotation = Matrix4x4d().eulerAnglesRotation(yaw, pitch, roll);
    for (long int i = 0; i < bodies.size(); ++i) {
        SimpleBody* body = bodies.get(i);
        if (body->getMaterial() == nullptr) body->setMaterial(new SimpleMaterial(*fallbackMaterial));
        const Matrix4x4d rotation = sceneRotation.multiply(body->getRotation());
        const Vector3Dd scale = body->getScale().multiply(uniformScale);
        const Vector3Dd position =
            sceneRotation.multiply(body->getPosition().multiply(uniformScale)).add(translation);
        body->setRotation(rotation);
        body->setRotationInverse(rotation.inverse());
        body->setScale(scale);
        body->setPosition(position);
        scene->addBody(body);
    }
    // The bodies now belong to the target scene.
    bodies.clear();
    return true;
}

static java::String trimLine(const java::String& in)
{
    size_t a = 0;
    while ( a < static_cast<size_t>(in.length()) && (in.charAt(a) == ' ' || in.charAt(a) == '\t' || in.charAt(a) == '\r' || in.charAt(a) == '\n') ) a++;
    size_t b = in.length();
    while ( b > a && (in.charAt(b-1) == ' ' || in.charAt(b-1) == '\t' || in.charAt(b-1) == '\r' || in.charAt(b-1) == '\n') ) b--;
    return in.substring(a, a + (b - a));
}

/**
Owner of what an import has open: the scene file, the current material, the
open blocks and the body that is being placed. It releases them when the import
ends, also when an exception leaves it. A pointer is null when there is nothing
to release.
*/
class MitSceneImportResources {
  private:
    FILE*& file;
    SimpleMaterial*& currentMaterial;
    CsgBody*& csgBody;
    PolynomialSurface*& polynomial;
    BlobSolid*& blob;
    SimpleBody*& unplacedBody;

  public:
    MitSceneImportResources(FILE*& file, SimpleMaterial*& currentMaterial,
        CsgBody*& csgBody, PolynomialSurface*& polynomial, BlobSolid*& blob,
        SimpleBody*& unplacedBody)
        : file(file), currentMaterial(currentMaterial), csgBody(csgBody),
          polynomial(polynomial), blob(blob), unplacedBody(unplacedBody)
    {
    }

    MitSceneImportResources(const MitSceneImportResources&) = delete;
    MitSceneImportResources& operator=(const MitSceneImportResources&) = delete;

    ~MitSceneImportResources()
    {
        fclose(file);
        delete currentMaterial;
        delete csgBody;
        delete polynomial;
        delete blob;
        delete unplacedBody;
    }
};

void ReaderMitScene::importEnvironment(const char* fileName, SimpleScene* outScene)
{
    if ( outScene == 0 ) {
        Logger::reportMessage("ReaderMitScene", Logger::ERROR, "importEnvironment", "outScene is null");
        throw VSDKFatalException("ReaderMitScene::importEnvironment: outScene is null");
    }

    FILE* file = fopen(fileName, "r");
    if ( !file ) {
        Logger::reportMessage("ReaderMitScene", Logger::ERROR, "importEnvironment", "could not open file");
        throw VSDKFatalException("ReaderMitScene::importEnvironment: could not open file");
    }

    outScene->clearOwnedElements();
    resetState(fileName);

    Camera* camera =
        new Camera();
    SimpleBackground* background = new SimpleBackground();
    outScene->addCamera(camera);
    outScene->addBackground(background);
    outScene->setActiveCameraIndex(0);
    outScene->setActiveBackgroundIndex(0);

    Vector3Dd eye = Vector3Dd(0, 0, 10);
    Vector3Dd up = Vector3Dd(0, 1, 0);
    Vector3Dd lookat = camera->getFocusedPosition();
    bool hasEye = false;
    bool hasLookat = false;
    bool hasViewport = false;
    int viewportXSize = 320;
    int viewportYSize = 240;
    double importedHorizontalFov = 30.0;

    SimpleMaterial* currentMaterial = new SimpleMaterial();
    ReaderMitTriangleGroup triangleGroup;
    bool inTriangles = false;
    ReaderMitQuadGroup quadGroup;
    bool inQuads = false;
    // Open CSG body and its node stack; primitives inside become its leaves.
    CsgBody* csgBody = nullptr;
    java::ArrayList<long long> csgNodes;
    // Open polynomial or blob block.
    PolynomialSurface* polynomial = nullptr;
    BlobSolid* blob = nullptr;
    // Open patch block: its subdivision settings and control points so far.
    bool inPatch = false;
    BezierPatchSubdivision patchSubdivision = BezierPatchSubdivision::UniformGrid;
    int patchUSteps = 0;
    int patchVSteps = 0;
    double patchFlatness = 0;
    int patchPointCount = 0;
    Vector3Dd patchPoints[4][4];
    // Pending placement of the next primitive or outermost csg block.
    bool hasPlacement = false;
    Matrix4x4d placement;
    // Body that is in no scene and no csg block yet.
    SimpleBody* unplacedBody = nullptr;
    MitSceneImportResources resources(file, currentMaterial, csgBody, polynomial, blob,
        unplacedBody);
    auto fail = [](const char* message) {
        throw VSDKFatalException(message);
    };
    // Strips the quotes around a file name.
    auto unquote = [](const char* text) {
        java::String value(text);
        if (value.length() >= 2 && value.charAt(0) == '"' && value.charAt(value.length()-1) == '"')
            value = value.substring(1, 1 + (value.length() - 2));
        return value;
    };
    auto place = [&](SimpleBody* body) {
        if (!hasPlacement) return true;
        hasPlacement = false;
        const Matrix4x4d forward = placement.multiply(body->getAffinePlacement());
        return body->setAffinePlacement(forward, forward.inverse()) == AffinePlacementStatus::Valid;
    };
    // Every primitive takes the current rotation, texture and normal map.
    auto attach = [&](SimpleBody* body) {
        unplacedBody = body;
        dressBody(body);
        if (!place(body)) fail("ReaderMitScene: transform is not an invertible affine map");
        unplacedBody = nullptr;
        if (csgBody == nullptr) { outScene->addBody(body); return; }
        if (!csgBody->addLeaf((long int)csgNodes.get(csgNodes.size()-1), body))
            fail("ReaderMitScene: invalid csg operand");
    };

    char lineBuf[1024];
    while ( fgets(lineBuf, sizeof(lineBuf), file) ) {
        // Remove comment
        char* sharp = strchr(lineBuf, '#');
        if ( sharp ) {
            *sharp = '\0';
        }
        java::String javaLine(lineBuf);
        javaLine = trimLine(javaLine);
        if ( javaLine.isEmpty() ) {
            continue;
        }

        char cmdStr[256] = {0};
        sscanf(javaLine.c_str(), "%255s", cmdStr);
        java::String cmd(cmdStr);

        if ( polynomial != nullptr && !cmd.equals("term") && !cmd.equals("end") )
            fail("ReaderMitScene: poly blocks only hold term lines");
        if ( blob != nullptr && !cmd.equals("component") && !cmd.equals("end") )
            fail("ReaderMitScene: blob blocks only hold component lines");
        if ( inPatch && !cmd.equals("control") && !cmd.equals("end") )
            fail("ReaderMitScene: patch blocks only hold control lines");
        if ( inTriangles && !cmd.equals("v") && !cmd.equals("f") && !cmd.equals("surface") && !cmd.equals("end") )
            fail("ReaderMitScene: triangles blocks only hold v, f and surface lines");
        if ( inQuads && !cmd.equals("v") && !cmd.equals("q") && !cmd.equals("surface") && !cmd.equals("end") )
            fail("ReaderMitScene: quads blocks only hold v, q and surface lines");
        if ( cmd.equals("transform") ) {
            double m[12];
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",
                    &m[0], &m[1], &m[2], &m[3], &m[4], &m[5], &m[6], &m[7], &m[8], &m[9],
                    &m[10], &m[11]) != 12) fail("ReaderMitScene: transform requires twelve numbers");
            for (int i = 0; i < 12; ++i)
                if (!java::Double::isFinite(m[i])) fail("ReaderMitScene: transform requires finite numbers");
            if (hasPlacement) fail("ReaderMitScene: transform must be followed by a primitive");
            const double rows[4][4] = {{m[0], m[1], m[2], m[3]}, {m[4], m[5], m[6], m[7]},
                {m[8], m[9], m[10], m[11]}, {0, 0, 0, 1}};
            placement = Matrix4x4d(rows);
            hasPlacement = true;
        }
        else if ( cmd.equals("poly") ) {
            int order = 0;
            char option[256] = {0};
            const int fields = sscanf(javaLine.c_str(), "%*s %d %255s", &order, option);
            if (fields < 1 || !PolynomialSurface::isValidOrder(order) ||
                (fields == 2 && !java::String(option).equals("sturm")))
                fail("ReaderMitScene: poly requires an order from 2 to 7 and optionally sturm");
            polynomial = new PolynomialSurface(order, fields == 2);
        }
        else if ( cmd.equals("term") && polynomial != nullptr ) {
            double coefficient;
            int x, y, z;
            if (sscanf(javaLine.c_str(), "%*s %lf %d %d %d", &coefficient, &x, &y, &z) != 4 ||
                !java::Double::isFinite(coefficient))
                fail("ReaderMitScene: term requires a coefficient and three powers");
            const int index = PolynomialSurface::getTermIndex(polynomial->getOrder(), x, y, z);
            if (index < 0) fail("ReaderMitScene: term powers exceed the polynomial order");
            polynomial->getCoefficients()[index] += coefficient;
        }
        else if ( cmd.equals("end") && polynomial != nullptr ) {
            SimpleBody* body = new SimpleBody();
            body->setGeometry(polynomial);
            polynomial = nullptr;
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("blob") ) {
            double threshold;
            char option[256] = {0};
            const int fields = sscanf(javaLine.c_str(), "%*s %lf %255s", &threshold, option);
            if (fields < 1 || !java::Double::isFinite(threshold) ||
                (fields == 2 && !java::String(option).equals("sturm")))
                fail("ReaderMitScene: blob requires a threshold and optionally sturm");
            blob = new BlobSolid(threshold, fields == 2);
        }
        else if ( cmd.equals("component") && blob != nullptr ) {
            double strength, radius, x, y, z;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf", &strength, &radius, &x, &y, &z) != 5)
                fail("ReaderMitScene: component requires strength, radius and center");
            const BlobComponent component(Vector3Dd(x, y, z), radius, strength);
            if (component.isDegenerate()) fail("ReaderMitScene: degenerate blob component");
            blob->addComponent(component);
        }
        else if ( cmd.equals("end") && blob != nullptr ) {
            if (blob->getComponentCount() == 0) fail("ReaderMitScene: blob requires a component");
            SimpleBody* body = new SimpleBody();
            body->setGeometry(blob);
            blob = nullptr;
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("patch") ) {
            if (csgBody) fail("ReaderMitScene: patches are open surfaces and cannot be csg operands");
            char method[256] = {0};
            char option[256] = {0};
            int uSteps = 0, vSteps = 0;
            double flatnessValue = 0.1;
            const int fields = sscanf(javaLine.c_str(), "%*s %255s %d %d %255s %lf", method, &uSteps,
                &vSteps, option, &flatnessValue);
            const java::String name(method);
            if (name.equals("uniform")) patchSubdivision = BezierPatchSubdivision::UniformGrid;
            else if (name.equals("grid")) patchSubdivision = BezierPatchSubdivision::PrecomputedGrid;
            else if (name.equals("adaptive")) patchSubdivision = BezierPatchSubdivision::Adaptive;
            else if (name.equals("tree")) patchSubdivision = BezierPatchSubdivision::AdaptiveTree;
            else if (name.equals("smooth")) patchSubdivision = BezierPatchSubdivision::SmoothGrid;
            else fail("ReaderMitScene: patch requires uniform, grid, adaptive, tree or smooth");
            if (!(fields == 3 || (fields == 5 && java::String(option).equals("flatness") &&
                    java::Double::isFinite(flatnessValue) && flatnessValue >= 0)) ||
                uSteps < 1 || vSteps < 1 || uSteps > 64 || vSteps > 64)
                fail("ReaderMitScene: patch requires steps from 1 to 64 and optionally flatness <value>");
            inPatch = true;
            patchUSteps = uSteps;
            patchVSteps = vSteps;
            patchFlatness = flatnessValue;
            patchPointCount = 0;
        }
        else if ( cmd.equals("control") && inPatch ) {
            double x, y, z;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &x, &y, &z) != 3 ||
                !java::Double::isFinite(x) || !java::Double::isFinite(y) || !java::Double::isFinite(z))
                fail("ReaderMitScene: control requires three finite coordinates");
            if (patchPointCount >= 16) fail("ReaderMitScene: patch takes 16 control points");
            patchPoints[patchPointCount / 4][patchPointCount % 4] = Vector3Dd(x, y, z);
            patchPointCount++;
        }
        else if ( cmd.equals("end") && inPatch ) {
            if (patchPointCount != 16) fail("ReaderMitScene: patch takes 16 control points");
            inPatch = false;
            SimpleBody* body = new SimpleBody();
            body->setGeometry(new SubdividedBezierPatch(patchSubdivision, patchUSteps, patchVSteps,
                patchFlatness, patchPoints));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("heightfield") ) {
            char path[512] = {0};
            char option[256] = {0};
            double water = 0;
            const int fields = sscanf(javaLine.c_str(), "%*s %511s %255s %lf", path, option, &water);
            if (fields != 1 && !(fields == 3 && java::String(option).equals("water") && java::Double::isFinite(water)))
                fail("ReaderMitScene: heightfield requires a file and optionally water <level>");
            // Relative files are resolved from the scene file's directory.
            java::String resolved(path);
            const char* slash = strrchr(fileName, '/');
            if (path[0] != '/' && slash != nullptr)
                resolved = java::String(fileName).substring(0, (size_t)(slash - fileName) + 1) + resolved;
            HeightFieldSolid* heightField = nullptr;
            try {
                heightField = ReaderAltimetry::importHeightField(resolved.c_str());
            }
            catch (const VSDKFatalException&) {
                fail("ReaderMitScene: could not read the heightfield altimetry file");
            }
            if (fields == 3) {
                Vector3Dd minimum = heightField->getMinimum().withY(water);
                Vector3Dd maximum = heightField->getMaximum();
                if (!(water < maximum.y())) {
                    delete heightField;
                    fail("ReaderMitScene: heightfield water level must lie below its highest point");
                }
                heightField->setBounds(minimum, maximum);
                heightField->updateBlocks();
            }
            SimpleBody* body = new SimpleBody();
            body->setGeometry(heightField);
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("triangles") ) {
            if (csgBody) fail("ReaderMitScene: triangles cannot be csg operands");
            if (hasPlacement) fail("ReaderMitScene: triangles cannot be transformed");
            if (inTriangles || inQuads) fail("ReaderMitScene: nested mesh block");
            triangleGroup.reset();
            inTriangles = true;
        }
        else if ( cmd.equals("v") && inTriangles ) {
            double x, y, z;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &x, &y, &z) != 3 ||
                !triangleGroup.addVertex(Vector3Dd(x,y,z))) {
                fail("ReaderMitScene: invalid triangle vertex");
            }
        }
        else if ( cmd.equals("f") && inTriangles ) {
            if (!triangleGroup.addFace(javaLine.c_str() + 1)) {
                fail("ReaderMitScene: invalid triangle face");
            }
        }
        else if ( cmd.equals("end") && inTriangles ) {
            SimpleBody* mesh = triangleGroup.flush(outScene, currentMaterial);
            if (mesh != nullptr) applyRotation(mesh);
            triangleGroup.reset();
            inTriangles = false;
        }
        else if ( cmd.equals("csg") ) {
            char operationStr[256] = {0};
            char evaluatorStr[256] = {0};
            const int fields = sscanf(javaLine.c_str(), "%*s %255s %255s", operationStr, evaluatorStr);
            java::String operationName(operationStr);
            java::String evaluatorName(evaluatorStr);
            CsgOperation operation = CsgOperation::UNION;
            if ( operationName.equals("union") ) operation = CsgOperation::UNION;
            else if ( operationName.equals("intersection") ) operation = CsgOperation::INTERSECTION;
            else if ( operationName.equals("difference") ) operation = CsgOperation::DIFFERENCE;
            else fail("ReaderMitScene: csg requires union, intersection or difference");
            if ( csgBody == nullptr ) {
                CsgBodyEvaluator evaluator = CsgBodyEvaluator::ROTH;
                if ( fields == 2 && evaluatorName.equals("pov") ) evaluator = CsgBodyEvaluator::CROSSING_MEMBERSHIP;
                else if ( fields == 2 && !evaluatorName.equals("roth") ) fail("ReaderMitScene: csg evaluator must be roth or pov");
                csgBody = new CsgBody(operation, evaluator);
                csgBody->setMaterial(new SimpleMaterial(*currentMaterial));
                if (!place(csgBody)) fail("ReaderMitScene: transform is not an invertible affine map");
                csgNodes.add(0);
            }
            else {
                if ( fields == 2 ) fail("ReaderMitScene: only the outermost csg selects an evaluator");
                if ( hasPlacement ) fail("ReaderMitScene: nested csg blocks cannot be transformed");
                const long int node = csgBody->addNode((long int)csgNodes.get(csgNodes.size()-1), operation);
                if ( node < 0 ) fail("ReaderMitScene: invalid csg node");
                csgNodes.add(node);
            }
        }
        else if ( cmd.equals("end") && csgBody ) {
            csgNodes.remove(csgNodes.size()-1);
            if ( csgNodes.size() == 0 ) {
                outScene->addBody(csgBody);
                csgBody = nullptr;
            }
        }
        else if ( cmd.equals("viewport") ) {
            int w, h;
            if ( sscanf(javaLine.c_str(), "%*s %d %d", &w, &h) == 2 ) {
                viewportXSize = w;
                viewportYSize = h;
                hasViewport = true;
            }
        }
        else if ( cmd.equals("eye") ) {
            double x, y, z;
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &x, &y, &z) == 3 ) {
                eye = Vector3Dd(x, y, z);
                hasEye = true;
            }
        }
        else if ( cmd.equals("up") ) {
            double x, y, z;
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &x, &y, &z) == 3 ) {
                up = Vector3Dd(x, y, z);
            }
        }
        else if ( cmd.equals("lookat") ) {
            double x, y, z;
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &x, &y, &z) == 3 ) {
                lookat = Vector3Dd(x, y, z);
                hasLookat = true;
            }
        }
        else if ( cmd.equals("fov") ) {
            double fov;
            if ( sscanf(javaLine.c_str(), "%*s %lf", &fov) == 1 ) {
                importedHorizontalFov = fov;
            }
        }
        else if ( cmd.equals("background") ) {
            double r, g, b;
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &r, &g, &b) == 3 ) {
                background->setColor(r, g, b);
                outScene->setActiveBackgroundIndex(0);
            }
        }
        else if ( cmd.equals("surface") ) {
            if (inTriangles) {
                SimpleBody* mesh = triangleGroup.flush(outScene, currentMaterial);
                if (mesh != nullptr) applyRotation(mesh);
            }
            if (inQuads) {
                SimpleBody* mesh = quadGroup.flush(outScene, currentMaterial);
                if (mesh != nullptr) applyRotation(mesh);
            }
            double r, g, b;
            double ka, kd, ks;
            double ns;
            double kr, kt, index;
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",
                        &r, &g, &b, &ka, &kd, &ks, &ns, &kr, &kt, &index) == 10 ) {
                delete currentMaterial;
                currentMaterial = new SimpleMaterial(
                    "surface",
                    ColorRgb(r * ka, g * ka, b * ka),
                    ColorRgb(r * kd, g * kd, b * kd),
                    ColorRgb(ks, ks, ks),
                    ColorRgb(0.0, 0.0, 0.0),
                    ColorRgb(0.0, 0.0, 0.0),
                    true,
                    kr,
                    kt,
                    index,
                    1.0,
                    ns);
            }
        }
        else if ( cmd.equals("box") ) {
            double xmin, ymin, zmin, xmax, ymax, zmax;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf %lf",
                    &xmin, &ymin, &zmin, &xmax, &ymax, &zmax) != 6 ||
                !java::Double::isFinite(xmin) || !java::Double::isFinite(ymin) || !java::Double::isFinite(zmin) ||
                !java::Double::isFinite(xmax) || !java::Double::isFinite(ymax) || !java::Double::isFinite(zmax) ||
                xmin >= xmax || ymin >= ymax || zmin >= zmax) {
                fail("ReaderMitScene: box requires ordered minimum and maximum corners");
            }
            SimpleBody* b = new SimpleBody();
            b->setGeometry(new Box(Vector3Dd(xmin,ymin,zmin), Vector3Dd(xmax,ymax,zmax)));
            b->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(b);
        }
        else if ( cmd.equals("halfspace") ) {
            double a, b, c, d;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf", &a, &b, &c, &d) != 4 ||
                !java::Double::isFinite(a) || !java::Double::isFinite(b) ||
                !java::Double::isFinite(c) || !java::Double::isFinite(d) ||
                (a == 0 && b == 0 && c == 0)) {
                fail("ReaderMitScene: halfspace requires a nonzero normal and constant");
            }
            SimpleBody* body = new SimpleBody();
            body->setGeometry(new PlanarHalfSpace(a,b,c,d));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("quadric") ) {
            double xx, yy, zz, xy, xz, yz, x, y, z, c;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",
                    &xx, &yy, &zz, &xy, &xz, &yz, &x, &y, &z, &c) != 10) {
                fail("ReaderMitScene: quadric requires ten coefficients");
            }
            SimpleBody* b = new SimpleBody();
            b->setGeometry(new QuadricSurface(Vector3Dd(xx,yy,zz), Vector3Dd(xy,xz,yz),
                Vector3Dd(x,y,z), c));
            b->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(b);
        }
        else if ( cmd.equals("sphere") ) {
            double x, y, z, r;
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf", &x, &y, &z, &r) == 4 ) {
                SimpleBody* b = new SimpleBody();
                b->setGeometry(new Sphere(r));
                b->setPosition(Vector3Dd(x, y, z));
                b->setMaterial(new SimpleMaterial(*currentMaterial));
                attach(b);
            }
            else fail("ReaderMitScene: sphere requires a center and a radius");
        }
        else if ( cmd.equals("light") ) {
            double r, g, b;
            char typeStr[256] = {0};
            if ( sscanf(javaLine.c_str(), "%*s %lf %lf %lf %255s", &r, &g, &b, typeStr) == 4 ) {
                java::String type(typeStr);
                if ( type.equals("ambient") ) {
                    outScene->addLight(new AmbientLight(ColorRgb(r,g,b)));
                }
                else if ( type.equals("point") ) {
                    double x, y, z;
                    if ( sscanf(javaLine.c_str(), "%*s %*f %*f %*f %*s %lf %lf %lf", &x, &y, &z) == 3 ) {
                        outScene->addLight(new PointLight(Vector3Dd(x,y,z), ColorRgb(r,g,b)));
                    }
                }
                else if ( type.equals("directional") ) {
                    double x, y, z;
                    if ( sscanf(javaLine.c_str(), "%*s %*f %*f %*f %*s %lf %lf %lf", &x, &y, &z) == 3 ) {
                        outScene->addLight(new DirectionalLight(Vector3Dd(x,y,z), ColorRgb(r,g,b)));
                    }
                    else fail("ReaderMitScene: directional light requires a direction");
                }
                else fail("ReaderMitScene: light type must be ambient, point or directional");
            }
            else fail("ReaderMitScene: light requires a color and a type");
        }
        else if ( cmd.equals("cube") ) {
            double x, y, z, size;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf", &x, &y, &z, &size) != 4 ||
                !java::Double::isFinite(size) || size <= 0)
                fail("ReaderMitScene: cube requires a center and a positive size");
            SimpleBody* body = new SimpleBody();
            body->setGeometry(new Box(size, size, size));
            body->setPosition(Vector3Dd(x, y, z));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("cylinder") ) {
            double x, y, z, bottomRadius, topRadius, height;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf %lf",
                    &x, &y, &z, &bottomRadius, &topRadius, &height) != 6 ||
                !(bottomRadius >= 0) || !(topRadius >= 0) || !(height > 0) ||
                (bottomRadius == 0 && topRadius == 0))
                fail("ReaderMitScene: cylinder requires a base center, two radii and a positive height");
            if (csgBody) fail("ReaderMitScene: cylinder cannot be a csg operand");
            SimpleBody* body = new SimpleBody();
            body->setGeometry(new Cone(bottomRadius, topRadius, height));
            body->setPosition(Vector3Dd(x, y, z));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("torus") ) {
            double x, y, z, majorRadius, minorRadius;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf",
                    &x, &y, &z, &majorRadius, &minorRadius) != 5 ||
                !(majorRadius > 0) || !(minorRadius > 0))
                fail("ReaderMitScene: torus requires a center and two positive radii");
            if (csgBody) fail("ReaderMitScene: torus cannot be a csg operand");
            SimpleBody* body = new SimpleBody();
            body->setGeometry(new Torus(majorRadius, minorRadius));
            body->setPosition(Vector3Dd(x, y, z));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("prism") ) {
            // prism x y z height n x1 y1 ... xn yn: a simple polygon of n
            // vertices on the plane z = 0 of the body, placed at (x, y, z),
            // swept height units along +Z. It is a parametric solid, so it
            // can be a csg operand.
            const char* cursor = javaLine.c_str();
            while ( *cursor != '\0' && *cursor != ' ' && *cursor != '\t' ) cursor++;
            double values[5];
            bool ok = true;
            for ( int i = 0; i < 5 && ok; i++ ) {
                char* next = nullptr;
                values[i] = strtod(cursor, &next);
                ok = next != cursor && java::Double::isFinite(values[i]);
                cursor = next;
            }
            const int n = ok && values[4] >= 3 && values[4] <= 100000 ? (int)values[4] : 0;
            ok = ok && n >= 3 && values[4] == (double)n && values[3] > 0;
            java::ArrayList<Vector2Dd> polygon;
            for ( int i = 0; i < 2 * n && ok; i += 2 ) {
                char* next = nullptr;
                const double px = strtod(cursor, &next);
                ok = next != cursor && java::Double::isFinite(px);
                cursor = next;
                if ( !ok ) break;
                const double py = strtod(cursor, &next);
                ok = next != cursor && java::Double::isFinite(py);
                cursor = next;
                polygon.add(Vector2Dd(px, py));
            }
            while ( ok && (*cursor == ' ' || *cursor == '\t') ) cursor++;
            ok = ok && *cursor == '\0';
            if ( !ok ) fail("ReaderMitScene: prism requires a base position, a positive height, a vertex count of at least 3 and that many x y pairs");
            Prism* prism = new Prism(polygon, values[3]);
            if ( !prism->hasValidParameters() ) {
                delete prism;
                fail("ReaderMitScene: prism base must be a simple polygon with non-zero area");
            }
            SimpleBody* body = new SimpleBody();
            body->setGeometry(prism);
            body->setPosition(Vector3Dd(values[0], values[1], values[2]));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("polybox") || cmd.equals("appel") ) {
            if (csgBody) fail("ReaderMitScene: polyhedral solids cannot be csg operands");
            double x, y, z;
            double scale = 1.0;
            PolyhedralBoundedSolid* solid = nullptr;
            if ( cmd.equals("polybox") ) {
                double sx, sy, sz;
                if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf %lf %lf %lf",
                        &x, &y, &z, &sx, &sy, &sz) != 6 || !(sx > 0) || !(sy > 0) || !(sz > 0))
                    fail("ReaderMitScene: polybox requires a center and three positive sizes");
                Box box(sx, sy, sz);
                solid = box.exportToPolyhedralBoundedSolid();
            }
            else {
                int id;
                const int fields = sscanf(javaLine.c_str(), "%*s %d %lf %lf %lf %lf",
                    &id, &x, &y, &z, &scale);
                if (fields < 4 || (fields == 5 && !(scale > 0)) || id < 1 || id > 3)
                    fail("ReaderMitScene: appel requires an object 1 to 3, a center and optionally a positive scale");
                if (id == 1) solid = SimpleTestGeometryLibrary::createTestObjectAPPE1967_1();
                else if (id == 2) solid = SimpleTestGeometryLibrary::createTestObjectAPPE1967_2();
                else solid = SimpleTestGeometryLibrary::createTestObjectAPPE1967_3();
                // The APPEL objects are modelled in [0,1]^3; center them on the origin.
                PolyhedralBoundedSolidModeler::applyTransformation(solid,
                    Matrix4x4d().translation(-0.5, -0.5, -0.5));
            }
            if (solid == nullptr) fail("ReaderMitScene: could not build the polyhedral solid");
            SimpleBody* body = new SimpleBody();
            body->setGeometry(solid);
            body->setPosition(Vector3Dd(x, y, z));
            body->setScale(Vector3Dd(scale, scale, scale));
            body->setMaterial(new SimpleMaterial(*currentMaterial));
            attach(body);
        }
        else if ( cmd.equals("obj") ) {
            char path[512] = {0};
            double x, y, z;
            double scale = 1.0;
            const int fields = sscanf(javaLine.c_str(), "%*s %511s %lf %lf %lf %lf",
                path, &x, &y, &z, &scale);
            if (fields < 4 || (fields == 5 && !(scale > 0)))
                fail("ReaderMitScene: obj requires a file, a position and optionally a positive scale");
            if (csgBody || hasPlacement) fail("ReaderMitScene: obj models cannot be csg operands or transformed");
            if (!importObj(unquote(path), Vector3Dd(x, y, z), scale, currentMaterial, outScene))
                fail("ReaderMitScene: could not read the obj file");
        }
        else if ( cmd.equals("quads") ) {
            if (csgBody) fail("ReaderMitScene: quads cannot be csg operands");
            if (hasPlacement) fail("ReaderMitScene: quads cannot be transformed");
            if (inQuads || inTriangles) fail("ReaderMitScene: nested mesh block");
            quadGroup.reset();
            inQuads = true;
        }
        else if ( cmd.equals("v") && inQuads ) {
            double x, y, z;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &x, &y, &z) != 3 ||
                !quadGroup.addVertex(Vector3Dd(x, y, z)))
                fail("ReaderMitScene: invalid quad vertex");
        }
        else if ( cmd.equals("q") && inQuads ) {
            if (!quadGroup.addQuad(javaLine.c_str() + 1)) fail("ReaderMitScene: invalid quad face");
        }
        else if ( cmd.equals("end") && inQuads ) {
            SimpleBody* mesh = quadGroup.flush(outScene, currentMaterial);
            if (mesh != nullptr) applyRotation(mesh);
            quadGroup.reset();
            inQuads = false;
        }
        else if ( cmd.equals("rotation") ) {
            double a, b, c;
            if (sscanf(javaLine.c_str(), "%*s %lf %lf %lf", &a, &b, &c) != 3 ||
                !java::Double::isFinite(a) || !java::Double::isFinite(b) || !java::Double::isFinite(c))
                fail("ReaderMitScene: rotation requires three finite angles");
            yaw = a;
            pitch = b;
            roll = c;
        }
        else if ( cmd.equals("texture") ) {
            char path[512] = {0};
            if (sscanf(javaLine.c_str(), "%*s %511s", path) != 1)
                fail("ReaderMitScene: texture requires a file");
            currentTexture = loadTexture(unquote(path), outScene);
            if (currentTexture == nullptr) fail("ReaderMitScene: could not read the texture file");
        }
        else if ( cmd.equals("notexture") ) {
            currentTexture = nullptr;
        }
        else if ( cmd.equals("bumpmap") ) {
            char path[512] = {0};
            double sx = 1, sy = 1, sz = 0.2;
            const int fields = sscanf(javaLine.c_str(), "%*s %511s %lf %lf %lf", path, &sx, &sy, &sz);
            if (fields != 1 && fields != 4)
                fail("ReaderMitScene: bumpmap requires a file and optionally three scale factors");
            currentNormalMap = loadNormalMap(unquote(path), Vector3Dd(sx, sy, sz), outScene);
            if (currentNormalMap == nullptr) fail("ReaderMitScene: could not read the bump map file");
        }
        else if ( cmd.equals("nobumpmap") ) {
            currentNormalMap = nullptr;
        }
        else if ( cmd.equals("backgroundcubemap") ) {
            char directoryStr[512] = {0};
            java::String directory("../../cubemaps/dorise1");
            if (sscanf(javaLine.c_str(), "%*s %511s", directoryStr) == 1) directory = unquote(directoryStr);
            RGBAImageUncompressed* faces[6];
            for (int i = 0; i < 6; ++i) {
                char name[32];
                snprintf(name, sizeof(name), "/entorno%d.jpg", i);
                faces[i] = ImagePersistence::importRGBA(java::File(resolveResource(directory + name)));
                if (faces[i] != nullptr && (faces[i]->getXSize() <= 0 || faces[i]->getYSize() <= 0)) {
                    delete faces[i];
                    faces[i] = nullptr;
                }
                if (faces[i] == nullptr) {
                    for (int j = 0; j < i; ++j) delete faces[j];
                    fail("ReaderMitScene: could not read the cubemap faces");
                }
            }
            for (int i = 0; i < 6; ++i) outScene->addImage(faces[i]);
            outScene->addBackground(new CubemapBackground(camera,
                faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]));
            outScene->setActiveBackgroundIndex((int)outScene->getBackgrounds().size() - 1);
        }
        else fail("ReaderMitScene: unsupported command");
    }

    if (polynomial) fail("ReaderMitScene: unterminated poly block");
    if (blob) fail("ReaderMitScene: unterminated blob block");
    if (inPatch) fail("ReaderMitScene: unterminated patch block");
    if (hasPlacement) fail("ReaderMitScene: transform must be followed by a primitive");
    if (csgBody) fail("ReaderMitScene: unterminated csg block");
    if (inTriangles || inQuads) fail("ReaderMitScene: unterminated mesh block");

    if ( hasEye ) {
        camera->setPosition(eye);
    }
    camera->setUpDirect(up);
    if ( hasLookat ) {
        camera->setFocusedPositionMaintainingOrthogonality(lookat);
    }

    if ( viewportXSize > 0 && viewportYSize > 0 ) {
        double aspect = ((double)viewportXSize) / ((double)viewportYSize);
        double horizontalHalfAngle = importedHorizontalFov * M_PI / 360.0;
        double verticalHalfAngle = std::atan(std::tan(horizontalHalfAngle) / aspect);
        double verticalFov = (verticalHalfAngle * 360.0) / M_PI;
        camera->setFov(verticalFov);
    }
    if ( hasViewport ) {
        camera->updateViewportResize(viewportXSize, viewportYSize);
    }
    else {
        camera->updateVectors();
    }
}
