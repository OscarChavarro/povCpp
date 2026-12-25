#ifndef POVRAY_BODIES_GLSL
#define POVRAY_BODIES_GLSL

#include "geometry/body.glsl"

// The bodies of a POV-Ray scene, written by `VulkanPovrayGeometry`: each
// surface of a constructive solid is a body of its own, placed in the world,
// and its crossings count where its conditions hold. A crossing is a surface
// of the solid when the other operands of its intersections contain it.
//
// Body: `csg` is the place in integers[] of
//   entry of its conditions, place of its bounding shapes or -1, 1 when the
//   surface is inverted, place in numbers[] of its containment tolerance
// Conditions are instructions of three integers: a body, and the instructions
// that follow when the point is inside of it and when it is outside; or else
// CONDITION_ACCEPT and CONDITION_REJECT.
// Bounding shapes: their number, and the place of each one, which holds the
// entry of its containment, its number of bodies and the bodies.

const int CONDITION_ACCEPT = -1;
const int CONDITION_REJECT = -2;
const int CONDITIONS = 0;
const int BOUNDING_SHAPES = 1;
const int IS_INVERTED = 2;
const int TOLERANCE = 3;

// `IntersectionTolerances`
const real SMALL_TOLERANCE = real(0.001LF);
const real MAXIMUM_DISTANCE = real(1.0e7LF);
const real POLYNOMIAL_EPSILON = real(1.0e-5LF);
const real BLOB_TOLERANCE = real(1.0e-6LF);
// Of the polynomials and blobs, whose solvers return any positive root
const real MINIMUM_ROOT = real(0.001LF);

const int MAXIMUM_TESTED_CROSSINGS = 256;

// `HeightFieldIntersector::containment`: a test with integers
bool heightFieldContains(GeometryRecord g, rvec3 p)
{
    ivec2 cells = ivec2(integers[g.integer], integers[g.integer + 1]);
    ivec2 cell = ivec2(rvec2(p.x, p.z));
    rvec2 inCell = rvec2(p.x, p.z) - rvec2(cell);
    rvec3 slopes;
    if ( inCell.x + inCell.y < real(1.0) ) {
        if ( any(lessThan(cell, ivec2(0))) || any(greaterThanEqual(cell, cells)) ) return false;
        slopes = fieldTriangle(g, cell, false);
    }
    else {
        cell = ivec2(ceil(rvec2(p.x, p.z)));
        if ( any(lessThan(cell, ivec2(1))) || any(greaterThan(cell, cells)) ) return false;
        slopes = fieldTriangle(g, cell - 1, true);
    }
    // The normal of the triangle has y = 1
    rvec3 normal = rvec3(-slopes.x, real(1.0), -slopes.y);
    int height = int(dot(p, normal));
    int surface = int(dot(rvec3(cell.x, slopes.z, cell.y), normal));
    return height < surface && p.y > numbers[g.number + 1] + real(1.0);
}

// Whether a crossing with the box is the exit to the wall of the grid, which
// takes its place in the hit
bool closeHeightField(GeometryRecord g, rvec3 o, rvec3 d, inout GeometryHit hit)
{
    bool isAtX = hit.element == 5 && d.x > real(0);
    bool isAtZ = hit.element == 1 && d.z > real(0);
    if ( !isAtX && !isAtZ ) return false;
    ivec2 last = ivec2(integers[g.integer], integers[g.integer + 1]) - 1;
    rvec3 p = o + hit.t * d;
    ivec2 cell = clamp(ivec2(floor(rvec2(p.x, p.z))), ivec2(0), last);
    if ( isAtX ) cell.x = last.x;
    else cell.y = last.y;
    hit.element = fieldElement(g, cell, false);
    return true;
}

bool bodyContains(int body, rvec3 p)
{
    BodyRecord record = bodyRecords[body];
    GeometryRecord g = geometryRecords[record.geometry];
    rvec3 q = toLocalPoint(record.placement, p);
    real tolerance = numbers[integers[record.csg + TOLERANCE]];
    bool isInverted = integers[record.csg + IS_INVERTED] != 0;
    bool isInside = false;
    switch ( g.type ) {
      case GEOMETRY_INFINITE_PLANE:
        if ( hasGeometryType(GEOMETRY_INFINITE_PLANE) ) {
            return dot(readNumbers3(g.number), q) + numbers[g.number + 3] <= tolerance;
        }
        break;
      case GEOMETRY_QUADRIC:
        if ( hasGeometryType(GEOMETRY_QUADRIC) ) {
            return quadricValue(g.number, q - readNumbers3(g.number + 10)) < tolerance;
        }
        break;
      case GEOMETRY_SPHERE:
        if ( hasGeometryType(GEOMETRY_SPHERE) ) {
            real value = dot(q, q) - numbers[g.number] * numbers[g.number];
            return isInverted ? value > tolerance : value < tolerance;
        }
        break;
      case GEOMETRY_BOX:
        if ( hasGeometryType(GEOMETRY_BOX) ) isInside = boxClassify(g, q) != CLASSIFY_OUTSIDE;
        break;
      case GEOMETRY_POLYNOMIAL:
        if ( hasGeometryType(GEOMETRY_POLYNOMIAL) ) {
            isInside = evaluatePolynomialSurface(g, q - readNumbers3(g.number)).w < tolerance;
        }
        break;
      case GEOMETRY_BLOB:
        if ( hasGeometryType(GEOMETRY_BLOB) ) {
            isInside = blobDensity(g, q).w > numbers[g.number] - BLOB_TOLERANCE;
        }
        break;
      case GEOMETRY_HEIGHT_FIELD:
        return hasGeometryType(GEOMETRY_HEIGHT_FIELD) && heightFieldContains(g, q);
      default:
        // The meshes and the patches have no interior
        return false;
    }
    return isInside != isInverted;
}

// The intersectors of POV ignore the rays that graze a surface
bool isGrazing(GeometryRecord g, rvec3 o, rvec3 d, real size)
{
    if ( hasGeometryType(GEOMETRY_SPHERE) && g.type == GEOMETRY_SPHERE ) {
        rvec3 offset = o - dot(o, d) * d;
        return numbers[g.number] * numbers[g.number] - dot(offset, offset) < SMALL_TOLERANCE;
    }
    if ( hasGeometryType(GEOMETRY_INFINITE_PLANE) && g.type == GEOMETRY_INFINITE_PLANE ) {
        return abs(dot(readNumbers3(g.number), d)) * size < SMALL_TOLERANCE;
    }
    return false;
}

bool areConditionsMet(int condition, rvec3 p)
{
    while ( condition >= 0 ) {
        condition = integers[condition + (bodyContains(integers[condition], p) ? 1 : 2)];
    }
    return condition == CONDITION_ACCEPT;
}

// Nearest crossing of a body with tMin < t < tMax that is a surface of its
// solid, whatever its bounding shapes are
bool intersectBody(int body, rvec3 o, rvec3 d, real tMin, real tMax, inout BodyHit hit)
{
    BodyRecord record = bodyRecords[body];
    rvec3 localOrigin;
    rvec3 localDirection;
    real size = toLocalRay(record.placement, o, d, localOrigin, localDirection);
    if ( !(size > real(0)) ) return false;
    GeometryRecord g = geometryRecords[record.geometry];
    int type = g.type;
    if ( isGrazing(g, localOrigin, localDirection, size) ) return false;
    int conditions = integers[record.csg + CONDITIONS];
    bool isAlgebraic = (hasGeometryType(GEOMETRY_POLYNOMIAL) && type == GEOMETRY_POLYNOMIAL) ||
        (hasGeometryType(GEOMETRY_BLOB) && type == GEOMETRY_BLOB);
    bool isField = hasGeometryType(GEOMETRY_HEIGHT_FIELD) && type == GEOMETRY_HEIGHT_FIELD;
    real last = isAlgebraic ? max(tMin * size, MINIMUM_ROOT) :
        isField ? SMALL_TOLERANCE * size : max(tMin, SMALL_TOLERANCE) * size;
    real end = min(tMax, MAXIMUM_DISTANCE) * size;
    GeometryHit local;
    local.u = real(0);
    local.v = real(0);
    local.element = 0;
    bool isListed = isAlgebraic && conditions != CONDITION_ACCEPT;
    if ( isListed ) {
        // A search that begins at a root could find it again
        clearCrossings();
        geometryCollectCrossings(record.geometry, localOrigin, localDirection, last);
    }
    for ( int i = 0; i < MAXIMUM_TESTED_CROSSINGS; i++ ) {
        if ( isListed ) {
            if ( i >= crossingCount ) return false;
            local.t = crossingT[i];
            local.element = crossingElement[i];
            if ( !(local.t > last) ) continue;
            if ( !(local.t < end) ) return false;
        }
        else {
            if ( !geometryIntersectClosest(record.geometry, localOrigin, localDirection, last, end, local) ) {
                return false;
            }
            last = local.t;
            // The sides of the box of a height field are open, but the grid
            // goes on beyond the greatest x and z, where its last heights are
            // zero: a wall
            if ( isField && local.element < HEIGHT_FIELD_SURFACE &&
                !closeHeightField(g, localOrigin, localDirection, local) ) continue;
            if ( hasGeometryType(GEOMETRY_TRIANGLE_MESH) && type == GEOMETRY_TRIANGLE_MESH ) {
                rvec3 normal = readNumbers3(g.number + 9 * integers[g.integer] + 9 * local.element);
                if ( abs(dot(normal, localDirection)) * size < SMALL_TOLERANCE ) continue;
            }
        }
        real t = local.t / size;
        if ( areConditionsMet(conditions, o + t * d) && t > tMin ) {
            hit.hit = local;
            hit.hit.t = t;
            hit.body = body;
            hit.leaf = -1;
            hit.reversed = integers[record.csg + IS_INVERTED] != 0;
            return true;
        }
        // A height field only has its first crossing
        if ( isField ) return false;
    }
    return false;
}

// A ray is traced against a body only when it crosses the bounding shapes, or
// begins inside of them. The last answer serves for the next body: most of
// the times both have the same shapes.
int lastBoundingShapes;
bool isLastBoundingCrossed;

void beginBoundingTests()
{
    lastBoundingShapes = -1;
}

bool crossesBoundingShapes(int shapes, rvec3 o, rvec3 d)
{
    if ( shapes < 0 ) return true;
    if ( shapes == lastBoundingShapes ) return isLastBoundingCrossed;
    lastBoundingShapes = shapes;
    isLastBoundingCrossed = false;
    int count = integers[shapes];
    for ( int i = 1; i <= count; i++ ) {
        int shape = integers[shapes + i];
        if ( areConditionsMet(integers[shape], o) ) continue;
        int bodies = integers[shape + 1];
        bool isCrossed = false;
        for ( int k = 0; k < bodies && !isCrossed; k++ ) {
            BodyHit hit;
            isCrossed = intersectBody(integers[shape + 2 + k], o, d, real(0), MAXIMUM_DISTANCE, hit);
        }
        if ( !isCrossed ) return false;
    }
    isLastBoundingCrossed = true;
    return true;
}

rvec3 bodyNormal(BodyHit hit, rvec3 o, rvec3 d)
{
    BodyRecord record = bodyRecords[hit.body];
    rvec3 localOrigin;
    rvec3 localDirection;
    real size = toLocalRay(record.placement, o, d, localOrigin, localDirection);
    SurfaceDetail detail;
    detail.normal = rvec3(1, 0, 0);
    detail.tangent = rvec3(0);
    detail.u = real(0);
    detail.v = real(0);
    GeometryHit local = hit.hit;
    local.t *= size;
    geometrySurfaceDetail(record.geometry, localOrigin, localDirection, local, detail);
    if ( detail.normal == rvec3(0) ) detail.normal = rvec3(1, 0, 0);
    return toOuterNormal(record.placement, detail.normal);
}

#endif
