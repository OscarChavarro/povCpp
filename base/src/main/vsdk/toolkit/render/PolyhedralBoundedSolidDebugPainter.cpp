//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"
#include "vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"

constexpr double PolyhedralBoundedSolidDebugPainter::WIREFRAME_DEPTH_BIAS;
constexpr double PolyhedralBoundedSolidDebugPainter::POINTS_DEPTH_BIAS;
constexpr double PolyhedralBoundedSolidDebugPainter::HIGHLIGHT_DEPTH_BIAS;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::MARKED_EDGE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::VERTEX_POINT_SIZE;
constexpr double PolyhedralBoundedSolidDebugPainter::MARKED_VERTEX_POINT_SIZE;
constexpr double PolyhedralBoundedSolidDebugPainter::NORMAL_LINE_LENGTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::NORMAL_COLOR(1, 1, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::DEGENERATE_FACE_LINE_WIDTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::DEGENERATE_FACE_COLOR(1, 1, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::SELECTED_FACE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::FACE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_ARROW_SIZE;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_ARROW_CURVE_OFFSET;
const ColorRgb PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_COLOR(0, 0, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::HIDDEN_EDGE_LINE_WIDTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_COLOR(1, 0, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::CONTOUR_EDGE_LINE_WIDTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_COLOR(0.8, 0, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::VISIBLE_EDGE_LINE_WIDTH;
constexpr double PolyhedralBoundedSolidDebugPainter::EDGE_FACE_NORMAL_LENGTH;
const ColorRgb PolyhedralBoundedSolidDebugPainter::EDGE_FACE1_NORMAL_COLOR(1, 1, 0);
const ColorRgb PolyhedralBoundedSolidDebugPainter::EDGE_FACE2_NORMAL_COLOR(0, 1, 1);
constexpr int PolyhedralBoundedSolidDebugPainter::EDGE_SAMPLES;
const ColorRgb PolyhedralBoundedSolidDebugPainter::VISIBLE_SAMPLE_COLOR(0, 1, 0);
constexpr double PolyhedralBoundedSolidDebugPainter::VISIBLE_SAMPLE_SIZE;
const ColorRgb PolyhedralBoundedSolidDebugPainter::HIDDEN_SAMPLE_COLOR(0, 0, 1);
constexpr double PolyhedralBoundedSolidDebugPainter::HIDDEN_SAMPLE_SIZE;

void PolyhedralBoundedSolidDebugPainter::paint(Gizmo3DDrawList* out,
    PolyhedralBoundedSolid* solid, const RendererConfiguration* quality)
{
    if ( out == nullptr || solid == nullptr || quality == nullptr ) {
        return;
    }
    if ( quality->isWiresSet() ) {
        paintEdges(out, solid);
    }
    if ( quality->isPointsSet() ) {
        paintVertices(out, solid);
    }
    if ( quality->isNormalsSet() ) {
        paintVertexNormals(out, solid);
    }
    if ( quality->isBoundingVolumeSet() ) {
        double* minmax = solid->getMinMax();
        BoundingBoxPainter::paintEdges(out, minmax,
            quality->getBoundingVolumeColor(), HIGHLIGHT_DEPTH_BIAS);
        delete[] minmax;
    }
    if ( quality->isSelectionCornersSet() ) {
        double* minmax = solid->getMinMax();
        BoundingBoxPainter::paintSelectionCorners(out, minmax,
            HIGHLIGHT_DEPTH_BIAS);
        delete[] minmax;
    }
    paintDegenerateFaces(out, solid);
}

void PolyhedralBoundedSolidDebugPainter::paintEdges(Gizmo3DDrawList* out,
    PolyhedralBoundedSolid* solid)
{
    for ( long i = 0; i < solid->getEdgesList().size(); i++ ) {
        _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(i);
        if ( edge->rightHalf == nullptr || edge->leftHalf == nullptr ) {
            continue;
        }
        if ( edge->rightHalf->startingVertex == nullptr ||
             edge->leftHalf->startingVertex == nullptr ) {
            continue;
        }
        const Vector3Dd& start = edge->rightHalf->startingVertex->position;
        const Vector3Dd& end = edge->leftHalf->startingVertex->position;
        const ColorRgb& c = edge->debugColor;
        bool white = c.r() >= 1 - VSDK::EPSILON &&
            c.g() >= 1 - VSDK::EPSILON && c.b() >= 1 - VSDK::EPSILON;
        out->addSegment(start, end, c,
            white ? EDGE_LINE_WIDTH : MARKED_EDGE_LINE_WIDTH,
            WIREFRAME_DEPTH_BIAS);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintVertices(Gizmo3DDrawList* out,
    PolyhedralBoundedSolid* solid)
{
    for ( long i = 0; i < solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* vertex =
            solid->getVerticesList().get(i);
        const ColorRgb& c = vertex->debugColor;
        bool red = c.r() >= 1 - VSDK::EPSILON && c.g() <= VSDK::EPSILON &&
            c.b() <= VSDK::EPSILON;
        out->addPoint(vertex->position, c,
            red ? VERTEX_POINT_SIZE : MARKED_VERTEX_POINT_SIZE,
            POINTS_DEPTH_BIAS);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintVertexNormals(
    Gizmo3DDrawList* out, PolyhedralBoundedSolid* solid)
{
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        InfinitePlane* plane = face->getContainingPlane();
        if ( plane == nullptr ) {
            continue;
        }
        Vector3Dd normal = plane->getNormal().normalized();
        delete plane;

        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(j);
            if ( loop == nullptr || loop->boundaryStartHalfEdge == nullptr ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge* start = he;
            do {
                he = he->next();
                if ( he == nullptr ) {
                    break;
                }
                const Vector3Dd& p = he->startingVertex->position;
                out->addSegment(
                    p.add(normal.multiply(NORMAL_LINE_LENGTH / 100.0)),
                    p.add(normal.multiply(NORMAL_LINE_LENGTH)),
                    NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
            } while ( he != start );
        }
    }
}

bool PolyhedralBoundedSolidDebugPainter::isDrawnAsBoundaryOnly(
    _PolyhedralBoundedSolidFace* face)
{
    return _PolyhedralBoundedSolidFaceValidator::isSurfaceDegenerate(face);
}

void PolyhedralBoundedSolidDebugPainter::paintDegenerateFaces(
    Gizmo3DDrawList* out, PolyhedralBoundedSolid* solid)
{
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        if ( isDrawnAsBoundaryOnly(face) ) {
            paintFaceBoundary(out, face);
        }
    }
}

void PolyhedralBoundedSolidDebugPainter::paintFaceBoundary(
    Gizmo3DDrawList* out, _PolyhedralBoundedSolidFace* face)
{
    if ( face == nullptr ) {
        return;
    }
    for ( long j = 0; j < face->boundariesList.size(); j++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(j);
        if ( loop == nullptr || loop->boundaryStartHalfEdge == nullptr ) {
            continue;
        }
        _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* start = he;
        do {
            _PolyhedralBoundedSolidHalfEdge* next = he->next();
            if ( next == nullptr ) {
                break;
            }
            out->addSegment(he->startingVertex->position,
                next->startingVertex->position, DEGENERATE_FACE_COLOR,
                DEGENERATE_FACE_LINE_WIDTH, HIGHLIGHT_DEPTH_BIAS);
            he = next;
        } while ( he != start );
    }
}

ColorRgb PolyhedralBoundedSolidDebugPainter::colorForFaceIndex(int index)
{
    switch ( index % 8 ) {
      case 0: return ColorRgb(1, 0, 0);
      case 1: return ColorRgb(0, 1, 0);
      case 2: return ColorRgb(0, 0, 1);
      case 3: return ColorRgb(0, 1, 1);
      case 4: return ColorRgb(1, 0, 1);
      case 5: return ColorRgb(0.5, 0, 0);
      case 6: return ColorRgb(0, 0.5, 0);
      default: return ColorRgb(0.6, 0.5, 0.4);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintFaceBoundaries(
    Gizmo3DDrawList* out, PolyhedralBoundedSolid* solid, int faceIndex)
{
    if ( solid == nullptr || faceIndex < -1 ) {
        return;
    }
    for ( long i = 0; i < solid->getPolygonsList().size(); i++ ) {
        if ( faceIndex > -1 && i != faceIndex ) {
            continue;
        }
        _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
        double width = (i == faceIndex) ? SELECTED_FACE_LINE_WIDTH :
            FACE_LINE_WIDTH;
        ColorRgb color = colorForFaceIndex((int)i);

        for ( long j = 0; j < face->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(j);
            if ( loop == nullptr || loop->boundaryStartHalfEdge == nullptr ) {
                continue;
            }
            _PolyhedralBoundedSolidHalfEdge* he = loop->boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge* start = he;
            do {
                _PolyhedralBoundedSolidHalfEdge* next = he->next();
                if ( next == nullptr ) {
                    break;
                }
                addHalfEdgeArrow(out, he, next, j == 0 ? 1.0 : -1.0,
                    color, width);
                he = next;
            } while ( he != start );
        }
    }
}

/**
Adds the arrow from the start of a half edge to the start of the next
one, curved over the plane of the half edge and the next two vertices
(or of the face, when those are aligned); a straight segment when there
is no such plane.
*/
void PolyhedralBoundedSolidDebugPainter::addHalfEdgeArrow(
    Gizmo3DDrawList* out, _PolyhedralBoundedSolidHalfEdge* he,
    _PolyhedralBoundedSolidHalfEdge* next, double invert,
    const ColorRgb& color, double width)
{
    if ( he->startingVertex == nullptr || next->startingVertex == nullptr ) {
        return;
    }
    Vector3Dd startPoint = he->startingVertex->position;
    Vector3Dd endPoint = next->startingVertex->position;
    _PolyhedralBoundedSolidHalfEdge* nextNext = next->next();

    if ( nextNext == nullptr || nextNext->startingVertex == nullptr ) {
        out->addSegment(startPoint, endPoint, color, width,
            HIGHLIGHT_DEPTH_BIAS);
        return;
    }
    Vector3Dd thirdPoint = nextNext->startingVertex->position;
    Vector3Dd a = endPoint.subtract(startPoint);
    Vector3Dd b = thirdPoint.subtract(startPoint);
    if ( a.length() <= VSDK::EPSILON || b.length() <= VSDK::EPSILON ) {
        out->addSegment(startPoint, endPoint, color, width,
            HIGHLIGHT_DEPTH_BIAS);
        return;
    }

    Vector3Dd planeNormal = a.normalized().crossProduct(b.normalized());
    if ( planeNormal.length() <= VSDK::EPSILON ) {
        InfinitePlane* containingPlane = he->parentLoop != nullptr &&
            he->parentLoop->parentFace != nullptr
            ? he->parentLoop->parentFace->getContainingPlane()
            : nullptr;
        if ( containingPlane == nullptr ||
             containingPlane->getNormal().length() <= VSDK::EPSILON ) {
            delete containingPlane;
            out->addSegment(startPoint, endPoint, color, width,
                HIGHLIGHT_DEPTH_BIAS);
            return;
        }
        planeNormal = containingPlane->getNormal();
        delete containingPlane;
    }

    java::ArrayList<Vector3Dd> segments =
        CurvedArrowOverPlaneBuilder::buildSegments(startPoint, endPoint,
            planeNormal.normalized(), invert, EDGE_ARROW_SIZE,
            EDGE_ARROW_CURVE_OFFSET);

    for ( long i = 0; i + 1 < segments.size(); i += 2 ) {
        out->addSegment(segments.get(i), segments.get(i + 1), color, width,
            HIGHLIGHT_DEPTH_BIAS);
    }
}

void PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(
    Gizmo3DDrawList* out, PolyhedralBoundedSolid* solid,
    const Camera* camera, int edgeIndex)
{
    for ( long i = 0; edgeIndex >= -1 && i < solid->getEdgesList().size();
          i++ ) {
        if ( i != edgeIndex && edgeIndex > -1 ) {
            continue;
        }

        _PolyhedralBoundedSolidEdge* edge = solid->getEdgesList().get(i);
        if ( edge->leftHalf == nullptr || edge->rightHalf == nullptr ) {
            continue;
        }
        if ( edge->rightHalf->startingVertex == nullptr ||
             edge->leftHalf->startingVertex == nullptr ) {
            continue;
        }
        Vector3Dd start = edge->rightHalf->startingVertex->position;
        Vector3Dd end = edge->leftHalf->startingVertex->position;
        _PolyhedralBoundedSolidFace* face1 =
            edge->leftHalf->parentLoop->parentFace;
        _PolyhedralBoundedSolidFace* face2 =
            edge->rightHalf->parentLoop->parentFace;

        ColorRgb color = VISIBLE_EDGE_COLOR;
        double width = VISIBLE_EDGE_LINE_WIDTH;
        bool visible = true;
        if ( camera != nullptr ) {
            bool f1 = HiddenLineRenderer::isFaceVisibleFromCamera(face1,
                camera) >= 0;
            bool f2 = HiddenLineRenderer::isFaceVisibleFromCamera(face2,
                camera) >= 0;
            if ( !f1 && !f2 ) {
                color = HIDDEN_EDGE_COLOR;
                width = HIDDEN_EDGE_LINE_WIDTH;
                visible = false;
            }
            else if ( f1 != f2 ) {
                color = CONTOUR_EDGE_COLOR;
                width = CONTOUR_EDGE_LINE_WIDTH;
            }
        }
        out->addSegment(start, end, color, width, HIGHLIGHT_DEPTH_BIAS);

        if ( edgeIndex > -1 && camera != nullptr ) {
            Vector3Dd middle = start.add(end).multiply(0.5);
            // C++ port note: the planes returned are owned by the caller
            Vector3Dd n1 = face1->containingPlaneNormal();
            Vector3Dd n2 = face2->containingPlaneNormal();
            out->addSegment(middle,
                middle.add(n1.multiply(EDGE_FACE_NORMAL_LENGTH)),
                EDGE_FACE1_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);
            out->addSegment(middle,
                middle.add(n2.multiply(EDGE_FACE_NORMAL_LENGTH)),
                EDGE_FACE2_NORMAL_COLOR, 1.0, HIGHLIGHT_DEPTH_BIAS);

            Vector3Dd d = end.subtract(start);
            double length = d.length();
            if ( visible && length > VSDK::EPSILON ) {
                d = d.normalized();
                for ( double t = VSDK::EPSILON; t < length;
                      t += (length / EDGE_SAMPLES) ) {
                    Vector3Dd p = start.add(d.multiply(t));
                    int qi = solid->computeQuantitativeInvisibility(
                        camera->getPosition(), p);
                    if ( qi == 0 ) {
                        out->addPoint(p, VISIBLE_SAMPLE_COLOR,
                            VISIBLE_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                    }
                    else {
                        out->addPoint(p, HIDDEN_SAMPLE_COLOR,
                            HIDDEN_SAMPLE_SIZE, HIGHLIGHT_DEPTH_BIAS);
                    }
                }
            }
        }
    }
}
