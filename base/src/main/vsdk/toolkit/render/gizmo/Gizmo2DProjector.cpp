#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/HomogeneousClipper.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"

Gizmo2DProjector::Gizmo2DProjector(const Camera* camera,
                                   Gizmo2DDrawList* gizmo2DDrawList)
    : projection(camera->calculateProjectionMatrix()),
      width(camera->getViewportXSize()),
      height(camera->getViewportYSize()),
      gizmo2DDrawList(gizmo2DDrawList)
{
}

Gizmo2DProjector::Gizmo2DProjector(const Matrix4x4d& projection,
    double width, double height, Gizmo2DDrawList* gizmo2DDrawList)
    : projection(projection), width(width), height(height),
      gizmo2DDrawList(gizmo2DDrawList)
{
}

Gizmo2DProjector::~Gizmo2DProjector()
{
}

Gizmo2DDrawList* Gizmo2DProjector::getGizmo2DDrawList() const
{
    return gizmo2DDrawList;
}

//= Polygons ==============================================================

void Gizmo2DProjector::addPolygon(const java::ArrayList<Vector3Dd>& vertices,
    const ColorRgb& color, double opacity)
{
    java::ArrayList<Vector4Dd> polygon;

    polygon.ensureCapacity(vertices.size() + 6);
    for ( long i = 0; i < vertices.size(); i++ ) {
        polygon.add(projection.multiply(Vector4Dd(vertices.get(i))));
    }
    polygon = HomogeneousClipper::clipPolygon(polygon);
    if ( polygon.size() < 3 ) {
        return;
    }

    long n = polygon.size();
    java::ArrayList<double> x;
    java::ArrayList<double> y;
    double depth = 0;

    x.ensureCapacity(n);
    y.ensureCapacity(n);
    for ( long i = 0; i < n; i++ ) {
        Vector4Dd ndc = polygon.get(i).dividedByW();
        x.add(toPixelX(ndc.x()));
        y.add(toPixelY(ndc.y()));
        depth += ndc.z();
    }
    gizmo2DDrawList->addPolygon(x, y, depth / n, color, opacity);
}

void Gizmo2DProjector::addStrip(const java::ArrayList<Vector3Dd>& strip,
    const ColorRgb& color, double opacity)
{
    long n = strip.size();

    for ( long i = 0; i + 3 < n; i += 2 ) {
        java::ArrayList<Vector3Dd> quad;
        quad.add(strip.get(i));
        quad.add(strip.get(i + 1));
        quad.add(strip.get(i + 3));
        quad.add(strip.get(i + 2));
        addPolygon(quad, color, opacity);
    }
    if ( n % 2 == 1 && n >= 3 ) {
        long last = n - 1;
        java::ArrayList<Vector3Dd> triangle;
        triangle.add(strip.get(last - 2));
        triangle.add(strip.get(last - 1));
        triangle.add(strip.get(last));
        addPolygon(triangle, color, opacity);
    }
}

void Gizmo2DProjector::addFanTriangles(const java::ArrayList<Vector3Dd>& fan,
    const ColorRgb& color, double opacity)
{
    for ( long i = 1; i + 1 < fan.size(); i++ ) {
        java::ArrayList<Vector3Dd> triangle;
        triangle.add(fan.get(0));
        triangle.add(fan.get(i));
        triangle.add(fan.get(i + 1));
        addPolygon(triangle, color, opacity);
    }
}

void Gizmo2DProjector::addFanAsPolygon(const java::ArrayList<Vector3Dd>& fan,
    const ColorRgb& color, double opacity)
{
    if ( fan.size() >= 3 ) {
        addPolygon(fan, color, opacity);
    }
}

void Gizmo2DProjector::addTriangles(
    const java::ArrayList<Vector3Dd>& triangles, const ColorRgb& color,
    double opacity)
{
    for ( long i = 0; i + 2 < triangles.size(); i += 3 ) {
        java::ArrayList<Vector3Dd> triangle;
        triangle.add(triangles.get(i));
        triangle.add(triangles.get(i + 1));
        triangle.add(triangles.get(i + 2));
        addPolygon(triangle, color, opacity);
    }
}

//= Lines and points ======================================================

void Gizmo2DProjector::addSegment(const Vector3Dd& p0, const Vector3Dd& p1,
    const ColorRgb& color, double lineWidth, double depthBias)
{
    Vector4Dd start;
    Vector4Dd end;

    if ( !HomogeneousClipper::clipSegment(projection.multiply(Vector4Dd(p0)),
             projection.multiply(Vector4Dd(p1)), start, end) ) {
        return;
    }
    Vector4Dd a = start.dividedByW();
    Vector4Dd b = end.dividedByW();
    gizmo2DDrawList->addLine(toPixelX(a.x()), toPixelY(a.y()), toPixelX(b.x()),
        toPixelY(b.y()), (a.z() + b.z()) / 2 + depthBias, color, lineWidth);
}

bool Gizmo2DProjector::projectPoint(const Vector3Dd& p,
                                    double outPixel[2]) const
{
    Vector4Dd clipped = projection.multiply(Vector4Dd(p));

    if ( clipped.w() <= VSDK::EPSILON || clipped.z() < -clipped.w() ||
         clipped.z() > clipped.w() ) {
        return false;
    }
    Vector4Dd ndc = clipped.dividedByW();
    outPixel[0] = toPixelX(ndc.x());
    outPixel[1] = toPixelY(ndc.y());
    return true;
}

//=========================================================================

double Gizmo2DProjector::toPixelX(double ndcX) const
{
    return (ndcX + 1.0) / 2.0 * width;
}

double Gizmo2DProjector::toPixelY(double ndcY) const
{
    return (1.0 - ndcY) / 2.0 * height;
}
