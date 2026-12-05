#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/gizmo/GizmoVertexArrayBuilder.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"

//= Primitive =============================================================

Gizmo3DDrawList::Primitive::Primitive()
    : kind(Kind::TRIANGLES), opacity(1.0), lineWidth(1.0), depthBias(0.0)
{
}

Gizmo3DDrawList::Primitive::Primitive(Kind kind, double opacity,
                                      double lineWidth, double depthBias)
    : kind(kind), opacity(opacity), lineWidth(lineWidth), depthBias(depthBias)
{
}

void Gizmo3DDrawList::Primitive::addVertex(const Vector3Dd& vertex,
                                           const ColorRgb& color)
{
    vertices.add(vertex);
    colors.add(color);
}

Gizmo3DDrawList::Kind Gizmo3DDrawList::Primitive::getKind() const
{
    return kind;
}

int Gizmo3DDrawList::Primitive::getNumberOfVertices() const
{
    return (int)vertices.size();
}

const Vector3Dd& Gizmo3DDrawList::Primitive::getVertex(int i) const
{
    return vertices.get(i);
}

const ColorRgb& Gizmo3DDrawList::Primitive::getColor(int i) const
{
    return colors.get(i);
}

double Gizmo3DDrawList::Primitive::getOpacity() const
{
    return opacity;
}

bool Gizmo3DDrawList::Primitive::isTranslucent() const
{
    return opacity < 1.0;
}

double Gizmo3DDrawList::Primitive::getLineWidth() const
{
    return lineWidth;
}

double Gizmo3DDrawList::Primitive::getPointSize() const
{
    return lineWidth;
}

double Gizmo3DDrawList::Primitive::getDepthBias() const
{
    return depthBias;
}

java::ArrayList<float> Gizmo3DDrawList::Primitive::buildPositions() const
{
    java::ArrayList<float> positions;

    positions.ensureCapacity(vertices.size() * 3);
    for ( long i = 0; i < vertices.size(); i++ ) {
        GizmoVertexArrayBuilder::putVertex(positions, vertices.get(i));
    }
    return positions;
}

java::ArrayList<float> Gizmo3DDrawList::Primitive::buildRgbColors() const
{
    java::ArrayList<float> rgb;

    rgb.ensureCapacity(colors.size() * 3);
    for ( long i = 0; i < colors.size(); i++ ) {
        GizmoVertexArrayBuilder::putRgb(rgb, colors.get(i));
    }
    return rgb;
}

java::ArrayList<float> Gizmo3DDrawList::Primitive::buildRgbaColors() const
{
    java::ArrayList<float> rgba;

    rgba.ensureCapacity(colors.size() * 4);
    for ( long i = 0; i < colors.size(); i++ ) {
        GizmoVertexArrayBuilder::putRgba(rgba, colors.get(i), opacity);
    }
    return rgba;
}

//= List ==================================================================

Gizmo3DDrawList::Gizmo3DDrawList()
{
}

Gizmo3DDrawList::~Gizmo3DDrawList()
{
}

void Gizmo3DDrawList::clear()
{
    primitives.clear();
}

const java::ArrayList<Gizmo3DDrawList::Primitive>&
Gizmo3DDrawList::getPrimitives() const
{
    return primitives;
}

java::ArrayList<Gizmo3DDrawList::Primitive>
Gizmo3DDrawList::getPrimitivesInDrawingOrder() const
{
    java::ArrayList<Primitive> ordered;
    long i;

    ordered.ensureCapacity(primitives.size());
    for ( i = 0; i < primitives.size(); i++ ) {
        if ( !primitives.get(i).isTranslucent() ) {
            ordered.add(primitives.get(i));
        }
    }
    for ( i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).isTranslucent() ) {
            ordered.add(primitives.get(i));
        }
    }
    return ordered;
}

bool Gizmo3DDrawList::hasTranslucentPrimitives() const
{
    for ( long i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).isTranslucent() ) {
            return true;
        }
    }
    return false;
}

void Gizmo3DDrawList::add(Kind kind,
    const java::ArrayList<Vector3Dd>& vertices, const ColorRgb& color,
    double opacity)
{
    Primitive p(kind, opacity, 1.0, 0.0);

    for ( long i = 0; i < vertices.size(); i++ ) {
        p.addVertex(vertices.get(i), color);
    }
    primitives.add(p);
}

void Gizmo3DDrawList::addPolygon(const java::ArrayList<Vector3Dd>& vertices,
    const ColorRgb& color, double opacity)
{
    if ( vertices.size() >= 3 ) {
        add(Kind::TRIANGLE_FAN, vertices, color, opacity);
    }
}

void Gizmo3DDrawList::addStrip(const java::ArrayList<Vector3Dd>& strip,
    const ColorRgb& color, double opacity)
{
    if ( strip.size() >= 3 ) {
        add(Kind::TRIANGLE_STRIP, strip, color, opacity);
    }
}

void Gizmo3DDrawList::addFanTriangles(const java::ArrayList<Vector3Dd>& fan,
    const ColorRgb& color, double opacity)
{
    if ( fan.size() >= 3 ) {
        add(Kind::TRIANGLE_FAN, fan, color, opacity);
    }
}

void Gizmo3DDrawList::addFanAsPolygon(const java::ArrayList<Vector3Dd>& fan,
    const ColorRgb& color, double opacity)
{
    addFanTriangles(fan, color, opacity);
}

void Gizmo3DDrawList::addTriangles(
    const java::ArrayList<Vector3Dd>& triangles, const ColorRgb& color,
    double opacity)
{
    if ( triangles.size() >= 3 ) {
        add(Kind::TRIANGLES, triangles, color, opacity);
    }
}

void Gizmo3DDrawList::addSegment(const Vector3Dd& p0, const Vector3Dd& p1,
    const ColorRgb& color, double lineWidth, double depthBias)
{
    if ( primitives.isEmpty() ||
         primitives.get(primitives.size() - 1).getKind() != Kind::LINES ||
         primitives.get(primitives.size() - 1).getLineWidth() != lineWidth ||
         primitives.get(primitives.size() - 1).getDepthBias() != depthBias ) {
        primitives.add(Primitive(Kind::LINES, 1.0, lineWidth, depthBias));
    }
    Primitive& last = primitives.get(primitives.size() - 1);
    last.addVertex(p0, color);
    last.addVertex(p1, color);
}

void Gizmo3DDrawList::addPoint(const Vector3Dd& p, const ColorRgb& color,
    double pointSize, double depthBias)
{
    if ( primitives.isEmpty() ||
         primitives.get(primitives.size() - 1).getKind() != Kind::POINTS ||
         primitives.get(primitives.size() - 1).getPointSize() != pointSize ||
         primitives.get(primitives.size() - 1).getDepthBias() != depthBias ) {
        primitives.add(Primitive(Kind::POINTS, 1.0, pointSize, depthBias));
    }
    Primitive& last = primitives.get(primitives.size() - 1);
    last.addVertex(p, color);
}
