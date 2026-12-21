//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

#include "java/lang/Exception.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include <cstdio>
#include <exception>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/InvalidOperandException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/InvalidSolidResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetOperator SetOperator;

_PolyhedralBoundedSolidIdNamespace* SetOperator::ownedNamespace = 0;
const char* const SetOperator::REJECTED_NON_MANIFOLD_PATH =
    "rejected-non-manifold-union";
thread_local java::String SetOperator::lastResultPath;
thread_local bool SetOperator::hasLastResultPath = false;
thread_local java::ArrayList<java::String> SetOperator::lastConnectInvariantViolations;
thread_local bool SetOperator::hasLastConnectInvariantViolations = false;

namespace {

/** Parts of the usual reach with which an operation is tried. */
const double REACH_FACTORS[3] = { 1.0, 0.1, 0.01 };
const int NUMBER_OF_REACH_FACTORS = 3;

java::String str(long long value)
{
    return java::String::valueOf(value);
}

void tracePipelineSummary(const java::String& message)
{
    _SetOperationTrace::tracePipelineSummary(message.c_str());
}

/**
Emulates Java `Arrays.toString(double[])` for the six bounds values.
*/
java::String boundsText(const double* bounds)
{
    java::String text = "[";
    for ( int i = 0; i < 6; i++ ) {
        if ( i > 0 ) {
            text += ", ";
        }
        text += java::Double::toString(bounds[i]).c_str();
    }
    return text + "]";
}

}

//= Configuration and helpers =======================================

void SetOperator::updmaxnames(PolyhedralBoundedSolid* solidToUpdate,
    PolyhedralBoundedSolid* referenceSolid)
{
    _PolyhedralBoundedSolidIdNamespace::updmaxnames(solidToUpdate, referenceSolid);
}

/**
Initial vertex intersection detector for the set operations algorithm
(big phase 0).
Following program [MANT1988].15.2.
*/
void SetOperator::setOpGenerate(_SetOperationContext& ctx,
    PolyhedralBoundedSolid* inSolidA, PolyhedralBoundedSolid* inSolidB)
{
    _PolyhedralBoundedSolidSetIntersector::GenerationResult generation =
        _PolyhedralBoundedSolidSetIntersector::setOpGenerate(inSolidA,
            inSolidB, ctx.reachFactor);

    ctx.sonvv = generation.sonvv();
    ctx.sonva = generation.sonva();
    ctx.sonvb = generation.sonvb();
}

void SetOperator::weldCoincidentVerticesOfOperand(
    PolyhedralBoundedSolid* solid, const char* name)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid);
    java::String ignored;

    if ( PolyhedralBoundedSolidGeometricValidator
            ::validateNoCoincidentVertices(solid, context, &ignored) ) {
        return;
    }
    int welded = PolyhedralBoundedSolidTopologyEditing
        ::weldCoincidentVertices(solid, context);
    tracePipelineSummary(java::String("setOp operand ") + name +
        " had coincident vertices; welded " + str(welded) + " pair(s)");
}

void SetOperator::debugSolid(PolyhedralBoundedSolid* solid, const char* pattern)
{
    printf("**** DEBUGGING SOLID INFORMATION WRITEN TO FILES %s ****\n", pattern);
    java::String fileName = java::String(pattern) + ".txt";
    FILE* fd = fopen(fileName.c_str(), "w");
    if ( fd == 0 ) {
        return;
    }
    fprintf(fd, "%s\n", solid->toString().c_str());
    fclose(fd);
}

/**
Following program [MANT1988].15.1.
*/
void SetOperator::postProcessResult(PolyhedralBoundedSolid* res,
    bool maximizeResultFaces)
{
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(res, false);
    PolyhedralBoundedSolidTopologyEditing::compactIds(res);
    if ( maximizeResultFaces ) {
        PolyhedralBoundedSolidTopologyEditing::maximizeFaces(res);
        _PolyhedralBoundedSolidSetFinisher::triangulateNonPlanarFaces(res);
        PolyhedralBoundedSolidTopologyEditing::compactIds(res);
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(res, false);
}

void SetOperator::setLastResultPath(const char* path)
{
    if ( path == nullptr ) {
        hasLastResultPath = false;
        lastResultPath = java::String();
        return;
    }
    hasLastResultPath = true;
    lastResultPath = path;
}

/**
Name of the path that produced the last setOp result on the calling
thread: "normal-pipeline" for the [MANT1988] Ch. 15 pipeline, or the name
of the case that answered instead. Recorded before the strict
postcondition runs, so it is also available after a strict validation
failure. Fable5.2Analysis.md Stage A step 4.
@return null when no path was recorded
*/
const java::String* SetOperator::getLastResultPath()
{
    return hasLastResultPath ? &lastResultPath : nullptr;
}

/**
Violations of the post-connect invariant found on the last setOp of the
calling thread that reached connect (empty list: none; null: connect was
not reached). See `checkConnectInvariant`.
*/
const java::ArrayList<java::String>* SetOperator::getLastConnectInvariantViolations()
{
    return hasLastConnectInvariantViolations ?
        &lastConnectInvariantViolations : nullptr;
}

/**
Post-connect invariant ([MANT1988] Sec. 14.7 and 15.7; Fable5.2Analysis.md
Stage C step 1), checked when connect left no loose ends:
- every null face recorded for finish (sonfa, sonfb) has exactly two loops,
  the two copies of its section curve;
- no other face carries two loops that coincide vertex by vertex. A section
  ring strictly inside a face must leave that face with the ring as a hole
  and the disk as a separate face; two coincident loops in one face mean
  the hole was moved into the disk (B-01).
*/
java::ArrayList<java::String> SetOperator::checkConnectInvariant(
    PolyhedralBoundedSolid* inSolidA, PolyhedralBoundedSolid* inSolidB,
    _SetOperationContext& ctx)
{
    java::ArrayList<java::String> violations;

    collectNullFaceViolations("A", ctx.sonfa, violations);
    collectNullFaceViolations("B", ctx.sonfb, violations);
    collectCoincidentLoopViolations("A", inSolidA, ctx.sonfa, violations);
    collectCoincidentLoopViolations("B", inSolidB, ctx.sonfb, violations);
    return violations;
}

void SetOperator::collectNullFaceViolations(const char* label,
    const java::ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
    java::ArrayList<java::String>& violations)
{
    int i;

    for ( i = 0; i < nullFaces.size(); i++ ) {
        _PolyhedralBoundedSolidFace* f = nullFaces.get(i);
        // A null face collapsed to a single point (only zero-length
        // strut rings, left where the section curve runs straight
        // through a vertex of one face) bounds no section and is
        // discarded by finish; it is not a section-curve face.
        if ( f->boundariesList.size() != 2 && !isPointLikeFace(f) ) {
            violations.add(java::String(label) + ": null face " +
                str(f->id) + " has " + str(f->boundariesList.size()) +
                " loops instead of 2");
        }
    }
}

bool SetOperator::isPointLikeFace(_PolyhedralBoundedSolidFace* f)
{
    Vector3Dd first;
    bool hasFirst = false;
    int i;

    for ( i = 0; i < f->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* start =
            f->boundariesList.get(i)->boundaryStartHalfEdge;
        _PolyhedralBoundedSolidHalfEdge* he = start;
        if ( start == nullptr ) {
            continue;
        }
        do {
            Vector3Dd p = he->startingVertex->position;
            if ( !hasFirst ) {
                first = p;
                hasFirst = true;
            }
            else if ( Vector3Dd::distance(first, p) >
                      numericContext.bigEpsilon() ) {
                return false;
            }
            he = he->next();
        } while ( he != start );
    }
    return true;
}

void SetOperator::collectCoincidentLoopViolations(const char* label,
    PolyhedralBoundedSolid* solid,
    const java::ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
    java::ArrayList<java::String>& violations)
{
    int i;
    int j;
    int k;

    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* f = solid->getPolygonsList().get(i);
        if ( f->boundariesList.size() < 2 || nullFaces.contains(f) ) {
            continue;
        }
        for ( j = 0; j < f->boundariesList.size(); j++ ) {
            for ( k = j + 1; k < f->boundariesList.size(); k++ ) {
                if ( loopsCoincide(f->boundariesList.get(j),
                         f->boundariesList.get(k)) ) {
                    violations.add(java::String(label) + ": face " +
                        str(f->id) + " has coincident loops " + str(j) +
                        " and " + str(k));
                }
            }
        }
    }
}

bool SetOperator::loopsCoincide(_PolyhedralBoundedSolidLoop* a,
    _PolyhedralBoundedSolidLoop* b)
{
    int i;
    int j;

    if ( a->halfEdgesList.size() != b->halfEdgesList.size() ||
         a->halfEdgesList.size() < 3 ) {
        return false;
    }
    for ( i = 0; i < a->halfEdgesList.size(); i++ ) {
        Vector3Dd p = a->halfEdgesList.get(i)->startingVertex->position;
        bool found = false;
        for ( j = 0; j < b->halfEdgesList.size() && !found; j++ ) {
            found = PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                p, b->halfEdgesList.get(j)->startingVertex->position,
                numericContext);
        }
        if ( !found ) {
            return false;
        }
    }
    return true;
}

/**
Detects result pieces that touch only along an edge or at a vertex: two
distinct vertices at the same point, or two distinct edges joining the
same two points. A manifold boundary has neither. Both solids have the
same position at a contact, so a small tolerance is enough, and details
as small as the usual one are not taken for contacts.
@return false (Java null) when there is no contact; otherwise true, with a
short description of the first contact found in `description`
*/
bool SetOperator::findNonManifoldContact(PolyhedralBoundedSolid* result,
    java::String* description)
{
    double tolerance = numericContext.epsilon();
    int nv = result->getVerticesList().size();
    int ne = result->getEdgesList().size();
    int i;
    int j;

    for ( i = 0; i < nv; i++ ) {
        Vector3Dd p = result->getVerticesList().get(i)->position;
        for ( j = i + 1; j < nv; j++ ) {
            if ( Vector3Dd::distance(p,
                     result->getVerticesList().get(j)->position) <=
                 tolerance ) {
                *description = java::String("vertices ") +
                    str(result->getVerticesList().get(i)->id) + " and " +
                    str(result->getVerticesList().get(j)->id) +
                    " coincide at " + positionText(p);
                return true;
            }
        }
    }
    for ( i = 0; i < ne; i++ ) {
        _PolyhedralBoundedSolidEdge* e = result->getEdgesList().get(i);
        for ( j = i + 1; j < ne; j++ ) {
            _PolyhedralBoundedSolidEdge* f = result->getEdgesList().get(j);
            if ( sameEndpoints(e, f) ) {
                *description = java::String("edges ") + str(e->id) +
                    " and " + str(f->id) + " join the same points " +
                    positionText(e->rightHalf->startingVertex->position) +
                    " - " +
                    positionText(e->leftHalf->startingVertex->position);
                return true;
            }
        }
    }
    return false;
}

bool SetOperator::sameEndpoints(_PolyhedralBoundedSolidEdge* e,
    _PolyhedralBoundedSolidEdge* f)
{
    _PolyhedralBoundedSolidVertex* e1 = e->rightHalf->startingVertex;
    _PolyhedralBoundedSolidVertex* e2 = e->leftHalf->startingVertex;
    _PolyhedralBoundedSolidVertex* f1 = f->rightHalf->startingVertex;
    _PolyhedralBoundedSolidVertex* f2 = f->leftHalf->startingVertex;

    return (e1 == f1 && e2 == f2) || (e1 == f2 && e2 == f1);
}

/**
C++ port note: on every exception thrown here the result is deleted (Java
leaves it to the garbage collector); the caller has already unlisted its
nodes from the operands.
*/
PolyhedralBoundedSolid* SetOperator::completeSetOpResult(
    PolyhedralBoundedSolid* result,
    const java::String& operandADiagnostics,
    const java::String& operandBDiagnostics,
    int op,
    const char* resultPath,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    setLastResultPath(resultPath);
    if ( result == 0 ) {
        throw SolidOperationFailedException(java::String("Boolean operation returned null: op=") +
            operationName(op).c_str() + ", path=" + resultPath);
    }
    if ( result->getPolygonsList().size() > 0 ) {
        postProcessResult(result, maximizeResultFaces);
    }
    java::String contact;
    if ( findNonManifoldContact(result, &contact) ) {
        delete result;
        // Same policy as B-04: pieces of the result that touch only
        // along an edge or at a vertex form a non-manifold solid.
        throw NonManifoldBooleanResultException(
            operationName(op) + " result is non-manifold (" + contact +
            "); rejected (path=" + resultPath + ")");
    }
    if ( doStrictValidation ) {
        java::String strictMessage;
        if ( !PolyhedralBoundedSolidValidationEngine::validateStrict(
                 result, &strictMessage) ) {
            PolyhedralBoundedSolidTopologySummary topology =
                PolyhedralBoundedSolidTopologySummary::from(result);
            java::String message =
                java::String("Strict boolean result validation failed: op=") +
                operationName(op).c_str() + ", path=" + resultPath +
                ", operandA=" + operandADiagnostics.c_str() +
                ", operandB=" + operandBDiagnostics.c_str() +
                ", result=" + cardinalitiesAndBounds(result).c_str() +
                ", " + topology.toString().c_str() + "\n" +
                strictMessage.c_str();
            delete result;
            throw InvalidSolidResultException(message);
        }
    }
    return result;
}

java::String SetOperator::operationName(int op)
{
    if ( op == UNION ) {
        return "UNION";
    }
    if ( op == INTERSECTION ) {
        return "INTERSECTION";
    }
    if ( op == SUBTRACT ) {
        return "SUBTRACT";
    }
    return ("UNKNOWN(" + str(op) + ")").c_str();
}

java::String SetOperator::cardinalitiesAndBounds(PolyhedralBoundedSolid* solid)
{
    if ( solid == 0 ) {
        return "null";
    }
    double* bounds = solid->getMinMax();
    java::String text = "{faces=" + str(solid->getPolygonsList().size()) +
        ", edges=" + str(solid->getEdgesList().size()) +
        ", vertices=" + str(solid->getVerticesList().size()) +
        ", bounds=" + boundsText(bounds) + "}";
    delete[] bounds;
    return text.c_str();
}

void SetOperator::unlistSharedNodes(PolyhedralBoundedSolid* from,
    PolyhedralBoundedSolid* reference)
{
    if ( from == 0 || reference == 0 || from == reference ) {
        return;
    }
    from->unlistNodesOwnedBy(reference);
}

void SetOperator::releaseCopy(PolyhedralBoundedSolid* copy,
    PolyhedralBoundedSolid* result)
{
    unlistSharedNodes(copy, result);
    delete copy;
}

//= Main algorithm ==================================================

/**
Runs a boolean operation following program [MANT1988].15.1, with
configurable strict B-Rep validation as a final result postcondition.
*/
PolyhedralBoundedSolid* SetOperator::setOp(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    setLastResultPath(nullptr);
    hasLastConnectInvariantViolations = false;
    lastConnectInvariantViolations.clear();
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidA, inSolidB);
    setNumericContext(&context);

    if ( withDebug ) {
        printf("= [START OF SETOP REPORT] =================================================================================================================================\n");
        printf("Dumping debug log for _PolyhedralBoundedSolidSetOperator.setOp.\n");
        printf("The algorithm structure is:\n");
        printf("  0. Calculate vertex/face and vertex/vertex crossings.\n");
        printf("  1. Classify and split for vertex/face cases.\n");
        printf("  2. Classify and split for vertex/vertex cases.\n");
        printf("  3. Connect.\n");
        printf("  4. Finish.\n");
    }

    //-----------------------------------------------------------------
    java::String operandADiagnostics;
    java::String operandBDiagnostics;
    java::String failurePath;
    int i;

    operandADiagnostics = cardinalitiesAndBounds(inSolidA);
    operandBDiagnostics = cardinalitiesAndBounds(inSolidB);

    //-----------------------------------------------------------------
    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage00");
        debugSolid(inSolidB, "outputB_stage00");
    }

    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidB);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(inSolidB);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidB);
    // Operand preparation, on the copies this operation owns: edges
    // shorter than the tolerance are collapsed, so that generate does
    // not meet two vertices at one point. Validation, below, only
    // reads (plan-stage11 Phase C).
    weldCoincidentVerticesOfOperand(inSolidA, "A");
    weldCoincidentVerticesOfOperand(inSolidB, "B");
    // Faces of B inside the tolerance band of a parallel face of A are
    // put on its plane, so that every stage below takes the same
    // decision about them (see the aligner).
    Vector3Dd* alignment =
        _PolyhedralBoundedSolidSetOperandAligner::align(inSolidA, inSolidB);
    if ( alignment != nullptr ) {
        tracePipelineSummary(java::String("setOp operand B moved by ") +
            positionText(*alignment) +
            " to align faces inside the tolerance band");
        delete alignment;
    }
    java::String booleanInputMsg;
    bool validInputs = PolyhedralBoundedSolidValidationEngine
        ::validateBooleanInputs(inSolidA, inSolidB, &booleanInputMsg);
    if ( !validInputs ) {
        throw InvalidOperandException(
            java::String("Boolean operands are not valid solids:\n") +
            booleanInputMsg);
    }
    if ( booleanInputMsg.length() > 0 ) {
        Logger::reportMessage(java::String(), Logger::DEBUG, "setOp",
            java::String("Boolean input pre-processing:\n") + booleanInputMsg);
    }
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidB);
    updmaxnames(inSolidB, inSolidA);
    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage01");
        debugSolid(inSolidB, "outputB_stage01");
    }

    // Generate and classify edit the operands (vertices on edges and
    // faces, null edges), so there is a copy of them for what needs
    // them as they are now.
    PolyhedralBoundedSolid* untouchedA =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidA);
    PolyhedralBoundedSolid* untouchedB =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidB);

    // When the operands are almost, but not quite, in contact over some
    // area, a part of its corners can be inside the reach and the rest
    // outside, and no intersection curve agrees with that. Such a
    // contact is settled with a shorter reach.
    PolyhedralBoundedSolid* res = nullptr;
    std::exception_ptr failure;
    for ( i = 0; i < NUMBER_OF_REACH_FACTORS && res == nullptr; i++ ) {
        PolyhedralBoundedSolid* copyA = i == 0 ? nullptr :
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedA);
        PolyhedralBoundedSolid* copyB = i == 0 ? nullptr :
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedB);
        try {
            res = runPipeline(i == 0 ? inSolidA : copyA,
                i == 0 ? inSolidB : copyB, untouchedA, untouchedB, op,
                REACH_FACTORS[i], operandADiagnostics, operandBDiagnostics,
                withDebug, maximizeResultFaces, doStrictValidation);
        }
        catch ( const PolyhedralBoundedSolidOperationException& e ) {
            tracePipelineSummary(
                java::String("setOp failed with the reach factor ") +
                java::Double::toString(REACH_FACTORS[i]) + ": " +
                e.getMessage());
            if ( !failure ) {
                failure = std::current_exception();
                failurePath = lastResultPath;
            }
        }
        delete copyA;
        delete copyB;
    }
    delete untouchedA;
    delete untouchedB;
    if ( res == nullptr ) {
        setLastResultPath(failurePath.c_str());
        std::rethrow_exception(failure);
    }
    return res;
}

/**
One attempt, with one reach. It uses up the two operands.

C++ port note: the result owns its nodes alone when this method returns,
and it is deleted when this method throws; the operands can be deleted in
both cases.
*/
PolyhedralBoundedSolid* SetOperator::runPipeline(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    PolyhedralBoundedSolid* untouchedA,
    PolyhedralBoundedSolid* untouchedB,
    int op,
    double reachFactor,
    const java::String& operandADiagnostics,
    const java::String& operandBDiagnostics,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    PolyhedralBoundedSolid* res = new PolyhedralBoundedSolid();
    const char* resultPath = "normal-pipeline";

    // As Java, the namespace stays active after this operation (until the
    // next one replaces it); the operator owns it
    _PolyhedralBoundedSolidIdNamespace* previousNamespace = ownedNamespace;
    ownedNamespace = new _PolyhedralBoundedSolidIdNamespace(inSolidA,
        inSolidB);
    setIdNamespace(ownedNamespace);
    delete previousNamespace;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidA, inSolidB);
    setNumericContext(&context);

    setLastResultPath(resultPath);
    try {
        resultPath = buildResult(inSolidA, inSolidB, untouchedA, untouchedB,
            res, op, reachFactor, withDebug);
    }
    catch ( ... ) {
        unlistSharedNodes(inSolidA, res);
        unlistSharedNodes(inSolidB, res);
        delete res;
        throw;
    }
    unlistSharedNodes(inSolidA, res);
    unlistSharedNodes(inSolidB, res);

    res = completeSetOpResult(res, operandADiagnostics, operandBDiagnostics,
        op, resultPath, maximizeResultFaces, doStrictValidation);

    if ( withDebug ) {
        debugSolid(res, "outputR_stage07");
        printf("= [END OF SETOP REPORT] ===================================================================================================================================\n");
    }

    return res;
}

/**
The big phases of `runPipeline`.

C++ port note: part of `runPipeline` in Java, apart here so that the result
is released in one place when a phase fails.
@return the name of the path that filled `res`
*/
const char* SetOperator::buildResult(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    PolyhedralBoundedSolid* untouchedA,
    PolyhedralBoundedSolid* untouchedB,
    PolyhedralBoundedSolid* res,
    int op,
    double reachFactor,
    bool withDebug)
{
    _SetOperationContext ctx(reachFactor);

    setOpGenerate(ctx, inSolidA, inSolidB);

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage02");
        debugSolid(inSolidB, "outputB_stage02");
    }

    // Big phases 1 and 2 ([MANT1988] Sec. 15.5 and 15.6)
    try {
        _PolyhedralBoundedSolidSetNeighborhoodClassifier::classify(op,
            inSolidA, inSolidB, ctx);
    }
    catch ( const NonManifoldBooleanResultException& e ) {
        setLastResultPath(REJECTED_NON_MANIFOLD_PATH);
        throw;
    }

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage03");
        debugSolid(inSolidB, "outputB_stage03");
    }

    // [MANT1988] Sec. 15.4: without null edges the surfaces do not cross
    // and there is nothing to connect. The result has whole shells of
    // the operands, or none.
    if ( ctx.sonea.isEmpty() ) {
        setLastResultPath("no-intersection-after-classify");
        PolyhedralBoundedSolid* shellsA =
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedA);
        PolyhedralBoundedSolid* shellsB =
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedB);
        try {
            _PolyhedralBoundedSolidSetFinisher::finishWithoutCurve(shellsA,
                shellsB, res, op);
        }
        catch ( ... ) {
            releaseCopy(shellsA, res);
            releaseCopy(shellsB, res);
            throw;
        }
        releaseCopy(shellsA, res);
        releaseCopy(shellsB, res);
        if ( op == INTERSECTION && res->getPolygonsList().size() == 0 ) {
            _PolyhedralBoundedSolidSetNonIntersectingClassifier
                ::appendContactLaminae(untouchedA, untouchedB, res);
        }
        return "no-intersection-after-classify";
    }

    // Big phase 3 ([MANT1988] Sec. 15.7)
    _PolyhedralBoundedSolidSetNullEdgesConnector::connect(ctx);
    lastConnectInvariantViolations =
        checkConnectInvariant(inSolidA, inSolidB, ctx);
    hasLastConnectInvariantViolations = true;

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage05");
        debugSolid(inSolidB, "outputB_stage05");
    }

    // [MANT1988] Sec. 15.8: finish builds the result from the null
    // faces. Every answer comes from this pipeline; there is no
    // shape-specific fallback behind it.
    _PolyhedralBoundedSolidSetFinisher::finish(inSolidA, inSolidB,
        untouchedA, untouchedB, res, op, ctx);

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage06");
        debugSolid(inSolidB, "outputB_stage06");
        debugSolid(res, "outputR_stage06");
    }
    return "normal-pipeline";
}
