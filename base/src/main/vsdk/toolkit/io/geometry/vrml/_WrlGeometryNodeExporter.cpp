#include <cmath>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/PolylineSet.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.h"
#include "vsdk/toolkit/environment/geometry/point/PointCloud.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/ExtrusionSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/QuadMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlGeometryNodeExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/_WrlNodeBuilder.h"

_WrlGeometryNodeExporter::_WrlGeometryNodeExporter(bool inOmittingDefaults, java::ArrayList<WrlNode *> *inNodes):
    omittingDefaults(inOmittingDefaults),
    nodes(inNodes)
{
}

//= Values ====================================================================

java::ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const java::ArrayList<Vector3Dd> &vectors)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < vectors.size(); i++ ) {
        numbers.add(vectors.get(i).x());
        numbers.add(vectors.get(i).y());
        numbers.add(vectors.get(i).z());
    }
    return numbers;
}

java::ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const java::ArrayList<Vector2Dd> &vectors)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < vectors.size(); i++ ) {
        numbers.add(vectors.get(i).x);
        numbers.add(vectors.get(i).y);
    }
    return numbers;
}

java::ArrayList<double>
_WrlGeometryNodeExporter::numbersOf(const java::ArrayList<ColorRgb> &colors)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < colors.size(); i++ ) {
        numbers.add(colors.get(i).r());
        numbers.add(colors.get(i).g());
        numbers.add(colors.get(i).b());
    }
    return numbers;
}

/// Index lists one after the other, each one ended by -1
java::ArrayList<double>
_WrlGeometryNodeExporter::indexesOf(const java::ArrayList<java::ArrayList<int> > &lists)
{
    java::ArrayList<double> numbers;
    for ( long i = 0; i < lists.size(); i++ ) {
        for ( long j = 0; j < lists.get(i).size(); j++ ) {
            numbers.add(lists.get(i).get(j));
        }
        numbers.add(-1);
    }
    return numbers;
}

java::ArrayList<Vector3Dd>
_WrlGeometryNodeExporter::mapped(const java::ArrayList<Vector3Dd> &points, const Matrix4x4d &map)
{
    java::ArrayList<Vector3Dd> result;
    for ( long i = 0; i < points.size(); i++ ) {
        result.add(map.multiply(points.get(i)));
    }
    return result;
}

//= Nodes =====================================================================

const WrlNode *
_WrlGeometryNodeExporter::valuesNode(const char *type, const char *field, const java::ArrayList<double> &values)
{
    if ( values.size() == 0 ) {
        return nullptr;
    }
    _WrlNodeBuilder builder(type, omittingDefaults);
    builder.addNumbers(field, values);
    return builder.build(nodes);
}

const WrlNode *
_WrlGeometryNodeExporter::faceSetNode(
    const java::ArrayList<double> &points,
    const java::ArrayList<java::ArrayList<int> > &faces,
    const java::ArrayList<double> &normals,
    const java::ArrayList<double> &colors,
    const java::ArrayList<double> &uvs,
    bool convex,
    bool solid,
    double creaseAngle)
{
    // Normals, colors and texture coordinates per vertex, indexed as the points (6.23)
    _WrlNodeBuilder builder("IndexedFaceSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", points));
    builder.addNumbers("coordIndex", indexesOf(faces));
    builder.addNode("normal", valuesNode("Normal", "vector", normals));
    builder.addNode("color", valuesNode("Color", "color", colors));
    builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", uvs));
    builder.addBoolean("convex", convex);
    builder.addBoolean("solid", solid);
    builder.addNumber("creaseAngle", creaseAngle);
    return builder.build(nodes);
}

const WrlNode *
_WrlGeometryNodeExporter::lineSetNode(
    const java::ArrayList<Vector3Dd> &points,
    const java::ArrayList<java::ArrayList<int> > &polylines,
    const java::ArrayList<ColorRgb> &colors,
    bool colorPerVertex)
{
    // Colors per point, or per polyline, without colorIndex (6.24)
    _WrlNodeBuilder builder("IndexedLineSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
    builder.addNumbers("coordIndex", indexesOf(polylines));
    builder.addNode("color", valuesNode("Color", "color", numbersOf(colors)));
    builder.addBoolean("colorPerVertex", colorPerVertex);
    return builder.build(nodes);
}

const WrlNode *
_WrlGeometryNodeExporter::pointSetNode(const java::ArrayList<Vector3Dd> &points,
    const java::ArrayList<ColorRgb> &colors)
{
    _WrlNodeBuilder builder("PointSet", omittingDefaults);
    builder.addNode("coord", valuesNode("Coordinate", "point", numbersOf(points)));
    builder.addNode("color", valuesNode("Color", "color", numbersOf(colors)));
    return builder.build(nodes);
}

/// TriangleMesh, QuadMesh or PolygonMesh; nullptr for any other geometry
const WrlNode *
_WrlGeometryNodeExporter::meshNode(Geometry *geometry)
{
    java::ArrayList<double> points;
    java::ArrayList<java::ArrayList<int> > faces;
    java::ArrayList<double> normals;
    java::ArrayList<double> colors;
    java::ArrayList<double> uvs;
    bool convex = true;
    bool solid = true;
    double creaseAngle = 0.0;
    TriangleMesh *triangles = dynamic_cast<TriangleMesh *>(geometry);
    QuadMesh *quads = dynamic_cast<QuadMesh *>(geometry);
    PolygonMesh *polygons = dynamic_cast<PolygonMesh *>(geometry);
    if ( triangles != nullptr || quads != nullptr ) {
        int vertexCount = triangles != nullptr ? triangles->getNumVertices() : quads->getNumVertices();
        int corners = triangles != nullptr ? 3 : 4;
        const java::ArrayList<int> &indexes = triangles != nullptr ? triangles->getTriangleIndexesView() :
            quads->getQuadIndices();
        points = triangles != nullptr ? triangles->getVertexPositionsView() : quads->getVertexPositions();
        for ( long i = 0; i + corners <= indexes.size(); i += corners ) {
            java::ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            faces.add(face);
        }
        java::ArrayList<double> &vertexNormals = triangles != nullptr ? triangles->getVertexNormals() :
            quads->getVertexNormals();
        java::ArrayList<double> &vertexColors = triangles != nullptr ? triangles->getVertexColors() :
            quads->getVertexColors();
        java::ArrayList<double> &vertexUvs = triangles != nullptr ? triangles->getVertexUvs() :
            quads->getVertexUvs();
        if ( vertexNormals.size() == 3L * vertexCount ) {
            normals = vertexNormals;
        }
        if ( vertexColors.size() == 3L * vertexCount ) {
            colors = vertexColors;
        }
        if ( vertexUvs.size() == 2L * vertexCount ) {
            uvs = vertexUvs;
        }
    } else if ( polygons != nullptr ) {
        for ( int v = 0; v < polygons->getVertexCount(); v++ ) {
            Vector3Dd p = polygons->getPosition(v);
            points.add(p.x());
            points.add(p.y());
            points.add(p.z());
            if ( polygons->hasNormals() ) {
                Vector3Dd n = polygons->getNormal(v);
                normals.add(n.x());
                normals.add(n.y());
                normals.add(n.z());
            }
            if ( polygons->hasColors() ) {
                ColorRgb c = polygons->getColor(v);
                colors.add(c.r());
                colors.add(c.g());
                colors.add(c.b());
            }
            if ( polygons->hasUvs() ) {
                Vector2Dd t = polygons->getUv(v);
                uvs.add(t.x);
                uvs.add(t.y);
            }
        }
        for ( int f = 0; f < polygons->getFaceCount(); f++ ) {
            faces.add(polygons->getFace(f));
        }
        convex = polygons->isConvex();
        solid = polygons->isSolid();
        creaseAngle = polygons->getCreaseAngle();
    } else {
        return nullptr;
    }
    return faceSetNode(points, faces, normals, colors, uvs, convex, solid, creaseAngle);
}

const WrlNode *
_WrlGeometryNodeExporter::elevationGridNode(Geometry *geometry)
{
    ElevationGridSurface *grid = dynamic_cast<ElevationGridSurface *>(geometry);
    _WrlNodeBuilder builder("ElevationGrid", omittingDefaults);
    builder.addNode("color", valuesNode("Color", "color", numbersOf(grid->getColors())));
    builder.addNode("normal", valuesNode("Normal", "vector", numbersOf(grid->getNormals())));
    builder.addNode("texCoord", valuesNode("TextureCoordinate", "point", numbersOf(grid->getTextureCoordinates())));
    builder.addNumbers("height", grid->getHeights());
    builder.addBoolean("ccw", grid->isCcw());
    builder.addBoolean("colorPerVertex", grid->isColorPerVertex());
    builder.addNumber("creaseAngle", grid->getCreaseAngle());
    builder.addBoolean("normalPerVertex", grid->isNormalPerVertex());
    builder.addBoolean("solid", grid->isSolid());
    builder.addValue("xDimension", WrlFieldValue::ofNumber(WRL_SFINT32, grid->getXDimension()));
    builder.addNumber("xSpacing", grid->getXSpacing());
    builder.addValue("zDimension", WrlFieldValue::ofNumber(WRL_SFINT32, grid->getZDimension()));
    builder.addNumber("zSpacing", grid->getZSpacing());
    return builder.build(nodes);
}

const WrlNode *
_WrlGeometryNodeExporter::extrusionNode(Geometry *geometry)
{
    ExtrusionSurface *extrusion = dynamic_cast<ExtrusionSurface *>(geometry);
    java::ArrayList<double> orientation;
    for ( long i = 0; i < extrusion->getOrientationAxes().size(); i++ ) {
        const Vector3Dd &axis = extrusion->getOrientationAxes().get(i);
        orientation.add(axis.x());
        orientation.add(axis.y());
        orientation.add(axis.z());
        orientation.add(extrusion->getOrientationAngles().get(i));
    }
    _WrlNodeBuilder builder("Extrusion", omittingDefaults);
    builder.addBoolean("beginCap", extrusion->hasBeginCap());
    builder.addBoolean("ccw", extrusion->isCcw());
    builder.addBoolean("convex", extrusion->isConvex());
    builder.addNumber("creaseAngle", extrusion->getCreaseAngle());
    builder.addNumbers("crossSection", numbersOf(extrusion->getCrossSection()));
    builder.addBoolean("endCap", extrusion->hasEndCap());
    builder.addNumbers("orientation", orientation);
    builder.addNumbers("scale", numbersOf(extrusion->getScales()));
    builder.addBoolean("solid", extrusion->isSolid());
    builder.addNumbers("spine", numbersOf(extrusion->getSpine()));
    return builder.build(nodes);
}

/// The polygons of the geometry through the map, without attributes; a reflection reverses them
const WrlNode *
_WrlGeometryNodeExporter::polygonsNode(Geometry *geometry, const Matrix4x4d &map)
{
    java::ArrayList<Vector3Dd> points;
    java::ArrayList<java::ArrayList<int> > faces;
    bool closed = false;
    if ( !polygonsOf(geometry, &points, &faces, &closed) ) {
        return nullptr;
    }
    bool reversed = map.determinant() < 0.0;
    bool triangles = true;
    for ( long f = 0; f < faces.size(); f++ ) {
        triangles = triangles && faces.get(f).size() == 3;
        if ( reversed ) {
            java::ArrayList<int> face;
            for ( long k = faces.get(f).size() - 1; k >= 0; k-- ) {
                face.add(faces.get(f).get(k));
            }
            faces.set(f, face);
        }
    }
    return faceSetNode(numbersOf(mapped(points, map)), faces, java::ArrayList<double>(),
        java::ArrayList<double>(), java::ArrayList<double>(), triangles, closed, 0.0);
}

//= Polygons ==================================================================

/**
The polygons of a geometry, counterclockwise seen from outside: those of
a mesh, else of its boundary representation, else its triangles.
@param closed true for the boundary of a volume
@return false when it has none
*/
bool
_WrlGeometryNodeExporter::polygonsOf(Geometry *geometry, java::ArrayList<Vector3Dd> *points,
    java::ArrayList<java::ArrayList<int> > *faces, bool *closed)
{
    TriangleMesh *triangles = dynamic_cast<TriangleMesh *>(geometry);
    QuadMesh *quads = dynamic_cast<QuadMesh *>(geometry);
    PolygonMesh *polygons = dynamic_cast<PolygonMesh *>(geometry);
    PolygonalSurface *surface = dynamic_cast<PolygonalSurface *>(geometry);
    Volume *volume = dynamic_cast<Volume *>(geometry);
    *closed = volume != nullptr;
    if ( triangles != nullptr || quads != nullptr ) {
        const java::ArrayList<double> &positions = triangles != nullptr ? triangles->getVertexPositionsView() :
            quads->getVertexPositions();
        int corners = triangles != nullptr ? 3 : 4;
        const java::ArrayList<int> &indexes = triangles != nullptr ? triangles->getTriangleIndexesView() :
            quads->getQuadIndices();
        for ( long i = 0; i + 2 < positions.size(); i += 3 ) {
            points->add(Vector3Dd(positions.get(i), positions.get(i + 1), positions.get(i + 2)));
        }
        for ( long i = 0; i + corners <= indexes.size(); i += corners ) {
            java::ArrayList<int> face;
            for ( int k = 0; k < corners; k++ ) {
                face.add(indexes.get(i + k));
            }
            faces->add(face);
        }
    } else if ( polygons != nullptr ) {
        for ( int v = 0; v < polygons->getVertexCount(); v++ ) {
            points->add(polygons->getPosition(v));
        }
        for ( int f = 0; f < polygons->getFaceCount(); f++ ) {
            faces->add(polygons->getFace(f));
        }
    } else if ( surface != nullptr || volume != nullptr ) {
        PolyhedralBoundedSolid *solid = surface != nullptr ? surface->exportToPolyhedralBoundedSolid() :
            volume->exportToPolyhedralBoundedSolid();
        if ( solid != nullptr ) {
            addBrepPolygons(solid, points, faces);
        }
        if ( solid != geometry ) {
            delete solid;
        }
    } else {
        TriangleMeshGroup group;
        if ( GeometryTriangulator::exportToTriangleMeshGroup(geometry, group) ) {
            for ( long m = 0; m < group.getMeshes().size(); m++ ) {
                java::ArrayList<java::ArrayList<int> > meshFaces;
                java::ArrayList<Vector3Dd> meshPoints;
                bool meshClosed = false;
                polygonsOf(&group.getMeshes().get(m), &meshPoints, &meshFaces, &meshClosed);
                int offset = (int)points->size();
                points->addAll(meshPoints);
                for ( long f = 0; f < meshFaces.size(); f++ ) {
                    java::ArrayList<int> face;
                    for ( long k = 0; k < meshFaces.get(f).size(); k++ ) {
                        face.add(offset + meshFaces.get(f).get(k));
                    }
                    faces->add(face);
                }
            }
        }
    }
    return faces->size() > 0;
}

int
_WrlGeometryNodeExporter::indexOf(const _PolyhedralBoundedSolidVertex *vertex, java::ArrayList<Vector3Dd> *points,
    java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexes)
{
    const int *known = indexes->get(vertex);
    if ( known != nullptr ) {
        return *known;
    }
    int index = (int)points->size();
    points->add(vertex->position);
    indexes->put(vertex, index);
    return index;
}

/**
One polygon per face with one loop. A face with holes is triangulated in
its plane, since an IndexedFaceSet has no holes. Faces without area (the
wires and points of curves) are left out.
*/
void
_WrlGeometryNodeExporter::addBrepPolygons(PolyhedralBoundedSolid *solid, java::ArrayList<Vector3Dd> *points,
    java::ArrayList<java::ArrayList<int> > *faces)
{
    java::HashMap<const _PolyhedralBoundedSolidVertex *, int> indexes;
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace *face = solid->getPolygonsList().get(i);
        if ( face->boundariesList.size() == 0 || !face->hasContainingPlane() ) {
            continue;
        }
        if ( face->boundariesList.size() > 1 ) {
            addTriangulatedFace(face, points, faces, &indexes);
            continue;
        }
        _PolyhedralBoundedSolidHalfEdge *start = face->boundariesList.get(0)->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge *current = start;
        java::ArrayList<int> polygon;
        do {
            if ( current == nullptr || current->startingVertex == nullptr ) {
                polygon.clear();
                break;
            }
            polygon.add(indexOf(current->startingVertex, points, &indexes));
            current = current->next();
        } while ( current != start );
        if ( polygon.size() >= 3 ) {
            faces->add(polygon);
        }
    }
}

void
_WrlGeometryNodeExporter::addTriangulatedFace(_PolyhedralBoundedSolidFace *face, java::ArrayList<Vector3Dd> *points,
    java::ArrayList<java::ArrayList<int> > *faces,
    java::HashMap<const _PolyhedralBoundedSolidVertex *, int> *indexes)
{
    // A basis of the plane with u x v = n, so that counterclockwise triangles in (u, v) face outside
    Vector3Dd n = face->getContainingPlane()->getNormal().normalized();
    Vector3Dd reference = std::fabs(n.x()) <= std::fabs(n.y()) && std::fabs(n.x()) <= std::fabs(n.z()) ?
        Vector3Dd(1, 0, 0) : (std::fabs(n.y()) <= std::fabs(n.z()) ? Vector3Dd(0, 1, 0) : Vector3Dd(0, 0, 1));
    Vector3Dd u = reference.crossProduct(n).normalized();
    Vector3Dd v = n.crossProduct(u);
    Vector3Dd origin = face->boundariesList.get(0)->boundaryStartHalfEdge->startingVertex->position;

    Polygon2D polygon;
    java::ArrayList<int> ids;
    for ( long l = 0; l < face->boundariesList.size(); l++ ) {
        if ( l > 0 ) {
            polygon.nextLoop();
        }
        _PolyhedralBoundedSolidHalfEdge *start = face->boundariesList.get(l)->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge *current = start;
        do {
            if ( current == nullptr || current->startingVertex == nullptr ) {
                return;
            }
            Vector3Dd d = current->startingVertex->position.subtract(origin);
            polygon.addVertex(d.dotProduct(u), d.dotProduct(v));
            ids.add(indexOf(current->startingVertex, points, indexes));
            current = current->next();
        } while ( current != start );
    }
    MonotoneDecompositionTriangulator triangulator;
    PolygonTriangulation triangulation = triangulator.triangulate(polygon);
    for ( long k = triangulation.getInputVertexCount(); k < triangulation.getVertexCount(); k++ ) {
        const Vector2Dd &added = triangulation.getVertex(k);
        ids.add((int)points->size());
        points->add(origin.add(u.multiply(added.x)).add(v.multiply(added.y)));
    }
    for ( long t = 0; t < triangulation.getTriangleCount(); t++ ) {
        java::ArrayList<int> triangle;
        for ( int corner = 0; corner < 3; corner++ ) {
            triangle.add(ids.get(triangulation.getTriangleVertexIndex(t, corner)));
        }
        faces->add(triangle);
    }
}

//= Geometry ==================================================================

const WrlNode *
_WrlGeometryNodeExporter::exportGeometry(Geometry *geometry, Matrix4x4d *local,
    java::ArrayList<java::String> *losses)
{
    *local = Matrix4x4d();
    Sphere *sphere = dynamic_cast<Sphere *>(geometry);
    Box *box = dynamic_cast<Box *>(geometry);
    Cone *cone = dynamic_cast<Cone *>(geometry);
    if ( sphere != nullptr ) {
        // As WrlSceneImporter: poles from Z to Y, meridians from +X to -Z
        *local = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().axisRotation(M_PI / 2.0, Vector3Dd(0, 0, 1)));
        _WrlNodeBuilder builder("Sphere", omittingDefaults);
        builder.addNumber("radius", sphere->getRadius());
        return builder.build(nodes);
    }
    if ( box != nullptr ) {
        // A VRML Box is centred on the origin
        *local = Matrix4x4d().translation(box->getCenter().multiply(-1.0));
        _WrlNodeBuilder builder("Box", omittingDefaults);
        builder.addVector("size", box->getSize());
        return builder.build(nodes);
    }
    bool cylinder = cone != nullptr && cone->getBottomRadius() > 0.0 &&
        cone->getTopRadius() == cone->getBottomRadius();
    bool pointed = cone != nullptr && cone->getBottomRadius() > 0.0 && cone->getTopRadius() == 0.0;
    if ( cylinder || pointed ) {
        // As WrlSceneImporter: VITRAL's Cone stands on z = 0 along +Z, VRML's is centred along +Y
        *local = Matrix4x4d().axisRotation(-M_PI / 2.0, Vector3Dd(1, 0, 0))
            .multiply(Matrix4x4d().translation(0, 0, -cone->getHeight() / 2.0));
        _WrlNodeBuilder builder(cylinder ? "Cylinder" : "Cone", omittingDefaults);
        builder.addNumber(cylinder ? "radius" : "bottomRadius", cone->getBottomRadius());
        builder.addNumber("height", cone->getHeight());
        builder.addBoolean("side", cone->hasSide());
        builder.addBoolean("bottom", cone->hasBottom());
        if ( cylinder ) {
            builder.addBoolean("top", cone->hasTop());
        }
        return builder.build(nodes);
    }
    const WrlNode *mesh = meshNode(geometry);
    if ( mesh != nullptr ) {
        return mesh;
    }
    if ( dynamic_cast<ElevationGridSurface *>(geometry) != nullptr ) {
        return elevationGridNode(geometry);
    }
    if ( dynamic_cast<ExtrusionSurface *>(geometry) != nullptr ) {
        return extrusionNode(geometry);
    }
    PolylineSet *lines = dynamic_cast<PolylineSet *>(geometry);
    if ( lines != nullptr ) {
        return lineSetNode(lines->getPoints(), lines->getPolylines(), lines->getColors(), lines->isColorPerVertex());
    }
    PointCloud *cloud = dynamic_cast<PointCloud *>(geometry);
    if ( cloud != nullptr ) {
        return pointSetNode(cloud->getPoints(), cloud->getColors());
    }
    const WrlNode *polygons = polygonsNode(geometry, Matrix4x4d());
    losses->add(polygons != nullptr ?
        java::String(cone != nullptr ? "a truncated Cone" : "a geometry with no VRML node") +
            " is written as an IndexedFaceSet of its polygons" :
        java::String("a geometry with no VRML node and no polygons is left out"));
    return polygons;
}

const WrlNode *
_WrlGeometryNodeExporter::exportPlaced(Geometry *geometry, const Matrix4x4d &placement)
{
    PolylineSet *lines = dynamic_cast<PolylineSet *>(geometry);
    if ( lines != nullptr ) {
        return lineSetNode(mapped(lines->getPoints(), placement), lines->getPolylines(), lines->getColors(),
            lines->isColorPerVertex());
    }
    PointCloud *cloud = dynamic_cast<PointCloud *>(geometry);
    if ( cloud != nullptr ) {
        return pointSetNode(mapped(cloud->getPoints(), placement), cloud->getColors());
    }
    return polygonsNode(geometry, placement);
}
