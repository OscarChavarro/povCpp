#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"

constexpr double DoomMapThingPainter::LIFT;
constexpr double DoomMapThingPainter::LIGHT_DISTANCE;

DoomMapThingPainter::DoomMapThingPainter(double inSize)
    : size(inSize), quality(createQuality())
{
    for ( int i = 0; i < DoomMapThingShapeUtil::COUNT; i++ ) {
        solids[i] = nullptr;
    }
}

DoomMapThingPainter::~DoomMapThingPainter()
{
    for ( int i = 0; i < DoomMapThingShapeUtil::COUNT; i++ ) {
        delete solids[i];
    }
}

double DoomMapThingPainter::getSize() const
{
    return size;
}

double DoomMapThingPainter::getThickness() const
{
    return size / 6.0;
}

PolyhedralBoundedSolid* DoomMapThingPainter::getSolid(DoomMapThingShape shape)
{
    const int index = static_cast<int>(shape);
    if ( solids[index] == nullptr ) {
        solids[index] = createSolid(createOutline(shape, size), getThickness());
    }
    return solids[index];
}

PolyhedralBoundedSolid* DoomMapThingPainter::getSolid(DoomMapThingCategory category)
{
    return getSolid(getShape(category));
}

const RendererConfiguration& DoomMapThingPainter::getQuality() const
{
    return quality;
}

RendererConfiguration DoomMapThingPainter::createQuality()
{
    RendererConfiguration blockQuality;

    blockQuality.setShadingType(RendererConfiguration::SHADING_TYPE_FLAT);
    blockQuality.setSurfaces(true);
    blockQuality.setWires(false);
    blockQuality.setTexture(false);
    return blockQuality;
}

DoomMapThingShape DoomMapThingPainter::getShape(DoomMapThingCategory category)
{
    switch ( category ) {
      case DoomMapThingCategory::PLAYER_START:
      case DoomMapThingCategory::DEATHMATCH_START:
      case DoomMapThingCategory::MONSTER:
        return DoomMapThingShape::ARROW;
      case DoomMapThingCategory::TELEPORT_DESTINATION:
        return DoomMapThingShape::STAR;
      case DoomMapThingCategory::HEALTH:
      case DoomMapThingCategory::POWER_UP:
        return DoomMapThingShape::CROSS;
      case DoomMapThingCategory::ARMOR:
      case DoomMapThingCategory::KEY:
        return DoomMapThingShape::DIAMOND;
      case DoomMapThingCategory::WEAPON:
      case DoomMapThingCategory::AMMUNITION:
        return DoomMapThingShape::SQUARE;
      case DoomMapThingCategory::OBSTACLE:
      case DoomMapThingCategory::DECORATION:
        return DoomMapThingShape::OCTAGON;
      default:
        return DoomMapThingShape::TRIANGLE;
    }
}

ColorRgb DoomMapThingPainter::getColor(DoomMapThingCategory category)
{
    switch ( category ) {
      case DoomMapThingCategory::PLAYER_START:
        return ColorRgb(1.0, 0.85, 0.0);
      case DoomMapThingCategory::DEATHMATCH_START:
        return ColorRgb(1.0, 0.5, 0.0);
      case DoomMapThingCategory::MONSTER:
        return ColorRgb(0.9, 0.05, 0.05);
      case DoomMapThingCategory::TELEPORT_DESTINATION:
        return ColorRgb(0.0, 0.85, 1.0);
      case DoomMapThingCategory::HEALTH:
        return ColorRgb(0.1, 0.85, 0.2);
      case DoomMapThingCategory::POWER_UP:
        return ColorRgb(0.85, 0.2, 0.9);
      case DoomMapThingCategory::ARMOR:
        return ColorRgb(0.2, 0.4, 1.0);
      case DoomMapThingCategory::KEY:
        return ColorRgb(1.0, 1.0, 1.0);
      case DoomMapThingCategory::WEAPON:
        return ColorRgb(0.7, 0.7, 0.75);
      case DoomMapThingCategory::AMMUNITION:
        return ColorRgb(0.6, 0.4, 0.2);
      case DoomMapThingCategory::OBSTACLE:
        return ColorRgb(0.55, 0.55, 0.55);
      case DoomMapThingCategory::DECORATION:
        return ColorRgb(0.3, 0.2, 0.15);
      case DoomMapThingCategory::GAME_CONTROL:
        return ColorRgb(0.55, 0.3, 1.0);
      default:
        return ColorRgb(0.9, 0.9, 0.9);
    }
}

SimpleMaterial DoomMapThingPainter::getMaterial(DoomMapThingCategory category)
{
    const ColorRgb color = getColor(category);
    const ColorRgb dark = color.multiply(0.45);

    return SimpleMaterial(java::String("doomMapThing") + DoomMapThingCategoryUtil::name(category), dark, color,
        ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
}

java::ArrayList<Vector3Dd> DoomMapThingPainter::createOutline(DoomMapThingShape shape, double size)
{
    const double half = size / 2.0;
    java::ArrayList<Vector3Dd> outline;

    switch ( shape ) {
      case DoomMapThingShape::ARROW: {
        // The shaft is a quarter of the length wide, the head two thirds wide and five twelfths long
        const double shaft = size / 8.0;
        const double head = size / 3.0;
        const double headBase = half - 5.0 * size / 12.0;
        outline.add(Vector3Dd(-half, -shaft, 0.0));
        outline.add(Vector3Dd(headBase, -shaft, 0.0));
        outline.add(Vector3Dd(headBase, -head, 0.0));
        outline.add(Vector3Dd(half, 0.0, 0.0));
        outline.add(Vector3Dd(headBase, head, 0.0));
        outline.add(Vector3Dd(headBase, shaft, 0.0));
        outline.add(Vector3Dd(-half, shaft, 0.0));
        break;
      }
      case DoomMapThingShape::STAR:
        // Two triangles: the inner corners are at the radius over the square root of three
        addPolygon(outline, 12, half, half / java::Math::sqrt(3.0), 0.0);
        break;
      case DoomMapThingShape::CROSS: {
        const double arm = size / 6.0;
        outline.add(Vector3Dd(half, -arm, 0.0));
        outline.add(Vector3Dd(half, arm, 0.0));
        outline.add(Vector3Dd(arm, arm, 0.0));
        outline.add(Vector3Dd(arm, half, 0.0));
        outline.add(Vector3Dd(-arm, half, 0.0));
        outline.add(Vector3Dd(-arm, arm, 0.0));
        outline.add(Vector3Dd(-half, arm, 0.0));
        outline.add(Vector3Dd(-half, -arm, 0.0));
        outline.add(Vector3Dd(-arm, -arm, 0.0));
        outline.add(Vector3Dd(-arm, -half, 0.0));
        outline.add(Vector3Dd(arm, -half, 0.0));
        outline.add(Vector3Dd(arm, -arm, 0.0));
        break;
      }
      case DoomMapThingShape::DIAMOND:
        outline.add(Vector3Dd(half, 0.0, 0.0));
        outline.add(Vector3Dd(0.0, 0.6 * half, 0.0));
        outline.add(Vector3Dd(-half, 0.0, 0.0));
        outline.add(Vector3Dd(0.0, -0.6 * half, 0.0));
        break;
      case DoomMapThingShape::SQUARE:
        addPolygon(outline, 4, half, half, java::Math::PI / 4.0);
        break;
      case DoomMapThingShape::OCTAGON:
        addPolygon(outline, 8, half, half, java::Math::PI / 8.0);
        break;
      default:
        addPolygon(outline, 3, half, half, 0.0);
        break;
    }
    return outline;
}

void DoomMapThingPainter::addPolygon(java::ArrayList<Vector3Dd>& outline, int corners, double outer, double inner,
                                     double first)
{
    for ( int i = 0; i < corners; i++ ) {
        const double angle = first + 2.0 * java::Math::PI * i / corners;
        const double radius = (i % 2 == 0) ? outer : inner;
        outline.add(Vector3Dd(radius * java::Math::cos(angle), radius * java::Math::sin(angle), 0.0));
    }
}

PolyhedralBoundedSolid* DoomMapThingPainter::createSolid(const java::ArrayList<Vector3Dd>& outline,
                                                         double thickness)
{
    return PolyhedralBoundedSolidEulerConstructions::createExtrudedLamina(outline, thickness);
}

Matrix4x4d DoomMapThingPainter::getModelMatrix(double x, double y, double z, double angle)
{
    Matrix4x4d translation;
    Matrix4x4d rotation;

    translation = translation.translation(x, y, z + LIFT);
    rotation = rotation.axisRotation(angle, 0.0, 0.0, 1.0);
    return translation.multiply(rotation);
}

Vector3Dd DoomMapThingPainter::getLightPosition(double x, double y, double z)
{
    return Vector3Dd(x - LIGHT_DISTANCE, y - 2.0 * LIGHT_DISTANCE, z + 4.0 * LIGHT_DISTANCE);
}
