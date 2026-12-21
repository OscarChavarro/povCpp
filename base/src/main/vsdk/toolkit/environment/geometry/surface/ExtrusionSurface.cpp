#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"

ExtrusionSurface::ExtrusionSurface(const java::ArrayList<Vector2Dd>& crossSection,
    const java::ArrayList<Vector3Dd>& spine,
    const java::ArrayList<Vector2Dd>& scales,
    const java::ArrayList<Vector3Dd>& orientationAxes,
    const java::ArrayList<double>& orientationAngles,
    bool beginCap, bool endCap, bool ccw, bool convex, bool solid,
    double creaseAngle) :
    PolygonalSurface(buildMesh(crossSection, spine, scales, orientationAxes,
        orientationAngles, beginCap, endCap, ccw, convex)),
    crossSection(crossSection), spine(spine), scales(scales),
    orientationAxes(orientationAxes), orientationAngles(orientationAngles),
    beginCap(beginCap), endCap(endCap), ccw(ccw), convex(convex), solid(solid),
    creaseAngle(creaseAngle)
{
}

const java::ArrayList<Vector2Dd>& ExtrusionSurface::getCrossSection() const { return crossSection; }
const java::ArrayList<Vector3Dd>& ExtrusionSurface::getSpine() const { return spine; }
const java::ArrayList<Vector2Dd>& ExtrusionSurface::getScales() const { return scales; }
const java::ArrayList<Vector3Dd>& ExtrusionSurface::getOrientationAxes() const { return orientationAxes; }
const java::ArrayList<double>& ExtrusionSurface::getOrientationAngles() const { return orientationAngles; }
bool ExtrusionSurface::hasBeginCap() const { return beginCap; }
bool ExtrusionSurface::hasEndCap() const { return endCap; }
bool ExtrusionSurface::isCcw() const { return ccw; }
bool ExtrusionSurface::isConvex() const { return convex; }
bool ExtrusionSurface::isSolid() const { return solid; }
double ExtrusionSurface::getCreaseAngle() const { return creaseAngle; }

Geometry*
ExtrusionSurface::copyGeometry() const
{
    return new ExtrusionSurface(crossSection, spine, scales, orientationAxes,
        orientationAngles, beginCap, endCap, ccw, convex, solid, creaseAngle);
}

bool
ExtrusionSurface::isClosed(const java::ArrayList<Vector3Dd>& spine)
{
    if ( spine.size() < 3 ) {
        return false;
    }
    Vector3Dd first = spine.get(0);
    Vector3Dd last = spine.get(spine.size() - 1);
    return first.x() == last.x() && first.y() == last.y() && first.z() == last.z();
}

bool
ExtrusionSurface::isClosed(const java::ArrayList<Vector2Dd>& crossSection)
{
    if ( crossSection.size() < 3 ) {
        return false;
    }
    Vector2Dd first = crossSection.get(0);
    Vector2Dd last = crossSection.get(crossSection.size() - 1);
    return first.x == last.x && first.y == last.y;
}

void
ExtrusionSurface::computeFrames(const java::ArrayList<Vector3Dd>& spine,
    java::ArrayList<Vector3Dd>& xs, java::ArrayList<Vector3Dd>& ys,
    java::ArrayList<Vector3Dd>& zs)
{
    int n = (int)spine.size();
    bool closed = isClosed(spine);
    xs.clear();
    ys.clear();
    zs.clear();

    //- Y: the direction of the spine, from a neighbour where it is null ----
    int firstY = -1;
    for ( int i = 0; i < n; i++ ) {
        Vector3Dd y;
        if ( n < 2 ) {
            y = Vector3Dd(0, 0, 0);
        } else if ( closed && (i == 0 || i == n - 1) ) {
            y = spine.get(1).subtract(spine.get(n - 2));
        } else if ( i == 0 ) {
            y = spine.get(1).subtract(spine.get(0));
        } else if ( i == n - 1 ) {
            y = spine.get(n - 1).subtract(spine.get(n - 2));
        } else {
            y = spine.get(i + 1).subtract(spine.get(i - 1));
        }
        if ( y.length() > 0 && firstY < 0 ) {
            firstY = i;
        }
        ys.add(y);
    }
    if ( firstY < 0 ) {
        // Every spine point at the same place: the axes of the space
        for ( int i = 0; i < n; i++ ) {
            xs.add(Vector3Dd(1, 0, 0));
            ys.set(i, Vector3Dd(0, 1, 0));
            zs.add(Vector3Dd(0, 0, 1));
        }
        return;
    }
    Vector3Dd last = ys.get(firstY);
    for ( int i = 0; i < n; i++ ) {
        if ( ys.get(i).length() > 0 ) {
            last = ys.get(i);
        }
        ys.set(i, last.normalized());
    }

    //- Z: normal of the plane of the spine at each point -----------------
    for ( int i = 0; i < n; i++ ) {
        Vector3Dd z(0, 0, 0);
        if ( closed && (i == 0 || i == n - 1) ) {
            z = spine.get(1).subtract(spine.get(0)).crossProduct(
                spine.get(n - 2).subtract(spine.get(0)));
        } else if ( i > 0 && i < n - 1 ) {
            z = spine.get(i + 1).subtract(spine.get(i)).crossProduct(
                spine.get(i - 1).subtract(spine.get(i)));
        }
        zs.add(z);
    }
    if ( !closed && n > 2 ) {
        zs.set(0, zs.get(1));
        zs.set(n - 1, zs.get(n - 2));
    }
    int firstZ = -1;
    for ( int i = 0; i < n && firstZ < 0; i++ ) {
        if ( zs.get(i).length() > 0 ) {
            firstZ = i;
        }
    }

    if ( firstZ < 0 ) {
        // A straight spine: +Y rotated to its direction
        Vector3Dd d = ys.get(firstY);
        Vector3Dd axis = Vector3Dd(0, 1, 0).crossProduct(d);
        Matrix4x4d r;
        if ( axis.length() > 0 ) {
            double cosine = d.y() < -1 ? -1 : d.y() > 1 ? 1 : d.y();
            r = r.axisRotation(std::acos(cosine), axis.normalized());
        } else if ( d.y() < 0 ) {
            r = r.axisRotation(java::Math::PI, Vector3Dd(1, 0, 0));
        }
        Vector3Dd x = r.multiply(Vector3Dd(1, 0, 0));
        Vector3Dd y = r.multiply(Vector3Dd(0, 1, 0));
        Vector3Dd z = r.multiply(Vector3Dd(0, 0, 1));
        for ( int i = 0; i < n; i++ ) {
            xs.add(x);
            ys.set(i, y);
            zs.set(i, z);
        }
        return;
    }

    Vector3Dd previous = zs.get(firstZ);
    for ( int i = 0; i < n; i++ ) {
        Vector3Dd z = zs.get(i);
        if ( !(z.length() > 0) ) {
            z = previous;
        } else if ( z.dotProduct(previous) < 0 ) {
            z = z.multiply(-1);
        }
        previous = z;
        // Orthogonal to Y; it already is where the spine bends
        Vector3Dd y = ys.get(i);
        Vector3Dd orthogonal = z.subtract(y.multiply(z.dotProduct(y)));
        if ( orthogonal.length() > 0 ) {
            z = orthogonal;
        }
        z = z.normalized();
        zs.set(i, z);
        xs.add(y.crossProduct(z));
    }
}

java::ArrayList<Vector3Dd>
ExtrusionSurface::computePoints(const java::ArrayList<Vector2Dd>& crossSection,
    const java::ArrayList<Vector3Dd>& spine,
    const java::ArrayList<Vector2Dd>& scales,
    const java::ArrayList<Vector3Dd>& orientationAxes,
    const java::ArrayList<double>& orientationAngles)
{
    java::ArrayList<Vector3Dd> xs;
    java::ArrayList<Vector3Dd> ys;
    java::ArrayList<Vector3Dd> zs;
    java::ArrayList<Vector3Dd> points;
    computeFrames(spine, xs, ys, zs);
    long rotations = orientationAxes.size() < orientationAngles.size() ?
        orientationAxes.size() : orientationAngles.size();

    for ( long i = 0; i < spine.size(); i++ ) {
        // One value for all the spine, or one per point (the last one for
        // the points beyond a shorter list)
        Vector2Dd scale = scales.size() == 0 ? Vector2Dd(1, 1) :
            scales.get(i < scales.size() ? i : scales.size() - 1);
        Matrix4x4d rotation;
        if ( rotations > 0 ) {
            long r = i < rotations ? i : rotations - 1;
            Vector3Dd axis = orientationAxes.get(r);
            if ( axis.length() > 0 ) {
                rotation = rotation.axisRotation(orientationAngles.get(r), axis.normalized());
            }
        }
        for ( long k = 0; k < crossSection.size(); k++ ) {
            Vector2Dd c = crossSection.get(k);
            Vector3Dd q = rotation.multiply(Vector3Dd(scale.x * c.x, 0, scale.y * c.y));
            points.add(spine.get(i).add(xs.get(i).multiply(q.x()))
                .add(ys.get(i).multiply(q.y())).add(zs.get(i).multiply(q.z())));
        }
    }
    return points;
}

java::ArrayList<int>
ExtrusionSurface::vertexMap(const java::ArrayList<Vector3Dd>& points, int n,
    int m, bool welded, bool closedSpine, bool closedSection)
{
    java::ArrayList<int> map;
    bool weldSection = welded && closedSection;
    bool weldSpine = welded && closedSpine && n > 1;
    for ( int k = 0; weldSpine && k < m; k++ ) {
        Vector3Dd a = points.get(k);
        Vector3Dd b = points.get((n - 1) * m + k);
        weldSpine = a.subtract(b).length() <= 1.0e-9 * (1.0 + a.length());
    }
    int columns = weldSection ? m - 1 : m;
    for ( int i = 0; i < n; i++ ) {
        for ( int k = 0; k < m; k++ ) {
            int row = weldSpine && i == n - 1 ? 0 : i;
            int column = weldSection && k == m - 1 ? 0 : k;
            map.add(welded ? row * columns + column : i * m + k);
        }
    }
    return map;
}

java::ArrayList<java::ArrayList<int> >
ExtrusionSurface::buildFaces(int n, int m, const java::ArrayList<int>& map,
    const java::ArrayList<int>& capMap, bool closedSection, bool beginCap,
    bool endCap, bool ccw)
{
    java::ArrayList<java::ArrayList<int> > faces;
    for ( int i = 0; i + 1 < n; i++ ) {
        for ( int k = 0; k + 1 < m; k++ ) {
            // a, b, c, d looks out of a counterclockwise cross section
            int a = map.get(i * m + k);
            int b = map.get(i * m + k + 1);
            int c = map.get((i + 1) * m + k + 1);
            int d = map.get((i + 1) * m + k);
            int first[3] = { a, b, c };
            int second[3] = { a, c, d };
            java::ArrayList<int> t1;
            java::ArrayList<int> t2;
            for ( int j = 0; j < 3; j++ ) {
                t1.add(ccw ? first[j] : first[2 - j]);
                t2.add(ccw ? second[j] : second[2 - j]);
            }
            faces.add(t1);
            faces.add(t2);
        }
    }
    int capSize = closedSection ? m - 1 : m;
    if ( n < 1 || capSize < 3 ) {
        return faces;
    }
    // In cross section order a cap looks along +Y of its SCP
    for ( int cap = 0; cap < 2; cap++ ) {
        if ( (cap == 0 && !beginCap) || (cap == 1 && !endCap) ) {
            continue;
        }
        bool alongY = (cap == 1) == ccw;
        java::ArrayList<int> polygon;
        for ( int j = 0; j < capSize; j++ ) {
            int k = alongY ? j : capSize - 1 - j;
            polygon.add(capMap.get(cap * capSize + k));
        }
        faces.add(polygon);
    }
    return faces;
}

PolygonMesh
ExtrusionSurface::buildMesh(const java::ArrayList<Vector2Dd>& crossSection,
    const java::ArrayList<Vector3Dd>& spine,
    const java::ArrayList<Vector2Dd>& scales,
    const java::ArrayList<Vector3Dd>& orientationAxes,
    const java::ArrayList<double>& orientationAngles,
    bool beginCap, bool endCap, bool ccw, bool convex)
{
    java::ArrayList<Vector3Dd> positions = computePoints(crossSection, spine,
        scales, orientationAxes, orientationAngles);
    int n = (int)spine.size();
    int m = (int)crossSection.size();
    bool closedSection = isClosed(crossSection);
    java::ArrayList<int> map = vertexMap(positions, n, m, false, false, false);

    //- Side texture coordinates, by length -----------------------------------
    java::ArrayList<double> s;
    java::ArrayList<double> t;
    s.add(0.0);
    t.add(0.0);
    for ( int k = 1; k < m; k++ ) {
        s.add(s.get(k - 1) + crossSection.get(k).subtract(crossSection.get(k - 1)).length());
    }
    for ( int i = 1; i < n; i++ ) {
        t.add(t.get(i - 1) + spine.get(i).subtract(spine.get(i - 1)).length());
    }
    java::ArrayList<Vector2Dd> uvs;
    for ( int i = 0; i < n; i++ ) {
        for ( int k = 0; k < m; k++ ) {
            double sk = s.get(m - 1) > 0 ? s.get(k) / s.get(m - 1) : 0;
            double ti = t.get(n - 1) > 0 ? t.get(i) / t.get(n - 1) : 0;
            uvs.add(Vector2Dd(sk, ti));
        }
    }

    //- Caps: their own vertices, mapped from the bounding square ---------------
    java::ArrayList<int> capMap;
    int capSize = closedSection ? m - 1 : m;
    if ( n > 0 && capSize >= 3 ) {
        double minX = crossSection.get(0).x;
        double minZ = crossSection.get(0).y;
        double maxX = minX;
        double maxZ = minZ;
        for ( int k = 0; k < capSize; k++ ) {
            minX = java::Math::min(minX, crossSection.get(k).x);
            maxX = java::Math::max(maxX, crossSection.get(k).x);
            minZ = java::Math::min(minZ, crossSection.get(k).y);
            maxZ = java::Math::max(maxZ, crossSection.get(k).y);
        }
        double size = java::Math::max(maxX - minX, maxZ - minZ);
        size = size > 0 ? size : 1.0;
        for ( int cap = 0; cap < 2; cap++ ) {
            int row = cap == 0 ? 0 : n - 1;
            for ( int k = 0; k < capSize; k++ ) {
                capMap.add((int)positions.size());
                positions.add(positions.get(row * m + k));
                uvs.add(Vector2Dd((crossSection.get(k).x - minX) / size,
                    (crossSection.get(k).y - minZ) / size));
            }
        }
    }
    java::ArrayList<java::ArrayList<int> > faces = buildFaces(n, m, map,
        capMap, closedSection, beginCap, endCap, ccw);
    return PolygonMesh(positions, faces, java::ArrayList<Vector3Dd>(),
        java::ArrayList<ColorRgb>(), uvs, convex, false, 0.0);
}

PolyhedralBoundedSolid*
ExtrusionSurface::exportToPolyhedralBoundedSolid() const
{
    java::ArrayList<Vector3Dd> points = computePoints(crossSection, spine,
        scales, orientationAxes, orientationAngles);
    int n = (int)spine.size();
    int m = (int)crossSection.size();
    bool closedSection = isClosed(crossSection);
    java::ArrayList<int> map = vertexMap(points, n, m, true, isClosed(spine),
        closedSection);
    int count = 0;
    for ( long v = 0; v < map.size(); v++ ) {
        count = map.get(v) + 1 > count ? map.get(v) + 1 : count;
    }
    java::ArrayList<Vector3Dd> positions;
    java::ArrayList<bool> filled;
    for ( int v = 0; v < count; v++ ) {
        positions.add(Vector3Dd());
        filled.add(false);
    }
    for ( long v = 0; v < map.size(); v++ ) {
        if ( !filled.get(map.get(v)) ) {
            positions.set(map.get(v), points.get(v));
            filled.set(map.get(v), true);
        }
    }
    // The caps share the vertices of the first and last cross sections
    java::ArrayList<int> capMap;
    int capSize = closedSection ? m - 1 : m;
    for ( int cap = 0; n > 0 && cap < 2; cap++ ) {
        for ( int k = 0; k < capSize; k++ ) {
            capMap.add(map.get((cap == 0 ? 0 : n - 1) * m + k));
        }
    }
    // On a joined closed spine both caps are on the same place, looking to
    // opposite sides: they cancel out
    bool joinedSpine = n > 1 && map.get((n - 1) * m) == map.get(0);
    bool caps = !(joinedSpine && beginCap && endCap);
    PolygonMesh welded(positions, buildFaces(n, m, map, capMap, closedSection,
        caps && beginCap, caps && endCap, ccw));
    return welded.exportToPolyhedralBoundedSolid();
}
