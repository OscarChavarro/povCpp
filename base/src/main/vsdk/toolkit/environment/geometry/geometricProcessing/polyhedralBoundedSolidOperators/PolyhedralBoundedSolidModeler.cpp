#include "vsdk/toolkit/common/statistics/PolyhedralBoundedSolidStatistics.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

namespace {

// Weld tolerance for glyph/poly-line simplification, expressed as a
// fraction of the contour bounding-box diagonal.
const double GLYPH_WELD_RELATIVE_FACTOR = 1.0e-2;

class BoundaryRepresentationFromCurveBuildState {
public:
    PolyhedralBoundedSolid* solid;
    bool firstLoop;
    bool beginningOfLoop;
    int nextVertexId;
    int lastLoopStartVertexId;
    int nextFaceId;
    Vector3Dd firstPointInLoop;
    Vector3Dd lastAcceptedPoint;
    bool hasLastAcceptedPoint;
    double weldEpsilon;
    int verticesInCurrentLoop;

    BoundaryRepresentationFromCurveBuildState()
        : solid(new PolyhedralBoundedSolid()), firstLoop(true),
          beginningOfLoop(true), nextVertexId(1), lastLoopStartVertexId(1),
          nextFaceId(1), hasLastAcceptedPoint(false),
          weldEpsilon(PolyhedralBoundedSolidNumericPolicy::BREP_BIG_EPSILON),
          verticesInCurrentLoop(0)
    {
    }
};

double distance(const Vector3Dd& a, const Vector3Dd& b)
{
    return a.subtract(b).length();
}

void findWireSweepEnds(PolyhedralBoundedSolid* solid,
                       _PolyhedralBoundedSolidHalfEdge** outFirst,
                       _PolyhedralBoundedSolidHalfEdge** outLast)
{
    _PolyhedralBoundedSolidHalfEdge* first;
    _PolyhedralBoundedSolidHalfEdge* last;

    first = solid->getPolygonsList().get(0)->boundariesList.get(0)
        ->boundaryStartHalfEdge;
    while ( first->parentEdge != first->next()->parentEdge ) {
        first = first->next();
    }
    last = first->next();
    while ( last->parentEdge != last->next()->parentEdge ) {
        last = last->next();
    }
    *outFirst = first;
    *outLast = last;
}

bool isOnXAxis(const Vector3Dd& p, double tolerance)
{
    return std::fabs(p.y()) <= tolerance && std::fabs(p.z()) <= tolerance;
}

void collapseFaceToAxisVertex(_PolyhedralBoundedSolidFace* face, double x)
{
    if ( face == nullptr ) {
        return;
    }

    int i;
    for ( i = 0; i < face->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(i);
        _PolyhedralBoundedSolidHalfEdge* start = loop->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* he = start;
        if ( he == nullptr ) {
            continue;
        }
        do {
            he->startingVertex->position = Vector3Dd(x, 0.0, 0.0);
            he = he->next();
        } while ( he != nullptr && he != start );
    }
}

bool isBreakMarker(ParametricCurve* curve, int segmentIndex)
{
    return curve->getPointType(segmentIndex) == ParametricCurve::BREAK;
}

java::ArrayList<Vector3Dd> sampleCurveSegment(ParametricCurve* curve,
                                              int segmentIndex)
{
    // Approximate one parametric segment as a polyLine.
    return curve->calculatePoints(segmentIndex, false);
}

void startLoopWithSeedPoint(BoundaryRepresentationFromCurveBuildState& state,
                            const Vector3Dd& point)
{
    state.beginningOfLoop = false;
    if ( state.firstLoop ) {
        // [MANT1988] 12.2: first contour starts with MVFS.
        PolyhedralBoundedSolidEulerOperators::mvfs(state.solid, point,
            state.nextVertexId, state.nextFaceId);
        state.nextVertexId++;
        state.nextFaceId++;
    }
    else {
        // Additional contours are connected and converted into rings.
        PolyhedralBoundedSolidEulerOperators::smev(state.solid, 1,
            state.nextVertexId-1, state.nextVertexId, point);
        state.nextVertexId++;
        PolyhedralBoundedSolidEulerOperators::kemr(state.solid, 1, 1,
            state.nextVertexId-2, state.nextVertexId-1,
            state.nextVertexId-1, state.nextVertexId-2);
        state.lastLoopStartVertexId = state.nextVertexId-1;
    }

    state.firstPointInLoop = point;
    state.lastAcceptedPoint = point;
    state.hasLastAcceptedPoint = true;
    state.verticesInCurrentLoop = 1;
}

bool shouldAcceptPolyLinePoint(
    const BoundaryRepresentationFromCurveBuildState& state,
    const Vector3Dd& point)
{
    return distance(point, state.lastAcceptedPoint) > state.weldEpsilon &&
        distance(point, state.firstPointInLoop) > state.weldEpsilon;
}

void appendPointToCurrentLoop(BoundaryRepresentationFromCurveBuildState& state,
                              const Vector3Dd& point)
{
    PolyhedralBoundedSolidEulerOperators::smev(state.solid, 1,
        state.nextVertexId-1, state.nextVertexId, point);
    state.nextVertexId++;
    state.lastAcceptedPoint = point;
    state.hasLastAcceptedPoint = true;
    state.verticesInCurrentLoop++;
}

void processSampledSegment(BoundaryRepresentationFromCurveBuildState& state,
                           const java::ArrayList<Vector3Dd>& polyline)
{
    int j;
    for ( j = 0; j < polyline.size(); j++ ) {
        Vector3Dd point = polyline.get(j);
        if ( state.beginningOfLoop ) {
            startLoopWithSeedPoint(state, point);
        }
        else if ( shouldAcceptPolyLinePoint(state, point) ) {
            appendPointToCurrentLoop(state, point);
        }
    }
}

void closeLoopWithMef(BoundaryRepresentationFromCurveBuildState& state)
{
    if ( state.verticesInCurrentLoop < 3 ) {
        Logger::reportMessage(java::String(), Logger::WARNING,
            "closeLoopWithMef",
            java::String("Degenerate glyph loop with ") +
            java::String::valueOf(state.verticesInCurrentLoop) +
            " distinct vertices after welding; result may be invalid.");
    }

    // [MANT1988] 12.2: close current wire by creating the face boundary.
    PolyhedralBoundedSolidEulerOperators::mef(state.solid, 1, 1,
        state.lastLoopStartVertexId, state.lastLoopStartVertexId+1,
        state.nextVertexId-1, state.nextVertexId-2, state.nextFaceId);
    state.nextFaceId++;

    if ( !state.firstLoop ) {
        // For inner contours, merge ring into the first face.
        PolyhedralBoundedSolidEulerOperators::kfmrh(state.solid, 2,
            state.nextFaceId-1);
    }
    state.firstLoop = false;
    state.beginningOfLoop = true;
    state.hasLastAcceptedPoint = false;
    state.verticesInCurrentLoop = 0;
}

}

void PolyhedralBoundedSolidModeler::applyTransformation(
    PolyhedralBoundedSolid* solid, const Matrix4x4d& transformation)
{
    if ( solid == nullptr ) {
        Logger::reportMessage("PolyhedralBoundedSolidModeler",
            Logger::WARNING, "applyTransformation",
            "Null solid given, transformation ignored.");
        return;
    }
    int i;
    for ( i = 0; i < solid->getVerticesList().size(); i++ ) {
        _PolyhedralBoundedSolidVertex* vertex =
            solid->getVerticesList().get(i);
        vertex->position = transformation.multiply(vertex->position);
    }
}

void PolyhedralBoundedSolidModeler::rotationalSweepExtrudeWireAroundXAxis(
    PolyhedralBoundedSolid* solid, int numberOfFaces)
{
    if ( solid == nullptr || solid->getPolygonsList().size() < 1 ||
         numberOfFaces < 3 ) {
        return;
    }

    _PolyhedralBoundedSolidHalfEdge* first;
    _PolyhedralBoundedSolidHalfEdge* last;
    findWireSweepEnds(solid, &first, &last);
    _PolyhedralBoundedSolidFace* headf = solid->getPolygonsList().get(0);

    double axisTolerance = VSDK::EPSILON * 100.0;
    Vector3Dd firstEndpointPosition(first->next()->startingVertex->position);
    Vector3Dd lastEndpointPosition(last->next()->startingVertex->position);
    bool firstEndpointOnAxis = isOnXAxis(firstEndpointPosition,
        axisTolerance);
    bool lastEndpointOnAxis = isOnXAxis(lastEndpointPosition,
        axisTolerance);

    _PolyhedralBoundedSolidHalfEdge* cfirst;
    _PolyhedralBoundedSolidHalfEdge* scan = nullptr;
    _PolyhedralBoundedSolidFace* tailf;
    Vector3Dd v;
    Matrix4x4d rotation;

    cfirst = first;
    rotation = rotation.axisRotation((2*M_PI) / numberOfFaces, 1, 0, 0);

    int i;
    for ( i = 0; i < numberOfFaces-1; i++ ) {
        v = rotation.multiply(cfirst->next()->startingVertex->position);
        PolyhedralBoundedSolidEulerOperators::lmev(solid, cfirst->next(),
            cfirst->next(), solid->getMaxVertexId()+1, v);
        scan = cfirst->next();

        while ( scan != last->next() ) {
            v = rotation.multiply(scan->previous()->startingVertex->position);
            PolyhedralBoundedSolidEulerOperators::lmev(solid,
                scan->previous(), scan->previous(),
                solid->getMaxVertexId()+1, v);
            PolyhedralBoundedSolidEulerOperators::lmef(solid,
                scan->previous()->previous(), scan->next(),
                solid->getMaxFaceId()+1);
            scan = (scan->next()->next())->mirrorHalfEdge();
        }
        last = scan;
        cfirst = (cfirst->next()->next())->mirrorHalfEdge();
    }

    tailf = PolyhedralBoundedSolidEulerOperators::lmef(solid, cfirst->next(),
        first->mirrorHalfEdge(), solid->getMaxFaceId()+1);
    while ( cfirst != scan ) {
        PolyhedralBoundedSolidEulerOperators::lmef(solid, cfirst,
            cfirst->next()->next()->next(), solid->getMaxFaceId()+1);
        cfirst = (cfirst->previous())->mirrorHalfEdge()->previous();
    }

    // [MANT1988] 12.2: if a profile endpoint lies on the rotation axis,
    // cap vertices collapse to a single pole instead of leaving a
    // degenerate ring of coincident points. The face of the wire becomes
    // the cap of its last endpoint, and the face that closes the sweep
    // the one of the first.
    if ( firstEndpointOnAxis ) {
        collapseFaceToAxisVertex(tailf, firstEndpointPosition.x());
    }
    if ( lastEndpointOnAxis ) {
        collapseFaceToAxisVertex(headf, lastEndpointPosition.x());
    }
    if ( firstEndpointOnAxis || lastEndpointOnAxis ) {
        PolyhedralBoundedSolidTopologyEditing::maximizeFaces(solid);
    }

    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solid, false);
}

PolyhedralBoundedSolid*
PolyhedralBoundedSolidModeler::createBrepFromParametricCurve(
    ParametricCurve* curve)
{
    int i;
    BoundaryRepresentationFromCurveBuildState state;
    double* minMax = curve->getMinMax();
    double dx;
    double dy;
    double dz;
    double bboxDiagonal;

    if ( minMax == nullptr ) {
        Logger::reportMessage(java::String(), Logger::WARNING,
            "createBrepFromParametricCurve",
            "Glyph bbox unavailable, falling back to BREP_BIG_EPSILON weld.");
    }
    else {
        dx = minMax[3] - minMax[0];
        dy = minMax[4] - minMax[1];
        dz = minMax[5] - minMax[2];
        bboxDiagonal = std::sqrt(dx * dx + dy * dy + dz * dz);
        if ( std::isfinite(bboxDiagonal) && bboxDiagonal > 0.0 ) {
            state.weldEpsilon = std::fmax(
                PolyhedralBoundedSolidNumericPolicy::BREP_BIG_EPSILON,
                GLYPH_WELD_RELATIVE_FACTOR * bboxDiagonal);
        }
        else {
            Logger::reportMessage(java::String(), Logger::WARNING,
                "createBrepFromParametricCurve",
                "Glyph bbox degenerate, falling back to BREP_BIG_EPSILON weld.");
        }
        delete[] minMax;
    }

    for ( i = 1; i < curve->getPointSize(); i++ ) {
        if ( isBreakMarker(curve, i) ) {
            i++;
            closeLoopWithMef(state);
            continue;
        }
        processSampledSegment(state, sampleCurveSegment(curve, i));
    }

    closeLoopWithMef(state);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        state.solid, false);
    return state.solid;
}

/**
Serializes the public set operations and splits: the kernel keeps per-call
state in static fields (Fable5.2Analysis.md Stage F step 3).
*/
java::ReentrantLock* const PolyhedralBoundedSolidModeler::KERNEL_LOCK =
    new java::ReentrantLock();

void PolyhedralBoundedSolidModeler::split(
    PolyhedralBoundedSolid* inSolid,
    const InfinitePlane& inSplittingPlane,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    ReentrantLockGuard guard(*KERNEL_LOCK);
    try {
        _PolyhedralBoundedSolidSplitter::split(inSolid,
            inSplittingPlane, outSolidsAbove, outSolidsBelow);
    }
    catch ( const VSDKFatalException& e ) {
        throw SolidOperationFailedException(
            java::String("Split failed: ") + e.getMessage(), e);
    }
}

/**
Regularized set operation ([MANT1988] Ch. 15) with configurable strict
result validation. The operands are not modified: the operation runs on
structural copies of them ([MANT1988] Sec. 15.8, `scopy`).
*/
PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::setOp(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    ReentrantLockGuard guard(*KERNEL_LOCK);
    PolyhedralBoundedSolid* result;

    PolyhedralBoundedSolidStatistics::recordSetOpCall(op);
    PolyhedralBoundedSolid* copyA =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidA);
    PolyhedralBoundedSolid* copyB =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidB);
    try {
        result = runSetOp(copyA, copyB, op, withDebug, maximizeResultFaces,
            doStrictValidation);
    }
    catch ( ... ) {
        // C++ ownership: the copies are released (Java: garbage collector)
        delete copyA;
        delete copyB;
        throw;
    }
    // C++ ownership: setOp left the result as the only owner of its nodes
    delete copyA;
    delete copyB;
    if ( isEmptyResult(result) &&
         resultCannotBeEmpty(inSolidA, inSolidB, op) ) {
        delete result;
        const java::String* path = getLastSetOpResultPath();
        throw SolidOperationFailedException(
            java::String("Boolean operation lost the solid: op=") +
            operationName(op) + " returned an empty solid but " +
            "the operands prove the result is not empty (path=" +
            (path != nullptr ? *path : java::String("null")) + ")");
    }
    return result;
}

/**
Destructive form of `setOp`: no copies are made and the operands are
consumed ([MANT1988] Sec. 15.8: "the parts of A and B not required in the
final result will remain in the original solids"). After the call the
operands hold fragments and must not be used. The empty-result witness
check is not done, since it needs intact operands.
*/
PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::setOpDestructive(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    ReentrantLockGuard guard(*KERNEL_LOCK);
    PolyhedralBoundedSolidStatistics::recordSetOpCall(op);
    return runSetOp(inSolidA, inSolidB, op, withDebug,
        maximizeResultFaces, doStrictValidation);
}

/**
True for the empty solid a set operation or a split returns when the
regularized result is empty: no faces at all.
*/
bool PolyhedralBoundedSolidModeler::isEmptyResult(PolyhedralBoundedSolid* result)
{
    return result != nullptr && result->getPolygonsList().size() == 0;
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::runSetOp(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    try {
        return _PolyhedralBoundedSolidSetOperator::setOp(inSolidA,
            inSolidB, op, withDebug, maximizeResultFaces,
            doStrictValidation);
    }
    catch ( const VSDKFatalException& e ) {
        const java::String* path = getLastSetOpResultPath();
        throw SolidOperationFailedException(
            java::String("Boolean operation failed: op=") + operationName(op) +
            " (path=" + (path != nullptr ? *path : java::String("null")) +
            "): " + e.getMessage(), e);
    }
}

/**
Witnesses that the regularized result of `op` on the intact operands is
not empty. Only sufficient conditions are used, so false means "could be
empty", never "is empty".
*/
bool PolyhedralBoundedSolidModeler::resultCannotBeEmpty(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    int op)
{
    bool emptyA = inSolidA == nullptr || isEmptyResult(inSolidA);
    bool emptyB = inSolidB == nullptr || isEmptyResult(inSolidB);
    PolyhedralBoundedSolid* copyA = nullptr;
    PolyhedralBoundedSolid* copyB = nullptr;
    bool answer = false;

    if ( op == UNION ) {
        return !emptyA || !emptyB;
    }
    if ( emptyA || (emptyB && op == INTERSECTION) ) {
        return false;
    }
    if ( !emptyB ) {
        // The operation aligned B with A inside the tolerance band
        // before deciding anything; the witnesses are looked for in
        // the same operands, on copies. Judged on the operands as
        // given, a solid that sticks out of the other by one tolerance
        // "proved" that an empty difference was wrong.
        copyA = PolyhedralBoundedSolidStructuralCopy::copy(inSolidA);
        copyB = PolyhedralBoundedSolidStructuralCopy::copy(inSolidB);
        inSolidA = copyA;
        inSolidB = copyB;
        delete _PolyhedralBoundedSolidSetOperandAligner::align(inSolidA,
            inSolidB);
    }
    if ( op == INTERSECTION ) {
        answer = _PolyhedralBoundedSolidSetNonIntersectingClassifier
            ::interiorsOverlap(inSolidA, inSolidB);
    }
    else if ( op == SUBTRACT ) {
        answer = emptyB ||
            _PolyhedralBoundedSolidSetNonIntersectingClassifier
                ::hasBoundaryPointOutside(inSolidA, inSolidB);
    }
    // C++ ownership: the copies are released
    delete copyA;
    delete copyB;
    return answer;
}

java::String PolyhedralBoundedSolidModeler::operationName(int op)
{
    switch ( op ) {
      case UNION: return "UNION";
      case INTERSECTION: return "INTERSECTION";
      case SUBTRACT: return "SUBTRACT";
      default: return java::String("op#") + java::String::valueOf(op);
    }
}

/**
Reports which path produced the last `setOp` result on the calling thread.
@return null before the first call or when the last call failed before
producing a result
*/
const java::String* PolyhedralBoundedSolidModeler::getLastSetOpResultPath()
{
    return _PolyhedralBoundedSolidSetOperator::getLastResultPath();
}
