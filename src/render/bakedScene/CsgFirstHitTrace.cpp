
#include "environment/intersection/ray/IntersectionCandidateCursor.h"
#include "render/bakedScene/CsgFirstHitTrace.h"

#include "render/bakedScene/CsgContainmentTest.h"
#include "render/bakedScene/CsgOperandTrace.h"
#include "render/bakedScene/SingleCorePlaneCsgTrace.h"
#include "java/util/ArrayList.txx"
#include "java/util/PriorityQueue.txx"

// Crossings of an operand that is one transformed quadric, sphere or plane,
// with the arithmetic of CsgOperandTrace::traceOperandAllCrossings.
// Returns false when the operand is of another kind.
bool
CsgFirstHitTrace::flatCrossings(
    const CsgOperandRecord *operand,
    CsgScratchContext &scratch,
    RayWithTracingState *ray,
    int &count,
    Vector3Dd *points,
    double *t)
{
    const BakedScene::CsgOperandKind kind = operand->getKind();
    if ((kind != BakedScene::CsgOperandKind::TransformedQuadric &&
            kind != BakedScene::CsgOperandKind::TransformedSphere &&
            kind != BakedScene::CsgOperandKind::TransformedPlane) ||
        operand->getCompiledTransformedNestedCorePlane()) {
        return false;
    }
    count = 0;
    if (!operand->hasGeometry() ||
        (operand->getBounded() && operand->getCullSafe() &&
            !operand->getBakedBounds().intersectsRayForward(*ray, ray->getAabbSlabReciprocals()))) {
        return true;
    }
    const Vector3Dd origin = operand->getLocalToObject().transformPoint(ray->getOrigin());
    const Vector3Dd direction = operand->getLocalToObject().transformDirection(ray->getDirection());
    double depth[2] = {0.0, 0.0};
    if (kind == BakedScene::CsgOperandKind::TransformedPlane) {
        if (!BakedPlaneIntersector::intersectBakedPlane(
                operand, ray, origin, direction, scratch.getCache(), &depth[0]) ||
            depth[0] <= IntersectionTolerances::SMALL_TOLERANCE) {
            return true;
        }
        count = 1;
    } else if (kind == BakedScene::CsgOperandKind::TransformedQuadric) {
        if (operand->getQuadricGeometry() == nullptr ||
            !BakedQuadricIntersector::intersectBakedQuadric(
                *operand->getQuadricGeometry(), operand->getQuadricSquareTerm(), ray, origin, direction,
                false, scratch.getCache(), operand->getQuadricViewpointSlot(), &depth[0], &depth[1])) {
            return true;
        }
        count = depth[1] != depth[0] ? 2 : 1;
    } else {
        if (!SphereIntersector::intersect(*operand->getIntrinsicSphere(), origin, direction,
                ray->getGeometryStatistics(), &depth[0], &depth[1])) {
            return true;
        }
        count = depth[1] != depth[0] ? 2 : 1;
    }
    for (int k = 0; k < count; k++) {
        CsgOperandTrace::transformedCrossing(operand, ray, origin, direction, depth[k], points[k], t[k]);
    }
    return true;
}

bool
CsgFirstHitTrace::traceFirstHitByIntersectionMembership(
    const CsgProgram *bakedCsg,
    const java::ArrayList<CsgProgram *> &bakedCsgs,
    CsgScratchContext &scratch,
    RayWithTracingState *ray,
    IntersectionCandidate &out,
    Material *materialOverride)
{
    java::PriorityQueue<IntersectionCandidate> *localDepthQueue =
        scratch.borrowQueue();
    bool found = false;
    double bestT = IntersectionTolerances::MAX_DISTANCE;
    // The nearest crossing when it is a flat one, or -1: its candidate is
    // built at the end, once per ray
    long int flatOperand = -1;
    Vector3Dd flatPoint;

    for (long int i = bakedCsg->getOperands().size() - 1; i >= 0; i--) {
        int count = 0;
        Vector3Dd points[2];
        double depths[2];
        if (flatCrossings(&bakedCsg->getOperands().get(i), scratch, ray, count, points, depths)) {
            for (int k = 0; k < count; k++) {
                if (depths[k] <= IntersectionTolerances::SMALL_TOLERANCE || depths[k] >= bestT ||
                    !CsgContainmentTest::candidateInsideAllOtherOperands(bakedCsg, bakedCsgs, points[k], i)) {
                    continue;
                }
                flatOperand = i;
                flatPoint = points[k];
                bestT = depths[k];
                found = true;
            }
            continue;
        }

        localDepthQueue->clear();
        CsgOperandTrace::tracePlanOperandAllCrossings(
            &bakedCsg->getOperands().get(i),
            bakedCsgs,
            scratch,
            ray,
            localDepthQueue,
            materialOverride);

        for (IntersectionCandidateCursor cursor(*localDepthQueue); cursor.hasNext();) {
            IntersectionCandidate &candidate = cursor.next();
            const double t = candidate.getIntersection().getT();
            if (t <= IntersectionTolerances::SMALL_TOLERANCE || t >= bestT) {
                continue;
            }
            if (!CsgContainmentTest::candidateInsideAllOtherOperands(
                    bakedCsg,
                    bakedCsgs,
                    candidate.getIntersection().getPoint(),
                    i)) {
                continue;
            }
            out = candidate;
            flatOperand = -1;
            bestT = t;
            found = true;
        }
    }

    if (flatOperand >= 0) {
        const CsgOperandRecord *operand = &bakedCsg->getOperands().get(flatOperand);
        CsgOperandTrace::makeTransformedCandidate(operand,
            operand->getMaterial() != nullptr ? operand->getMaterial() : materialOverride,
            flatPoint, bestT, out);
    }
    scratch.returnQueue(localDepthQueue);
    return found;
}

bool
CsgFirstHitTrace::traceFirstHitWithScratch(
    const CsgProgram *bakedCsg,
    const java::ArrayList<CsgProgram *> &bakedCsgs,
    CsgScratchContext &scratch,
    RayWithTracingState *ray,
    IntersectionCandidate &out,
    Material *materialOverride)
{
    if (bakedCsg->getOperands().size() == 0) {
        return false;
    }

    if (bakedCsg->getGeometryType() == CsgOperation::INTERSECTION) {
        if (bakedCsg->getPlanKind() ==
                BakedScene::CsgPlanKind::SingleCorePlaneIntersection &&
            bakedCsg->getSpecializationValid()) {
            return SingleCorePlaneCsgTrace::traceFirstHitCompiledSingleCorePlane(
                bakedCsg,
                bakedCsgs,
                scratch,
                ray,
                out,
                materialOverride);
        }
        return traceFirstHitByIntersectionMembership(
            bakedCsg, bakedCsgs, scratch, ray, out, materialOverride);
    }

    java::PriorityQueue<IntersectionCandidate> *depthQueue =
        scratch.borrowQueue();
    const bool found = CsgOperandTrace::traceAllCrossingsWithScratch(
        bakedCsg,
        bakedCsgs,
        scratch,
        ray,
        depthQueue,
        materialOverride) &&
        depthQueue->size() > 0;
    if (found) {
        out = depthQueue->peek();
    }
    scratch.returnQueue(depthQueue);
    return found;
}

bool
CsgFirstHitTrace::traceFirstHit(
    const CsgProgram *bakedCsg,
    const java::ArrayList<CsgProgram *> &bakedCsgs,
    RayWithTracingState *ray,
    IntersectionCandidate &out,
    RaySharedCache &cache,
    Material *materialOverride)
{
    CsgScratchContext scratch(ray, &cache);
    const bool found = traceFirstHitWithScratch(
        bakedCsg,
        bakedCsgs,
        scratch,
        ray,
        out,
        materialOverride);
    scratch.releaseAll();
    return found;
}
