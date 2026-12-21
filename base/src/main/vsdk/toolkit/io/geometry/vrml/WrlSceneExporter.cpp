#include <cmath>
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlStatement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBPixel.h"

const double WrlSceneExporter::PROPORTION_TOLERANCE = 1e-12;

/// The keywords of Annex A.2, which an identifier cannot be
const char *const WrlSceneExporter::KEYWORDS[] = {
    "DEF", "EXTERNPROTO", "FALSE", "IS", "NULL", "PROTO", "ROUTE", "TO", "TRUE", "USE",
    "eventIn", "eventOut", "exposedField", "field", nullptr
};

WrlSceneExporter::WrlSceneExporter(const WrlExportConfiguration &inConfiguration,
    java::ArrayList<WrlDiagnostic> *inDiagnostics):
    configuration(inConfiguration),
    diagnostics(inDiagnostics),
    nodes(),
    statements(),
    geometryExporter(inConfiguration.isOmittingDefaults(), &nodes),
    geometryNodes(),
    geometryLocals(),
    materialNodes(),
    textureNodes()
{
}

WrlDocument *
WrlSceneExporter::exportScene(
    const SimpleScene &scene,
    const WrlExportConfiguration &configuration,
    java::ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlSceneExporter exporter(configuration, diagnostics);
    exporter.exportWorldInfo();
    exporter.exportNavigationInfo();
    // The active elements of the scene, if their indexes are in range
    const java::ArrayList<Background *> &backgrounds = scene.getBackgrounds();
    int background = scene.getActiveBackgroundIndex();
    if ( background >= 0 && background < backgrounds.size() ) {
        exporter.exportBackground(backgrounds.get(background));
    }

    // The first Viewpoint is the bound one (4.6.10)
    const java::ArrayList<Camera *> &cameras = scene.getCameras();
    int camera = scene.getActiveCameraIndex();
    Camera *active = camera >= 0 && camera < cameras.size() ? cameras.get(camera) : nullptr;
    if ( active != nullptr ) {
        exporter.exportViewpoint(active);
    }
    for ( long i = 0; i < cameras.size(); i++ ) {
        if ( cameras.get(i) != active ) {
            exporter.exportViewpoint(cameras.get(i));
        }
    }
    for ( long i = 0; i < scene.getLights().size(); i++ ) {
        exporter.exportLight(scene.getLights().get(i));
    }
    for ( long i = 0; i < scene.getSimpleBodies().size(); i++ ) {
        exporter.exportBody(scene.getSimpleBodies().get(i));
    }
    return new WrlDocument(java::String(), exporter.statements, exporter.nodes,
        java::ArrayList<WrlPrototype *>(), java::ArrayList<WrlRoute *>());
}

Matrix4x4d
WrlSceneExporter::getZUpToYUp()
{
    double values[4][4] = {
        { 1, 0, 0, 0 },
        { 0, 0, 1, 0 },
        { 0, -1, 0, 0 },
        { 0, 0, 0, 1 }
    };
    return Matrix4x4d(values);
}

Matrix4x4d
WrlSceneExporter::getToFile() const
{
    return configuration.isZUpToYUp() ? getZUpToYUp() : Matrix4x4d();
}

void
WrlSceneExporter::report(const java::String &message)
{
    if ( diagnostics != nullptr ) {
        diagnostics->add(WrlDiagnostic(WRL_WARNING, 0, message));
    }
}

void
WrlSceneExporter::addRoot(const WrlNode *node)
{
    if ( node != nullptr ) {
        statements.add(WrlStatement::ofNode(node));
    }
}

//= Names =====================================================================

/// IdRestChars of Annex A.3: any character but 0x00-0x20 " # ' , . [ \ ] { } and 0x7f
bool
WrlSceneExporter::isIdCharacter(char c)
{
    unsigned char byte = static_cast<unsigned char>(c);
    if ( byte <= 0x20 || byte == 0x7f ) {
        return false;
    }
    switch ( c ) {
      case '"': case '#': case '\'': case ',': case '.':
      case '[': case '\\': case ']': case '{': case '}':
        return false;
      default:
        return true;
    }
}

java::String
WrlSceneExporter::identifierOf(const java::String &name)
{
    if ( name.isEmpty() ) {
        return name;
    }
    java::StringBuilder text;
    char first = name.charAt(0);
    if ( (first >= '0' && first <= '9') || first == '+' || first == '-' ) {
        text.append('_');
    }
    for ( int i = 0; i < name.length(); i++ ) {
        char c = name.charAt(i);
        text.append(isIdCharacter(c) ? c : '_');
    }
    java::String identifier = text.toString();
    for ( int i = 0; KEYWORDS[i] != nullptr; i++ ) {
        if ( identifier.equals(KEYWORDS[i]) ) {
            return identifier + "_";
        }
    }
    return identifier;
}

//= Bindable nodes ============================================================

void
WrlSceneExporter::exportWorldInfo()
{
    if ( configuration.getTitle().isEmpty() && configuration.getInfo().size() == 0 ) {
        return;
    }
    _WrlNodeBuilder builder("WorldInfo", configuration.isOmittingDefaults());
    builder.addStrings("info", configuration.getInfo());
    builder.addString("title", configuration.getTitle());
    addRoot(builder.build(&nodes));
}

void
WrlSceneExporter::exportNavigationInfo()
{
    if ( configuration.getNavigationTypes().size() == 0 ) {
        return;
    }
    _WrlNodeBuilder builder("NavigationInfo", configuration.isOmittingDefaults());
    builder.addBoolean("headlight", configuration.isHeadlight());
    builder.addStrings("type", configuration.getNavigationTypes());
    addRoot(builder.build(&nodes));
}

void
WrlSceneExporter::exportBackground(Background *background)
{
    if ( background == nullptr ) {
        return;
    }
    SimpleBackground *simple = dynamic_cast<SimpleBackground *>(background);
    if ( simple == nullptr ) {
        report(java::String("only a SimpleBackground is written: the active background is left out"));
        return;
    }
    ColorRgb color = simple->colorInDireccion(Vector3Dd(0, 0, 1));
    _WrlNodeBuilder builder("Background", configuration.isOmittingDefaults());
    builder.addVector("skyColor", Vector3Dd(color.r(), color.g(), color.b()));
    addRoot(builder.build(&nodes));
}

void
WrlSceneExporter::exportViewpoint(const Camera *camera)
{
    if ( camera->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL ) {
        report(java::String("VRML 97 has no orthographic Viewpoint: camera ") + camera->getName() +
            " is written as a perspective one");
    }
    Vector3Dd position;
    Vector3Dd axis;
    double angle;
    double fieldOfView;
    WrlCameraMapping::computeViewpoint(*camera, getToFile(), &position, &axis, &angle, &fieldOfView);
    _WrlNodeBuilder builder("Viewpoint", configuration.isOmittingDefaults());
    builder.addString("description", camera->getName());
    builder.addNumber("fieldOfView", fieldOfView);
    builder.addRotation("orientation", axis, angle);
    builder.addVector("position", position);
    addRoot(builder.build(&nodes));
}

//= Lights ====================================================================

/// A VRML light has a color and an intensity (6.33): the intensity is the largest component of the emission
void
WrlSceneExporter::splitEmission(const ColorRgb &emission, ColorRgb *color, double *intensity)
{
    double largest = std::fmax(emission.r(), std::fmax(emission.g(), emission.b()));
    if ( largest > 0.0 ) {
        *color = ColorRgb(emission.r() / largest, emission.g() / largest, emission.b() / largest);
        *intensity = largest;
    } else {
        *color = ColorRgb(1, 1, 1);
        *intensity = 0.0;
    }
}

void
WrlSceneExporter::exportLight(const Light *light)
{
    const DirectionalLight *directional = dynamic_cast<const DirectionalLight *>(light);
    const PointLight *point = dynamic_cast<const PointLight *>(light);
    const SpotLight *spot = dynamic_cast<const SpotLight *>(light);
    if ( directional == nullptr && point == nullptr && spot == nullptr ) {
        report(java::String("light ") + light->getName() + " has no VRML node and is left out");
        return;
    }
    ColorRgb color;
    double intensity;
    splitEmission(light->getEmission(), &color, &intensity);
    if ( intensity > 1.0 ) {
        report(java::String("light ") + light->getName() + " has an intensity above 1, outside the VRML range");
    }
    Matrix4x4d toFile = getToFile();
    _WrlNodeBuilder builder(directional != nullptr ? "DirectionalLight" : (point != nullptr ? "PointLight" :
        "SpotLight"), configuration.isOmittingDefaults());
    builder.setDefName(identifierOf(light->getName()));
    builder.addVector("color", Vector3Dd(color.r(), color.g(), color.b()));
    builder.addNumber("intensity", intensity);
    if ( directional != nullptr ) {
        // A DirectionalLight keeps its direction as its position
        builder.addVector("direction", toFile.withoutTranslation().multiply(light->getPosition()));
    } else {
        builder.addVector("location", toFile.multiply(light->getPosition()));
    }
    if ( spot != nullptr ) {
        // As WrlSceneImporter: the radius is the cosine of the beam width, the falloff the one of the cut off angle
        if ( spot->getCoefficient() != 0.0 ) {
            report(java::String("the exponent of SpotLight ") + light->getName() + " is left out");
        }
        double radius = std::fmax(-1.0, std::fmin(1.0, spot->getRadius()));
        double falloff = std::fmax(-1.0, std::fmin(1.0, spot->getFalloff()));
        builder.addNumber("beamWidth", std::acos(radius));
        builder.addNumber("cutOffAngle", std::acos(falloff));
        builder.addVector("direction",
            toFile.withoutTranslation().multiply(spot->getPointsAt().subtract(spot->getPosition())));
    }
    addRoot(builder.build(&nodes));
}

//= Bodies ====================================================================

void
WrlSceneExporter::exportBody(SimpleBody *body)
{
    Geometry *geometry = body->getGeometry();
    java::String name = body->getName();
    if ( geometry == nullptr ) {
        report(java::String("body ") + name + " has no geometry and is left out");
        return;
    }
    Matrix4x4d forward;
    Matrix4x4d inverse;
    if ( body->queryAffinePlacement(forward, inverse) != AffinePlacementStatus::Valid ) {
        report(java::String("body ") + name + " has no valid placement and is left out");
        return;
    }
    Matrix4x4d placement = getToFile().multiply(forward);

    const WrlNode *const *known = geometryNodes.get(geometry);
    const WrlNode *geometryNode = known == nullptr ? nullptr : *known;
    Matrix4x4d local;
    if ( known == nullptr ) {
        java::ArrayList<java::String> losses;
        geometryNode = geometryExporter.exportGeometry(geometry, &local, &losses);
        for ( long i = 0; i < losses.size(); i++ ) {
            report(java::String("body ") + name + ": " + losses.get(i));
        }
        geometryNodes.put(geometry, geometryNode);
        geometryLocals.put(geometry, local);
    } else {
        local = *geometryLocals.get(geometry);
    }
    if ( geometryNode == nullptr ) {
        return;
    }

    // The Shape is placed by the body placement after the inverse of the convention map of its node
    WrlTransformDecomposition transform(placement.multiply(local.inverse()));
    if ( !transform.isWritable() ) {
        report(java::String("body ") + name + " has a placement with a reflection, which a Transform cannot " +
            "give: its geometry is written already placed");
        geometryNode = geometryExporter.exportPlaced(geometry, placement);
        if ( geometryNode == nullptr ) {
            return;
        }
    }

    bool linesOrPoints = dynamic_cast<PolylineSet *>(geometry) != nullptr ||
        dynamic_cast<PointCloud *>(geometry) != nullptr;
    _WrlNodeBuilder shape("Shape", configuration.isOmittingDefaults());
    shape.setDefName(identifierOf(name));
    shape.addNode("appearance", appearanceOf(body, linesOrPoints));
    shape.addNode("geometry", geometryNode);
    const WrlNode *shapeNode = shape.build(&nodes);
    if ( !transform.isWritable() ) {
        addRoot(shapeNode);
        return;
    }
    java::ArrayList<const WrlNode *> children;
    children.add(shapeNode);
    _WrlNodeBuilder builder("Transform", configuration.isOmittingDefaults());
    builder.addNodes("children", children);
    builder.addRotation("rotation", transform.getRotationAxis(), transform.getRotationAngle());
    builder.addVector("scale", transform.getScale());
    builder.addRotation("scaleOrientation", transform.getScaleOrientationAxis(),
        transform.getScaleOrientationAngle());
    builder.addVector("translation", transform.getTranslation());
    addRoot(builder.build(&nodes));
}

const WrlNode *
WrlSceneExporter::appearanceOf(SimpleBody *body, bool linesOrPoints)
{
    const WrlNode *material = materialOf(body->getMaterial(), linesOrPoints);
    const WrlNode *texture = body->getTexture() == nullptr ? nullptr : textureOf(body->getTexture());
    if ( material == nullptr && texture == nullptr ) {
        return nullptr;
    }
    _WrlNodeBuilder builder("Appearance", configuration.isOmittingDefaults());
    builder.addNode("material", material);
    builder.addNode("texture", texture);
    return builder.build(&nodes);
}

/**
The inverse of `WrlSceneImporter::importMaterial`. The material that a
Shape without Material gives (unlit white: black but for its emission)
is written as no Material. Lines and points take only the emission.
*/
const WrlNode *
WrlSceneExporter::materialOf(const SimpleMaterial *material, bool linesOrPoints)
{
    if ( material == nullptr ) {
        return nullptr;
    }
    const WrlNode *const *known = materialNodes.get(material);
    if ( known != nullptr ) {
        return *known;
    }
    ColorRgb ambient = material->getAmbient();
    ColorRgb diffuse = material->getDiffuse();
    ColorRgb specular = material->getSpecular();
    ColorRgb emission = material->getEmission();
    java::String name = material->getName();
    bool black = ambient.r() == 0.0 && ambient.g() == 0.0 && ambient.b() == 0.0 &&
        diffuse.r() == 0.0 && diffuse.g() == 0.0 && diffuse.b() == 0.0 &&
        specular.r() == 0.0 && specular.g() == 0.0 && specular.b() == 0.0;
    if ( black && emission.r() == 1.0 && emission.g() == 1.0 && emission.b() == 1.0 &&
         material->getOpacity() == 1.0 ) {
        materialNodes.put(material, nullptr);
        return nullptr;
    }

    _WrlNodeBuilder builder("Material", configuration.isOmittingDefaults());
    builder.setDefName(identifierOf(name));
    builder.addVector("emissiveColor", Vector3Dd(emission.r(), emission.g(), emission.b()));
    builder.addNumber("transparency", 1.0 - material->getOpacity());
    if ( !linesOrPoints ) {
        // ambient = ambientIntensity x diffuseColor (4.14.4)
        double diffuseSum = diffuse.r() + diffuse.g() + diffuse.b();
        double ratio = diffuseSum > 0.0 ? (ambient.r() + ambient.g() + ambient.b()) / diffuseSum : 0.0;
        double tolerance = PROPORTION_TOLERANCE * std::fmax(1.0, diffuseSum);
        if ( std::fabs(ambient.r() - ratio * diffuse.r()) > tolerance ||
             std::fabs(ambient.g() - ratio * diffuse.g()) > tolerance ||
             std::fabs(ambient.b() - ratio * diffuse.b()) > tolerance ) {
            report(java::String("material ") + name + ": the ambient color is not a multiple of the diffuse "
                "color, so ambientIntensity is their mean ratio");
        }
        if ( ratio > 1.0 ) {
            report(java::String("material ") + name + ": ambientIntensity above 1 is written as 1");
            ratio = 1.0;
        }
        double shininess = material->getPhongExponent() / 128.0;
        if ( shininess > 1.0 ) {
            report(java::String("material ") + name + ": a Phong exponent above 128 is written as 128");
            shininess = 1.0;
        }
        builder.addNumber("ambientIntensity", ratio);
        builder.addVector("diffuseColor", Vector3Dd(diffuse.r(), diffuse.g(), diffuse.b()));
        builder.addNumber("shininess", shininess);
        builder.addVector("specularColor", Vector3Dd(specular.r(), specular.g(), specular.b()));
        ColorRgb transmittance = material->getTransmittance();
        if ( material->getReflectionCoefficient() != 0.0 || material->getRefractionCoefficient() != 0.0 ||
             transmittance.r() != 0.0 || transmittance.g() != 0.0 || transmittance.b() != 0.0 ) {
            report(java::String("material ") + name + ": reflection, refraction and transmittance are left out");
        }
    }
    const WrlNode *node = builder.build(&nodes);
    materialNodes.put(material, node);
    return node;
}

/// A PixelTexture (6.33, 5.5): its rows from the bottom one (the last row of a VITRAL image), as `WrlSceneImporter::importTexture` reads them
const WrlNode *
WrlSceneExporter::textureOf(Image *image)
{
    const WrlNode *const *known = textureNodes.get(image);
    if ( known != nullptr ) {
        return *known;
    }
    RGBAImageUncompressed *rgba = dynamic_cast<RGBAImageUncompressed *>(image);
    int width = image->getXSize();
    int height = image->getYSize();
    java::ArrayList<double> values;
    values.add(width);
    values.add(height);
    values.add(rgba != nullptr ? 4 : 3);
    for ( int y = height - 1; y >= 0; y-- ) {
        for ( int x = 0; x < width; x++ ) {
            double r, g, b, a = 0;
            if ( rgba != nullptr ) {
                RGBAPixel pixel;
                rgba->getPixelRgba(x, y, &pixel);
                r = static_cast<unsigned char>(pixel.r);
                g = static_cast<unsigned char>(pixel.g);
                b = static_cast<unsigned char>(pixel.b);
                a = static_cast<unsigned char>(pixel.a);
                values.add(((r * 256.0 + g) * 256.0 + b) * 256.0 + a);
            } else {
                RGBPixel pixel;
                image->getPixelRgb(x, y, &pixel);
                r = static_cast<unsigned char>(pixel.r);
                g = static_cast<unsigned char>(pixel.g);
                b = static_cast<unsigned char>(pixel.b);
                values.add((r * 256.0 + g) * 256.0 + b);
            }
        }
    }
    _WrlNodeBuilder builder("PixelTexture", configuration.isOmittingDefaults());
    builder.addValue("image", WrlFieldValue::ofNumbers(WRL_SFIMAGE, values));
    const WrlNode *node = builder.build(&nodes);
    textureNodes.put(image, node);
    return node;
}
