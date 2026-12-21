#include <cmath>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlPrototypeExpander.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeImporter.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBPixel.h"

WrlSceneImporter::WrlSceneImporter(
    SimpleScene *inScene, java::ArrayList<WrlDiagnostic> *inDiagnostics, WrlResourceProvider *inProvider,
    const java::String &inBaseUrl):
    scene(inScene),
    diagnostics(inDiagnostics),
    provider(inProvider),
    baseUrl(inBaseUrl),
    inlineUrls(),
    inlineDocuments(),
    inlineLine(0),
    geometries(),
    images(),
    backgroundFound(false)
{
    inlineUrls.add(inBaseUrl);
}

WrlSceneImporter::~WrlSceneImporter()
{
    for ( long i = 0; i < inlineDocuments.size(); i++ ) {
        delete inlineDocuments.get(i);
    }
}

Matrix4x4d
WrlSceneImporter::getYUpToZUp()
{
    return Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(1, 0, 0));
}

void
WrlSceneImporter::importScene(
    const WrlDocument &document,
    const java::String &baseUrl,
    WrlResourceProvider *provider,
    SimpleScene *scene,
    java::ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlDocument *expanded = WrlPrototypeExpander::expand(document, baseUrl, provider, diagnostics);
    WrlSceneImporter importer(scene, diagnostics, provider, baseUrl);
    java::ArrayList<const WrlNode *> roots = expanded->getRootNodes();
    for ( long i = 0; i < roots.size(); i++ ) {
        importer.importNode(roots.get(i), getYUpToZUp(), true);
    }
    delete expanded;
}

/// Inside an Inline, on the line of the outermost Inline, with the file and line of the node
void
WrlSceneImporter::report(const WrlNode *node, const java::String &message)
{
    if ( diagnostics == nullptr ) {
        return;
    }
    if ( inlineUrls.size() > 1 ) {
        diagnostics->add(WrlDiagnostic(WRL_WARNING, inlineLine, java::String("in \"") + baseUrl + "\", line " +
            java::String::valueOf(node->getLine()) + ": " + message));
    } else {
        diagnostics->add(WrlDiagnostic(WRL_WARNING, node->getLine(), message));
    }
}

//= Field values ==============================================================

Vector3Dd
WrlSceneImporter::vectorOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    if ( value.getNumberCount() < 3 ) {
        return Vector3Dd(0, 0, 0);
    }
    return Vector3Dd(value.getNumber(0), value.getNumber(1), value.getNumber(2));
}

ColorRgb
WrlSceneImporter::colorOf(const WrlNode *node, const char *field, double factor)
{
    Vector3Dd color = vectorOf(node, field);
    return ColorRgb(color.x() * factor, color.y() * factor, color.z() * factor);
}

double
WrlSceneImporter::numberOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    return value.getNumberCount() > 0 ? value.getNumber(0) : 0.0;
}

const WrlNode *
WrlSceneImporter::nodeOf(const WrlNode *node, const char *field)
{
    WrlFieldValue value = node->getValue(field);
    return value.getNodeCount() > 0 ? value.getNode(0) : nullptr;
}

/// The matrix of a Transform (6.52): T x C x R x SR x S x -SR x -C
Matrix4x4d
WrlSceneImporter::transformOf(const WrlNode *transform)
{
    WrlFieldValue rotation = transform->getValue("rotation");
    WrlFieldValue scaleOrientation = transform->getValue("scaleOrientation");
    Vector3Dd center = vectorOf(transform, "center");
    Matrix4x4d r = Matrix4x4d().axisRotation(rotation.getNumber(3),
        rotation.getNumber(0), rotation.getNumber(1), rotation.getNumber(2));
    Matrix4x4d sr = Matrix4x4d().axisRotation(scaleOrientation.getNumber(3),
        scaleOrientation.getNumber(0), scaleOrientation.getNumber(1), scaleOrientation.getNumber(2));
    return Matrix4x4d().translation(vectorOf(transform, "translation"))
        .multiply(Matrix4x4d().translation(center))
        .multiply(r)
        .multiply(sr)
        .multiply(Matrix4x4d().scale(vectorOf(transform, "scale")))
        .multiply(sr.transpose())
        .multiply(Matrix4x4d().translation(center.multiply(-1.0)));
}

//= Scene graph ===============================================================

void
WrlSceneImporter::importChildren(const WrlNode *node, const char *field, const Matrix4x4d &placement)
{
    WrlFieldValue children = node->getValue(field);
    for ( int i = 0; i < children.getNodeCount(); i++ ) {
        importNode(children.getNode(i), placement, false);
    }
}

void
WrlSceneImporter::importNode(const WrlNode *node, const Matrix4x4d &placement, bool topLevel)
{
    const java::String &type = node->getTypeName();
    if ( type.equals("Transform") ) {
        importChildren(node, "children", placement.multiply(transformOf(node)));
    } else if ( type.equals("Group") || type.equals("Anchor") || type.equals("Collision") ) {
        importChildren(node, "children", placement);
    } else if ( type.equals("Billboard") ) {
        report(node, java::String("Billboard keeps its children in their initial orientation"));
        importChildren(node, "children", placement);
    } else if ( type.equals("Switch") ) {
        WrlFieldValue choices = node->getValue("choice");
        int which = static_cast<int>(numberOf(node, "whichChoice"));
        if ( which >= 0 && which < choices.getNodeCount() ) {
            importNode(choices.getNode(which), placement, false);
        }
    } else if ( type.equals("LOD") ) {
        WrlFieldValue levels = node->getValue("level");
        if ( levels.getNodeCount() > 0 ) {
            importNode(levels.getNode(0), placement, false);
        }
        if ( levels.getNodeCount() > 1 ) {
            report(node, java::String("LOD gives only its most detailed level"));
        }
    } else if ( type.equals("Shape") ) {
        importShape(node, placement);
    } else if ( type.equals("PointLight") || type.equals("SpotLight") || type.equals("DirectionalLight") ) {
        importLight(node, placement, topLevel);
    } else if ( type.equals("Viewpoint") ) {
        importViewpoint(node, placement);
    } else if ( type.equals("Background") ) {
        importBackground(node);
    } else if ( type.equals("Inline") ) {
        importInline(node, placement);
    } else if ( type.equals("Fog") ) {
        report(node, java::String("Fog has no VITRAL equivalent and is left out"));
    } else if ( type.equals("Sound") ) {
        report(node, java::String("Sound is left out"));
    }
    // Sensors, interpolators, scripts, WorldInfo and NavigationInfo have no effect on the scene
}

bool
WrlSceneImporter::isBeingInlined(const java::String &url) const
{
    for ( long i = 0; i < inlineUrls.size(); i++ ) {
        if ( inlineUrls.get(i).equals(url) ) {
            return true;
        }
    }
    return false;
}

/**
The first of the URLs that the provider opens is read, expanded and
imported in place of the Inline (6.25). Its problems are reported on the
line of the Inline, with their own line in the inlined file
*/
void
WrlSceneImporter::importInline(const WrlNode *node, const Matrix4x4d &placement)
{
    WrlFieldValue urls = node->getValue("url");
    if ( provider == nullptr ) {
        report(node, java::String("Inline is left out: there is no resource provider"));
        return;
    }
    bool unreadable = false;
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        java::String url = WrlResourceProvider::resolve(urls.getString(i), baseUrl);
        if ( isBeingInlined(url) ) {
            report(node, java::String("Inline \"") + url + "\" includes itself and is left out");
            return;
        }
        if ( inlineUrls.size() > MAXIMUM_INLINE_DEPTH ) {
            report(node, java::String("Inline \"") + url + "\" is nested too deep and is left out");
            return;
        }
        PersistenceElement *source = provider->open(url);
        if ( source == nullptr ) {
            continue;
        }
        java::ArrayList<WrlDiagnostic> found;
        WrlDocument *document = ReaderWrl::readDocument(source, &found);
        source->close();
        delete source;
        WrlDocument *expanded = nullptr;
        if ( document != nullptr && !ReaderWrl::hasErrors(found) ) {
            expanded = WrlPrototypeExpander::expand(*document, url, provider, &found);
        }
        delete document;
        if ( expanded == nullptr ) {
            // As a missing file: the next URL is tried (4.5.2)
            java::String reason;
            for ( long j = 0; j < found.size() && reason.isEmpty(); j++ ) {
                if ( found.get(j).isError() ) {
                    reason = found.get(j).toString();
                }
            }
            report(node, java::String("Inline \"") + url + "\" is not read as VRML 97 (" + reason + ")");
            unreadable = true;
            continue;
        }
        for ( long j = 0; j < found.size(); j++ ) {
            report(node, java::String("in Inline \"") + url + "\", " + found.get(j).toString());
        }
        inlineDocuments.add(expanded);
        if ( inlineUrls.size() == 1 ) {
            inlineLine = node->getLine();
        }
        java::String outerUrl = baseUrl;
        baseUrl = url;
        inlineUrls.add(url);
        java::ArrayList<const WrlNode *> roots = expanded->getRootNodes();
        for ( long j = 0; j < roots.size(); j++ ) {
            importNode(roots.get(j), placement, false);
        }
        inlineUrls.remove(inlineUrls.size() - 1);
        baseUrl = outerUrl;
        return;
    }
    report(node, java::String(unreadable ? "Inline is left out: none of its URLs can be read" :
        "Inline is left out: none of its URLs can be opened"));
}

//= Shapes ====================================================================

void
WrlSceneImporter::importShape(const WrlNode *shape, const Matrix4x4d &placement)
{
    const WrlNode *geometryNode = nodeOf(shape, "geometry");
    if ( geometryNode == nullptr ) {
        return;
    }
    Matrix4x4d local;
    bool shared = geometries.containsKey(geometryNode);
    Geometry *geometry = importGeometry(geometryNode, &local);
    if ( geometry == nullptr ) {
        return;
    }
    Image *texture = importTexture(shape);
    bool faceSet = geometryNode->getTypeName().equals("IndexedFaceSet");
    if ( texture != nullptr && faceSet && nodeOf(geometryNode, "texCoord") == nullptr ) {
        report(geometryNode, java::String("IndexedFaceSet without texCoord has no texture coordinates: "
            "VRML's default mapping is not generated yet"));
    } else if ( texture != nullptr && (geometryNode->getTypeName().equals("Box") ||
                geometryNode->getTypeName().equals("Cone") || geometryNode->getTypeName().equals("Cylinder")) ) {
        report(geometryNode, geometryNode->getTypeName() +
            " takes its texture with VITRAL's texture coordinates, which differ from VRML's");
    }

    SimpleBody *body = new SimpleBody();
    if ( shared ) {
        body->setGeometryReference(geometry);
    } else {
        body->setGeometry(geometry);
    }
    Matrix4x4d forward = placement.multiply(local);
    // A zero scale in VRML is legal, and makes the shape vanish
    if ( !forward.isInvertible() ||
         body->setAffinePlacement(forward, affineInverse(forward)) != AffinePlacementStatus::Valid ) {
        report(shape, java::String("the Shape has a singular placement and is left out"));
        delete body;
        return;
    }
    body->setName(shape->hasDefName() ? shape->getDefName() : geometryNode->getDefName());
    bool unlit = geometryNode->getTypeName().equals("IndexedLineSet") || geometryNode->getTypeName().equals("PointSet");
    body->setMaterial(new SimpleMaterial(importMaterial(shape, texture != nullptr, unlit)));
    if ( texture != nullptr ) {
        body->setTextureReference(texture);
    }
    scene->addBody(body);
}

Matrix4x4d
WrlSceneImporter::affineInverse(const Matrix4x4d &forward)
{
    Matrix4x4d inverse = forward.inverse();
    double values[4][4];
    for ( int row = 0; row < 4; row++ ) {
        for ( int column = 0; column < 4; column++ ) {
            values[row][column] = row < 3 ? inverse.get(row, column) : (column < 3 ? 0.0 : 1.0);
        }
    }
    return Matrix4x4d(values);
}

/**
The geometry of a geometry node, once per node; `local` takes it from the
VITRAL primitive to the VRML one (axis and texture conventions)
*/
Geometry *
WrlSceneImporter::importGeometry(const WrlNode *node, Matrix4x4d *local)
{
    const java::String &type = node->getTypeName();
    Geometry *const *known = geometries.get(node);
    Geometry *geometry = known == nullptr ? nullptr : *known;
    if ( type.equals("Sphere") ) {
        // VITRAL's poles are on Z and VRML's on Y; VITRAL's meridians start at +X and VRML's at -Z,
        // which is a quarter turn about the poles
        *local = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1)));
        if ( geometry == nullptr ) {
            geometry = new Sphere(numberOf(node, "radius"));
        }
    } else if ( type.equals("Box") ) {
        *local = Matrix4x4d();
        if ( geometry == nullptr ) {
            geometry = new Box(vectorOf(node, "size"));
        }
    } else if ( type.equals("Cylinder") || type.equals("Cone") ) {
        bool cylinder = type.equals("Cylinder");
        double height = numberOf(node, "height");
        // VITRAL's Cone stands on z = 0 along +Z; VRML's is centred on the origin along +Y
        *local = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().translation(0, 0, -height / 2.0));
        if ( geometry == nullptr ) {
            double bottom = numberOf(node, cylinder ? "radius" : "bottomRadius");
            // VRML's bottom is at -h/2, which the placement takes to VITRAL's z = 0; a cone has no top
            geometry = new Cone(bottom, cylinder ? bottom : 0.0, height, node->getValue("side").getBoolean(),
                node->getValue("bottom").getBoolean(), cylinder && node->getValue("top").getBoolean());
        }
    } else if ( type.equals("IndexedFaceSet") || type.equals("ElevationGrid") || type.equals("Extrusion") ||
                type.equals("IndexedLineSet") || type.equals("PointSet") ) {
        *local = Matrix4x4d();
        if ( known == nullptr ) {
            java::ArrayList<java::String> losses;
            if ( type.equals("IndexedFaceSet") ) {
                geometry = _WrlGeometryNodeImporter::importFaceSet(node, &losses);
            } else if ( type.equals("ElevationGrid") ) {
                geometry = _WrlGeometryNodeImporter::importElevationGrid(node, &losses);
            } else if ( type.equals("IndexedLineSet") ) {
                geometry = _WrlGeometryNodeImporter::importLineSet(node, &losses);
            } else if ( type.equals("PointSet") ) {
                geometry = _WrlGeometryNodeImporter::importPointSet(node, &losses);
            } else {
                geometry = _WrlGeometryNodeImporter::importExtrusion(node, &losses);
            }
            for ( long i = 0; i < losses.size(); i++ ) {
                report(node, losses.get(i));
            }
            if ( geometry == nullptr ) {
                geometries.put(node, nullptr);
                return nullptr;
            }
        }
    } else {
        if ( known == nullptr ) {
            report(node, type + " is not imported yet");
            geometries.put(node, nullptr);
        }
        return nullptr;
    }
    geometries.put(node, geometry);
    return geometry;
}

/**
Material of a Shape (6.27, 4.14): lit when it has a Material, else unlit white or textured. Lines and points
(`unlit`) are never lit: they take only the emissiveColor of their Material (4.14.2)
*/
SimpleMaterial
WrlSceneImporter::importMaterial(const WrlNode *shape, bool textured, bool unlit)
{
    const WrlNode *appearance = nodeOf(shape, "appearance");
    const WrlNode *material = appearance == nullptr ? nullptr : nodeOf(appearance, "material");
    if ( material == nullptr ) {
        if ( textured ) {
            report(shape, java::String("an unlit texture is imported as a lit diffuse one"));
            return SimpleMaterial();
        }
        ColorRgb black(0, 0, 0);
        return SimpleMaterial().withAmbient(black).withDiffuse(black).withSpecular(black)
            .withEmission(ColorRgb(1, 1, 1));
    }
    double transparency = numberOf(material, "transparency");
    if ( unlit ) {
        ColorRgb black(0, 0, 0);
        return SimpleMaterial().withName(material->getDefName()).withAmbient(black).withDiffuse(black)
            .withSpecular(black).withEmission(colorOf(material, "emissiveColor", 1.0))
            .withOpacity(1.0 - transparency);
    }
    return SimpleMaterial()
        .withName(material->getDefName())
        .withAmbient(colorOf(material, "diffuseColor", numberOf(material, "ambientIntensity")))
        .withDiffuse(colorOf(material, "diffuseColor", 1.0))
        .withSpecular(colorOf(material, "specularColor", 1.0))
        .withEmission(colorOf(material, "emissiveColor", 1.0))
        .withPhongExponent(numberOf(material, "shininess") * 128.0)
        .withOpacity(1.0 - transparency);
}

/**
The texture of a Shape, once per texture node and owned by the scene;
nullptr if none can be had. `images` also marks the TextureTransforms
already reported
*/
Image *
WrlSceneImporter::importTexture(const WrlNode *shape)
{
    const WrlNode *appearance = nodeOf(shape, "appearance");
    if ( appearance == nullptr ) {
        return nullptr;
    }
    const WrlNode *texture = nodeOf(appearance, "texture");
    const WrlNode *transform = nodeOf(appearance, "textureTransform");
    if ( transform != nullptr && !images.containsKey(transform) ) {
        images.put(transform, nullptr);
        report(transform, java::String("TextureTransform is not applied"));
    }
    if ( texture == nullptr ) {
        return nullptr;
    }
    Image *const *known = images.get(texture);
    if ( known != nullptr ) {
        return *known;
    }
    images.put(texture, nullptr);
    if ( !texture->getValue("repeatS").getBoolean() || !texture->getValue("repeatT").getBoolean() ) {
        report(texture, java::String("texture clamping (repeatS or repeatT FALSE) is not applied"));
    }
    if ( texture->getTypeName().equals("ImageTexture") ) {
        Image *image = readImage(texture->getValue("url"));
        if ( image == nullptr ) {
            report(texture, java::String("the image of ImageTexture can not be read") +
                (provider == nullptr ? java::String(": there is no resource provider") : java::String()));
            return nullptr;
        }
        // As decoded: VITRAL images have their top row first, and the
        // shaders sample row 0 at v = 1, the top of a VRML texture
        scene->addImage(image);
        images.put(texture, image);
        return image;
    }
    if ( !texture->getTypeName().equals("PixelTexture") ) {
        report(texture, texture->getTypeName() + " is not decoded");
        return nullptr;
    }

    // SFImage (5.5): width, height, components, then pixels from the lower
    // left corner, row by row; VITRAL images have their top row first
    WrlFieldValue value = texture->getValue("image");
    int width = static_cast<int>(value.getNumber(0));
    int height = static_cast<int>(value.getNumber(1));
    int components = static_cast<int>(value.getNumber(2));
    if ( width <= 0 || height <= 0 || components <= 0 ) {
        return nullptr;
    }
    bool alpha = components == 2 || components == 4;
    RGBImageUncompressed *rgb = alpha ? nullptr : new RGBImageUncompressed();
    RGBAImageUncompressed *rgba = alpha ? new RGBAImageUncompressed() : nullptr;
    Image *image = alpha ? static_cast<Image *>(rgba) : static_cast<Image *>(rgb);
    image->init(width, height);
    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            unsigned long pixel = static_cast<unsigned long>(value.getNumber(3 + y * width + x));
            int r, g, b, a = 255;
            if ( components <= 2 ) {
                r = g = b = static_cast<int>((components == 1 ? pixel : pixel >> 8) & 0xFF);
                if ( components == 2 ) {
                    a = static_cast<int>(pixel & 0xFF);
                }
            } else {
                int shift = components == 4 ? 8 : 0;
                r = static_cast<int>((pixel >> (16 + shift)) & 0xFF);
                g = static_cast<int>((pixel >> (8 + shift)) & 0xFF);
                b = static_cast<int>((pixel >> shift) & 0xFF);
                if ( components == 4 ) {
                    a = static_cast<int>(pixel & 0xFF);
                }
            }
            int row = height - 1 - y;
            if ( alpha ) {
                rgba->putPixel(x, row, static_cast<char>(r), static_cast<char>(g), static_cast<char>(b),
                    static_cast<char>(a));
            } else {
                rgb->putPixel(x, row, static_cast<char>(r), static_cast<char>(g), static_cast<char>(b));
            }
        }
    }
    scene->addImage(image);
    images.put(texture, image);
    return image;
}

/// The first image that the provider gives for the URLs, as decoded; nullptr when none
Image *
WrlSceneImporter::readImage(const WrlFieldValue &urls)
{
    if ( provider == nullptr ) {
        return nullptr;
    }
    for ( int i = 0; i < urls.getStringCount(); i++ ) {
        Image *image = provider->readImage(WrlResourceProvider::resolve(urls.getString(i), baseUrl));
        if ( image != nullptr && image->getXSize() > 0 && image->getYSize() > 0 ) {
            return image;
        }
        delete image;
    }
    return nullptr;
}

RGBAImageUncompressed *
WrlSceneImporter::withAlpha(Image *image)
{
    RGBAImageUncompressed *rgba = dynamic_cast<RGBAImageUncompressed *>(image);
    if ( rgba != nullptr ) {
        return rgba;
    }
    rgba = new RGBAImageUncompressed();
    rgba->init(image->getXSize(), image->getYSize());
    RGBPixel pixel;
    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            image->getPixelRgb(x, y, &pixel);
            rgba->putPixel(x, y, pixel.r, pixel.g, pixel.b, static_cast<char>(255));
        }
    }
    delete image;
    return rgba;
}

/**
The six panorama images of a Background (6.5) as a cube map, or nullptr
(reported) when it has none or not all of them can be had. With VRML's Y up
turned to VITRAL's Z up, the VRML faces fall on the VITRAL faces of the same
name: front (-Z) on front (+Y), top (+Y) on up (+Z), and so on
*/
Background *
WrlSceneImporter::importPanorama(const WrlNode *node)
{
    // In the order of the CubemapBackground constructor: front, right, back, left, down, up
    const char *const urls[] = { "frontUrl", "rightUrl", "backUrl", "leftUrl", "bottomUrl", "topUrl" };
    int given = 0;
    for ( int i = 0; i < 6; i++ ) {
        given += node->getValue(urls[i]).getStringCount() > 0 ? 1 : 0;
    }
    if ( given == 0 ) {
        return nullptr;
    }
    if ( given < 6 ) {
        report(node, java::String("a Background panorama with fewer than six images is left out"));
        return nullptr;
    }
    RGBAImageUncompressed *faces[6];
    for ( int i = 0; i < 6; i++ ) {
        Image *image = readImage(node->getValue(urls[i]));
        if ( image == nullptr ) {
            for ( int j = 0; j < i; j++ ) {
                delete faces[j];
            }
            report(node, java::String("the Background panorama is left out: its ") + urls[i] +
                " image can not be read" +
                (provider == nullptr ? java::String(" (there is no resource provider)") : java::String()));
            return nullptr;
        }
        faces[i] = withAlpha(image);
    }
    for ( int i = 0; i < 6; i++ ) {
        scene->addImage(faces[i]);
    }
    // The camera is only kept by the cube map; getActiveCamera does not check for an empty list
    Camera *camera = scene->getCameras().isEmpty() ? nullptr : scene->getActiveCamera();
    return new CubemapBackground(camera, faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
}

//= Lights, viewpoints, background ============================================

void
WrlSceneImporter::importLight(const WrlNode *node, const Matrix4x4d &placement, bool topLevel)
{
    if ( !node->getValue("on").getBoolean() ) {
        return;
    }
    ColorRgb emission = colorOf(node, "color", numberOf(node, "intensity"));
    if ( numberOf(node, "ambientIntensity") > 0.0 ) {
        report(node, java::String("the ambientIntensity of a light is left out"));
    }
    Light *light = nullptr;
    const java::String &type = node->getTypeName();
    if ( type.equals("DirectionalLight") ) {
        if ( !topLevel ) {
            report(node, java::String("DirectionalLight lights the whole scene, not only its siblings"));
        }
        Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(node, "direction")).normalized();
        light = new DirectionalLight(direction, emission);
    } else {
        Vector3Dd attenuation = vectorOf(node, "attenuation");
        if ( attenuation.x() != 1.0 || attenuation.y() != 0.0 || attenuation.z() != 0.0 ) {
            report(node, java::String("the attenuation of a light is left out"));
        }
        Vector3Dd position = placement.multiply(vectorOf(node, "location"));
        if ( type.equals("PointLight") ) {
            light = new PointLight(position, emission);
        } else {
            // Full light inside beamWidth, none outside cutOffAngle; VITRAL blends the two with a smooth step
            Vector3Dd direction = placement.withoutTranslation().multiply(vectorOf(node, "direction"));
            double cutOff = numberOf(node, "cutOffAngle");
            double beam = numberOf(node, "beamWidth");
            light = new SpotLight(position, position.add(direction), emission, 0.0,
                std::cos(beam < cutOff ? beam : cutOff), std::cos(cutOff));
        }
    }
    light->setName(node->getDefName());
    light->setId(static_cast<int>(scene->getLights().size()));
    scene->addLight(light);
}

void
WrlSceneImporter::importViewpoint(const WrlNode *node, const Matrix4x4d &placement)
{
    WrlFieldValue orientation = node->getValue("orientation");
    Camera *camera = new Camera();
    WrlCameraMapping::applyViewpoint(vectorOf(node, "position"),
        Vector3Dd(orientation.getNumber(0), orientation.getNumber(1), orientation.getNumber(2)),
        orientation.getNumber(3), numberOf(node, "fieldOfView"), placement, camera);
    WrlFieldValue description = node->getValue("description");
    camera->setName(node->hasDefName() ? node->getDefName() :
        (description.getStringCount() > 0 ? description.getString(0) : java::String()));
    scene->addCamera(camera);
}

/// The first Background is bound (4.6.10); VITRAL takes only one color
void
WrlSceneImporter::importBackground(const WrlNode *node)
{
    if ( backgroundFound ) {
        return;
    }
    backgroundFound = true;
    WrlFieldValue sky = node->getValue("skyColor");
    if ( sky.getNumberCount() > 3 || node->getValue("groundColor").getNumberCount() > 0 ) {
        report(node, java::String("the sky and ground gradients of Background give only the first sky color"));
    }
    Background *background = importPanorama(node);
    if ( background == nullptr ) {
        SimpleBackground *color = new SimpleBackground();
        color->setColor(sky.getNumber(0), sky.getNumber(1), sky.getNumber(2));
        background = color;
    }
    scene->addBackground(background);
    scene->setActiveBackgroundIndex(static_cast<int>(scene->getBackgrounds().size()) - 1);
}
