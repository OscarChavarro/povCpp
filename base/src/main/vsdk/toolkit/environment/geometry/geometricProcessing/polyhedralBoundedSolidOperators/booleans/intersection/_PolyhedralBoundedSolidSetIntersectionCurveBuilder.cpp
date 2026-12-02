//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "java/util/Collections.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "java/util/TreeSet.txx"
#include <cfloat>
#include <cmath>

#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersectionCurveBuilder.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetIntersectionCurveBuilder Builder;

namespace {

/** Internal carrier for one face-pair point group. */
struct FacePairGroup {
    _PolyhedralBoundedSolidFace* faceA;
    _PolyhedralBoundedSolidFace* faceB;
    java::ArrayList<int> nodes;
};

/**
C++ port note: a free helper, since `FacePairGroup` is local to this file;
`from`/`to` are null when the Java positions are null.
*/
bool segmentOnBothFaces(const FacePairGroup& group, const Vector3Dd* from,
    const Vector3Dd* to)
{
    double tolerance;
    Vector3Dd middle;

    if ( from == nullptr || to == nullptr ) {
        return false;
    }
    // Scale of the operands, not of the unit model: at 10^-3 a unit
    // tolerance would be a tenth of the features.
    tolerance = PolyhedralBoundedSolidNumericPolicy::forSolids(
        group.faceA->parentSolid, group.faceB->parentSolid).bigEpsilon();
    middle = from->add(*to).multiply(0.5);
    return group.faceA->testPointInside(middle, tolerance) !=
               Geometry::OUTSIDE &&
           group.faceB->testPointInside(middle, tolerance) !=
               Geometry::OUTSIDE;
}

bool containsValue(const java::ArrayList<int>& values, int value)
{
    return values.contains(value);
}

}

//= Report ==========================================================

Builder::Report::Report()
    : oddFacePairGroupCount(0), degenerateDirectionGroupCount(0), nodeCount(0)
{
}

bool Builder::Report::isCleanlyClosed() const
{
    size_t coveredByCycles;
    size_t i;

    if ( !openChains.isEmpty() || !isolatedNodes.isEmpty() ||
         !pinchNodes.isEmpty() || oddFacePairGroupCount > 0 ||
         degenerateDirectionGroupCount > 0 ) {
        return false;
    }
    coveredByCycles = 0;
    for ( i = 0; i < static_cast<size_t>(cycles.size()); i++ ) {
        coveredByCycles += cycles.get(i).size();
    }
    return coveredByCycles == (size_t)nodeCount;
}

java::String Builder::Report::summarize() const
{
    java::String sb;
    size_t i;

    sb += "curves: nodes=" + java::String::valueOf(nodeCount);
    sb += " cycles=" + java::String::valueOf(cycles.size()) + "[";
    for ( i = 0; i < static_cast<size_t>(cycles.size()); i++ ) {
        if ( i > 0 ) {
            sb += ",";
        }
        sb += java::String::valueOf(cycles.get(i).size());
    }
    sb += "] openChains=" + java::String::valueOf(openChains.size()) + "[";
    for ( i = 0; i < static_cast<size_t>(openChains.size()); i++ ) {
        if ( i > 0 ) {
            sb += ",";
        }
        sb += java::String::valueOf(openChains.get(i).size());
    }
    sb += "] isolated=" + java::String::valueOf(isolatedNodes.size());
    sb += " pinch=" + java::String::valueOf(pinchNodes.size());
    sb += " oddGroups=" + java::String::valueOf(oddFacePairGroupCount);
    sb += " degenerateGroups=" + java::String::valueOf(degenerateDirectionGroupCount);
    sb += java::String(" cleanlyClosed=") + (isCleanlyClosed() ? "true" : "false");
    return java::String(sb.c_str());
}

//= Helpers =========================================================

Builder::_PolyhedralBoundedSolidSetIntersectionCurveBuilder()
{
}

_PolyhedralBoundedSolidFace* Builder::halfEdgeFace(
    _PolyhedralBoundedSolidHalfEdge* he)
{
    if ( he == 0 || he->parentLoop == 0 ) {
        return 0;
    }
    return he->parentLoop->parentFace;
}

void Builder::collectFaces(const _PolyhedralBoundedSolidSetOperatorNullEdge& ne,
    java::ArrayList<_PolyhedralBoundedSolidFace*>& outFaces)
{
    _PolyhedralBoundedSolidFace* rightFace;
    _PolyhedralBoundedSolidFace* leftFace;

    outFaces.clear();
    if ( ne.e == 0 ) {
        return;
    }
    rightFace = halfEdgeFace(ne.e->rightHalf);
    leftFace = halfEdgeFace(ne.e->leftHalf);
    if ( rightFace != 0 ) {
        outFaces.add(rightFace);
    }
    if ( leftFace != 0 && leftFace != rightFace ) {
        outFaces.add(leftFace);
    }
}

bool Builder::nodePosition(const _PolyhedralBoundedSolidSetOperatorNullEdge& ne,
    Vector3Dd& outPosition)
{
    if ( ne.e == 0 || ne.e->rightHalf == 0 ||
         ne.e->rightHalf->startingVertex == 0 ) {
        return false;
    }
    outPosition = ne.e->rightHalf->startingVertex->position;
    return true;
}

bool Builder::faceNormal(_PolyhedralBoundedSolidFace* face, Vector3Dd& outNormal)
{
    InfinitePlane* plane;

    if ( face == 0 ) {
        return false;
    }
    plane = face->getContainingPlane();
    if ( plane == 0 ) {
        return false;
    }
    outNormal = plane->getNormal();
    delete plane;
    return true;
}

void Builder::link(java::ArrayList<IndexList>& neighbors, int i, int j)
{
    if ( i == j ) {
        return;
    }
    // As Java `LinkedHashSet`: insertion ordered, without repetitions
    if ( !containsValue(neighbors.get(i), j) ) {
        neighbors.get(i).add(j);
    }
    if ( !containsValue(neighbors.get(j), i) ) {
        neighbors.get(j).add(i);
    }
}

int Builder::minOf(const IndexList& values)
{
    int best;
    size_t i;

    best = values.get(0);
    for ( i = 1; i < static_cast<size_t>(values.size()); i++ ) {
        if ( values.get(i) < best ) {
            best = values.get(i);
        }
    }
    return best;
}

//= Curve report ====================================================

Builder::Report Builder::build(const NullEdgeList& sonea,
    const NullEdgeList& soneb,
    double unitVectorTolerance)
{
    Report report;
    int n;
    int k;
    int i;

    n = (int)java::Math::min(sonea.size(), soneb.size());
    if ( n == 0 ) {
        return report;
    }

    //-----------------------------------------------------------------
    // 1. Group nodes by (faceA, faceB) pair (insertion ordered, as Java
    //    `LinkedHashMap`).
    //-----------------------------------------------------------------
    java::ArrayList<FacePairGroup> groups;
    java::TreeMap<long long, size_t> groupIndex;
    java::ArrayList<_PolyhedralBoundedSolidFace*> facesA;
    java::ArrayList<_PolyhedralBoundedSolidFace*> facesB;

    for ( k = 0; k < n; k++ ) {
        collectFaces(sonea.get(k), facesA);
        collectFaces(soneb.get(k), facesB);
        for ( size_t a = 0; a < static_cast<size_t>(facesA.size()); a++ ) {
            _PolyhedralBoundedSolidFace* fa = facesA.get(a);
            for ( size_t b = 0; b < static_cast<size_t>(facesB.size()); b++ ) {
                _PolyhedralBoundedSolidFace* fb = facesB.get(b);
                long long key = (((long long)fa->id) << 32) ^
                    ((long long)fb->id & 0xffffffffLL);
                size_t* found = groupIndex.get(key);
                size_t index;
                if ( found == nullptr ) {
                    FacePairGroup group;
                    group.faceA = fa;
                    group.faceB = fb;
                    index = groups.size();
                    groups.add(group);
                    groupIndex.put(key, index);
                }
                else {
                    index = (*found);
                }
                groups.get(index).nodes.add(k);
            }
        }
    }

    //-----------------------------------------------------------------
    // 2. Derive curve adjacency from each group's chord structure.
    //-----------------------------------------------------------------
    java::ArrayList<IndexList> neighbors = java::Collections::nCopies<IndexList>((size_t)n, IndexList());

    for ( size_t g = 0; g < static_cast<size_t>(groups.size()); g++ ) {
        FacePairGroup& group = groups.get(g);
        int m = (int)group.nodes.size();
        if ( m < 2 ) {
            continue;
        }
        if ( m == 2 ) {
            link(neighbors, group.nodes.get(0), group.nodes.get(1));
            continue;
        }

        Vector3Dd normalA;
        Vector3Dd normalB;
        Vector3Dd direction;
        bool hasDirection = false;
        if ( faceNormal(group.faceA, normalA) &&
             faceNormal(group.faceB, normalB) ) {
            direction = normalA.crossProduct(normalB);
            hasDirection = direction.length() > unitVectorTolerance;
        }
        if ( !hasDirection ) {
            // Parallel or degenerate planes: chord order along the
            // intersection line is undefined; report instead of guessing.
            report.degenerateDirectionGroupCount++;
            continue;
        }

        IndexList sorted = group.nodes;
        sorted.sort([&sonea, &direction](int a, int b) {
                Vector3Dd pa;
                Vector3Dd pb;
                if ( !nodePosition(sonea.get(a), pa) ||
                     !nodePosition(sonea.get(b), pb) ) {
                    return a < b;
                }
                int cmp = java::Double::compare(direction.dotProduct(pa),
                    direction.dotProduct(pb));
                if ( cmp != 0 ) {
                    return cmp < 0;
                }
                return a < b;
            });

        if ( (m % 2) != 0 ) {
            // An odd group is a chord that runs through a vertex of one
            // face (the intersection line enters the next chord where
            // the previous one ends, e.g. along the reflex corner of an
            // L-shaped face). Parity cannot pair such points; link two
            // consecutive points when the segment between them lies on
            // both faces, which is exactly the chord definition.
            // The group counts as odd (unresolved) only when some
            // point is left without a chord.
            java::ArrayList<bool> linked =
                java::Collections::nCopies<bool>((size_t)m, false);
            for ( i = 0; i + 1 < m; i++ ) {
                Vector3Dd from;
                Vector3Dd to;
                bool hasFrom = nodePosition(sonea.get(sorted.get(i)), from);
                bool hasTo = nodePosition(sonea.get(sorted.get(i + 1)), to);
                if ( segmentOnBothFaces(group, hasFrom ? &from : nullptr,
                         hasTo ? &to : nullptr) ) {
                    link(neighbors, sorted.get(i), sorted.get(i + 1));
                    linked.get(i) = true;
                    linked.get(i + 1) = true;
                }
            }
            for ( i = 0; i < m; i++ ) {
                if ( !linked.get(i) ) {
                    report.oddFacePairGroupCount++;
                    break;
                }
            }
            continue;
        }
        // Entry/exit parity along the intersection line: chord
        // endpoints pair as (0,1), (2,3), ... - linking consecutive
        // sorted points across chords would bridge separate curve
        // passes over the same face pair.
        for ( i = 0; i + 1 < m; i += 2 ) {
            link(neighbors, sorted.get(i), sorted.get(i + 1));
        }
    }

    //-----------------------------------------------------------------
    // 3. Classify nodes and extract chains (from terminals) and cycles.
    //-----------------------------------------------------------------
    java::ArrayList<bool> visited = java::Collections::nCopies<bool>((size_t)n, false);

    for ( k = 0; k < n; k++ ) {
        size_t degree = neighbors.get(k).size();
        if ( degree == 0 ) {
            report.isolatedNodes.add(k);
            visited.get(k) = true;
        }
        else if ( degree > 2 ) {
            report.pinchNodes.add(k);
        }
    }

    // Chains: corridors of degree-2 nodes hanging off terminal nodes
    // (degree 1 or degree > 2). Terminal-terminal direct links are
    // deduplicated with an edge-visited set.
    java::TreeSet<long long> walkedTerminalLinks;
    for ( k = 0; k < n; k++ ) {
        size_t degree = neighbors.get(k).size();
        if ( degree == 2 || degree == 0 ) {
            continue;
        }
        for ( size_t t = 0; t < static_cast<size_t>(neighbors.get(k).size()); t++ ) {
            int nb = neighbors.get(k).get(t);
            size_t nbDegree = neighbors.get(nb).size();
            if ( nbDegree != 2 ) {
                long long a = java::Math::min(k, nb);
                long long b = java::Math::max(k, nb);
                long long linkKey = (a << 32) | b;
                if ( walkedTerminalLinks.add(linkKey) ) {
                    IndexList chain;
                    chain.add(k);
                    chain.add(nb);
                    report.openChains.add(chain);
                }
                continue;
            }
            if ( visited.get(nb) ) {
                continue;
            }
            IndexList path;
            path.add(k);
            int prev = k;
            int cur = nb;
            while ( neighbors.get(cur).size() == 2 && !visited.get(cur) ) {
                visited.get(cur) = true;
                path.add(cur);
                int next = -1;
                for ( size_t c = 0; c < static_cast<size_t>(neighbors.get(cur).size()); c++ ) {
                    if ( neighbors.get(cur).get(c) != prev ) {
                        next = neighbors.get(cur).get(c);
                        break;
                    }
                }
                if ( next < 0 ) {
                    break;
                }
                prev = cur;
                cur = next;
            }
            if ( cur != prev && !containsValue(path, cur) ) {
                path.add(cur);
            }
            report.openChains.add(path);
        }
    }

    // Cycles: remaining unvisited degree-2 components are pure cycles
    // (every corridor touching a terminal was consumed above).
    for ( k = 0; k < n; k++ ) {
        if ( visited.get(k) || neighbors.get(k).size() != 2 ) {
            continue;
        }
        IndexList path;
        path.add(k);
        visited.get(k) = true;
        int prev = k;
        int cur = neighbors.get(k).get(0);
        bool closed = true;
        while ( cur != k ) {
            if ( visited.get(cur) || neighbors.get(cur).size() != 2 ) {
                closed = false;
                break;
            }
            visited.get(cur) = true;
            path.add(cur);
            int next = -1;
            for ( size_t c = 0; c < static_cast<size_t>(neighbors.get(cur).size()); c++ ) {
                if ( neighbors.get(cur).get(c) != prev ) {
                    next = neighbors.get(cur).get(c);
                    break;
                }
            }
            if ( next < 0 ) {
                closed = false;
                break;
            }
            prev = cur;
            cur = next;
        }
        if ( closed ) {
            report.cycles.add(path);
        }
        else {
            report.openChains.add(path);
        }
    }

    report.nodeCount = n;
    return report;
}

//= Traversal order =================================================

bool Builder::computeTraversalOrder(const java::ArrayList<IndexList>& cycles,
    int nodeCount,
    IndexList& outPermutation)
{
    int covered;
    size_t i;
    size_t j;

    if ( nodeCount <= 0 ) {
        return false;
    }
    java::ArrayList<bool> seen = java::Collections::nCopies<bool>((size_t)nodeCount, false);
    covered = 0;
    for ( i = 0; i < static_cast<size_t>(cycles.size()); i++ ) {
        const IndexList& cycle = cycles.get(i);
        for ( j = 0; j < static_cast<size_t>(cycle.size()); j++ ) {
            if ( cycle.get(j) < 0 || cycle.get(j) >= nodeCount || seen.get(cycle.get(j)) ) {
                return false;
            }
            seen.get(cycle.get(j)) = true;
            covered++;
        }
    }
    if ( covered != nodeCount ) {
        return false;
    }

    java::ArrayList<IndexList> ordered = cycles;
    ordered.sort([](const IndexList& a, const IndexList& b) {
            return minOf(a) < minOf(b);
        });

    outPermutation = java::Collections::nCopies<int>(nodeCount, 0);
    int position = 0;
    for ( i = 0; i < static_cast<size_t>(ordered.size()); i++ ) {
        const IndexList& cycle = ordered.get(i);
        size_t len = cycle.size();
        size_t startPos = 0;
        for ( j = 1; j < len; j++ ) {
            if ( cycle.get(j) < cycle.get(startPos) ) {
                startPos = j;
            }
        }
        for ( j = 0; j < len; j++ ) {
            outPermutation.get(position) = cycle.get((startPos + j) % len);
            position++;
        }
    }
    return true;
}

bool Builder::orderAndOrientAlongCurves(const java::ArrayList<IndexList>& cycles,
    int nodeCount,
    NullEdgeList& sonea,
    NullEdgeList& soneb,
    IndexList& outPermutation,
    java::ArrayList<IndexList>* neighborsOut)
{
    size_t c;
    size_t j;
    IndexList validation;

    neighborsOut->clear();
    if ( !computeTraversalOrder(cycles, nodeCount, validation) ) {
        return false;
    }

    java::ArrayList<IndexList> ordered = cycles;
    ordered.sort([](const IndexList& a, const IndexList& b) {
            return minOf(a) < minOf(b);
        });

    java::ArrayList<IndexList> directedCycles;
    for ( c = 0; c < static_cast<size_t>(ordered.size()); c++ ) {
        const IndexList& storedCycle = ordered.get(c);
        size_t len = storedCycle.size();

        // Direction vote: count two-face struts whose current vertex-id
        // orientation already satisfies the scanjoin role rule in the
        // stored direction. Reversing the cycle inverts every
        // unambiguous vote, so a single count decides the direction.
        int agree = 0;
        int disagree = 0;
        for ( j = 0; j < len; j++ ) {
            int current = storedCycle.get(j);
            int successor = storedCycle.get((j + 1) % len);
            int sharedIsRightA = successorSharedHalfIsRight(
                sonea.get(current), sonea.get(successor));
            if ( sharedIsRightA >= 0 ) {
                // A-side rule: half toward successor must be LEFT.
                if ( sharedIsRightA == 0 ) {
                    agree++;
                }
                else {
                    disagree++;
                }
            }
            int sharedIsRightB = successorSharedHalfIsRight(
                soneb.get(current), soneb.get(successor));
            if ( sharedIsRightB >= 0 ) {
                // B-side rule: half toward successor must be RIGHT.
                if ( sharedIsRightB == 1 ) {
                    agree++;
                }
                else {
                    disagree++;
                }
            }
        }
        IndexList directedCycle;
        if ( disagree > agree ) {
            for ( j = 0; j < len; j++ ) {
                directedCycle.add(storedCycle.get((len - j) % len));
            }
        }
        else {
            directedCycle = storedCycle;
        }

        // Orient the disagreeing minority along the chosen direction.
        for ( j = 0; j < len; j++ ) {
            int current = directedCycle.get(j);
            int successor = directedCycle.get((j + 1) % len);
            orientTowardSuccessor(sonea.get(current), sonea.get(successor), false);
            orientTowardSuccessor(soneb.get(current), soneb.get(successor), true);
        }

        // Same-face struts (both halves in one face, e.g. at the reflex
        // vertex of an L-shaped face) carry no face-sharing role, but
        // the join toward one neighbor divides that face and only one
        // half stays on the side where the other neighbor lies.
        for ( j = 0; j < len; j++ ) {
            int current = directedCycle.get(j);
            int predecessor = directedCycle.get((j - 1 + len) % len);
            int successor = directedCycle.get((j + 1) % len);
            Vector3Dd p;
            Vector3Dd q;
            bool hasP = nodePosition(sonea.get(predecessor), p);
            bool hasQ = nodePosition(sonea.get(successor), q);
            orientSameFaceStrut(sonea.get(current), hasP ? &p : nullptr,
                hasQ ? &q : nullptr, true);
            orientSameFaceStrut(soneb.get(current), hasP ? &p : nullptr,
                hasQ ? &q : nullptr, false);
        }

        // Rotation: the first cycle starts at its minimum member index;
        // later cycles start at the node geometrically closest to the
        // first cycle's start, so the interleaving below begins in phase.
        size_t startPos = 0;
        if ( directedCycles.isEmpty() ) {
            for ( j = 1; j < len; j++ ) {
                if ( directedCycle.get(j) < directedCycle.get(startPos) ) {
                    startPos = j;
                }
            }
        }
        else {
            Vector3Dd anchor;
            bool hasAnchor = nodePosition(sonea.get(directedCycles.get(0).get(0)), anchor);
            double bestDistance = DBL_MAX;
            for ( j = 0; j < len; j++ ) {
                Vector3Dd p;
                if ( !hasAnchor || !nodePosition(sonea.get(directedCycle.get(j)), p) ) {
                    continue;
                }
                double d = p.subtract(anchor).length();
                if ( d < bestDistance ) {
                    bestDistance = d;
                    startPos = j;
                }
            }
        }
        IndexList rotated = java::Collections::nCopies<int>((long)len, 0);
        for ( j = 0; j < len; j++ ) {
            rotated.get(j) = directedCycle.get((startPos + j) % len);
        }
        directedCycles.add(rotated);
    }

    // Interleave the cycles round-robin so parallel curves advance
    // together. A geometric-proximity merge was tried here and regressed
    // four star motifs: round-robin with phase-aligned starts is the
    // deterministic pacing that preserves every case the legacy emission
    // order handled.
    outPermutation = java::Collections::nCopies<int>(nodeCount, 0);
    int position = 0;
    size_t round = 0;
    while ( position < nodeCount ) {
        for ( c = 0; c < static_cast<size_t>(directedCycles.size()); c++ ) {
            const IndexList& cycle = directedCycles.get(c);
            if ( round < static_cast<size_t>(cycle.size()) ) {
                outPermutation.get(position) = cycle.get(round);
                position++;
            }
        }
        round++;
    }

    // Export curve-junction adjacency in processing-position space.
    IndexList positionOf = java::Collections::nCopies<int>(nodeCount, 0);
    for ( j = 0; j < (size_t)nodeCount; j++ ) {
        positionOf.get(outPermutation.get(j)) = (int)j;
    }
    java::ArrayList<IndexList> neighborPositions = java::Collections::nCopies<IndexList>((size_t)nodeCount, IndexList());
    for ( c = 0; c < static_cast<size_t>(directedCycles.size()); c++ ) {
        const IndexList& cycle = directedCycles.get(c);
        size_t len = cycle.size();
        for ( j = 0; j < len; j++ ) {
            int original = cycle.get(j);
            int previousOriginal = cycle.get((j + len - 1) % len);
            int nextOriginal = cycle.get((j + 1) % len);
            IndexList partners;
            partners.add(positionOf.get(previousOriginal));
            partners.add(positionOf.get(nextOriginal));
            neighborPositions.get(positionOf.get(original)) = partners;
        }
    }
    *neighborsOut = neighborPositions;
    return true;
}

/**
Orients a strut whose two halves lie in the same loop of one face.

In that loop the strut appears as `first` (vertex v to v') followed by its
mirror `second` (v' to v), between the face edges entering and leaving v.
The face sector at v runs counterclockwise (around the face normal) from
the leaving edge to the entering edge. The join toward one curve neighbor
divides that sector; the neighbor that lies further along it must be
reached through `first`, the other through `second`, so that the
remaining half stays in the part of the face where its neighbor is. On A
the predecessor is joined through the right half; on B through the left
half (Program [MANT1988].15.14).
*/
void Builder::orientSameFaceStrut(
    _PolyhedralBoundedSolidSetOperatorNullEdge& current,
    const Vector3Dd* predecessor, const Vector3Dd* successor,
    bool predecessorHalfIsRight)
{
    _PolyhedralBoundedSolidHalfEdge* r;
    _PolyhedralBoundedSolidHalfEdge* l;
    _PolyhedralBoundedSolidHalfEdge* first;
    _PolyhedralBoundedSolidHalfEdge* second;
    _PolyhedralBoundedSolidHalfEdge* predecessorHalf;
    _PolyhedralBoundedSolidHalfEdge* successorHalf;

    if ( current.e == nullptr || predecessor == nullptr ||
         successor == nullptr ) {
        return;
    }
    r = current.e->rightHalf;
    l = current.e->leftHalf;
    if ( r == nullptr || l == nullptr || r->parentLoop == nullptr ||
         r->parentLoop != l->parentLoop ) {
        return;
    }
    if ( r->next() == l ) {
        first = r;
    }
    else if ( l->next() == r ) {
        first = l;
    }
    else {
        return;
    }
    second = first->mirrorHalfEdge();

    Vector3Dd v = first->startingVertex->position;
    Vector3Dd dIn = first->previous()->startingVertex->position.subtract(v);
    Vector3Dd dOut = second->next()->next()->startingVertex->position
        .subtract(v);
    Vector3Dd n;
    bool hasNormal = faceNormal(halfEdgeFace(first), n);
    Vector3Dd dP = predecessor->subtract(v);
    Vector3Dd dS = successor->subtract(v);
    double tiny = 1.0e-12;

    if ( !hasNormal || dIn.length() < tiny || dOut.length() < tiny ||
         dP.length() < tiny || dS.length() < tiny ) {
        return;
    }
    double sectorEnd = ccwAngle(dOut, dIn, n);
    double thetaP = clampToSector(ccwAngle(dOut, dP, n), sectorEnd);
    double thetaS = clampToSector(ccwAngle(dOut, dS, n), sectorEnd);
    if ( java::Math::abs(thetaP - thetaS) < 1.0e-9 ) {
        return;
    }
    predecessorHalf = (thetaP > thetaS) ? first : second;
    successorHalf = (predecessorHalf == first) ? second : first;
    if ( predecessorHalfIsRight ) {
        current.e->rightHalf = predecessorHalf;
        current.e->leftHalf = successorHalf;
    }
    else {
        current.e->leftHalf = predecessorHalf;
        current.e->rightHalf = successorHalf;
    }
}

/** Counterclockwise angle around n from `from` to `to`, in [0, 2pi). */
double Builder::ccwAngle(const Vector3Dd& from, const Vector3Dd& to,
    const Vector3Dd& n)
{
    Vector3Dd u = Vector3Dd(from).normalized();
    Vector3Dd w = n.crossProduct(u).normalized();
    double angle = std::atan2(to.dotProduct(w), to.dotProduct(u));
    return angle < 0.0 ? angle + 2.0 * java::Math::PI : angle;
}

/**
A neighbor lies on the face, so its angle belongs to [0, sectorEnd].
Rounding can put a neighbor on the leaving edge at 2pi; such angles go
to the nearest end of the sector.
*/
double Builder::clampToSector(double angle, double sectorEnd)
{
    if ( angle <= sectorEnd ) {
        return angle;
    }
    return (2.0 * java::Math::PI - angle) < (angle - sectorEnd) ?
        0.0 : sectorEnd;
}

int Builder::successorSharedHalfIsRight(
    const _PolyhedralBoundedSolidSetOperatorNullEdge& current,
    const _PolyhedralBoundedSolidSetOperatorNullEdge& successor)
{
    _PolyhedralBoundedSolidFace* currentRightFace;
    _PolyhedralBoundedSolidFace* currentLeftFace;

    if ( current.e == 0 || successor.e == 0 ) {
        return -1;
    }
    currentRightFace = halfEdgeFace(current.e->rightHalf);
    currentLeftFace = halfEdgeFace(current.e->leftHalf);
    if ( currentRightFace == 0 || currentLeftFace == 0 ||
         currentRightFace == currentLeftFace ) {
        return -1;
    }
    _PolyhedralBoundedSolidFace* successorRightFace =
        halfEdgeFace(successor.e->rightHalf);
    _PolyhedralBoundedSolidFace* successorLeftFace =
        halfEdgeFace(successor.e->leftHalf);
    bool rightShared = currentRightFace == successorRightFace ||
        currentRightFace == successorLeftFace;
    bool leftShared = currentLeftFace == successorRightFace ||
        currentLeftFace == successorLeftFace;
    if ( rightShared == leftShared ) {
        return -1;
    }
    return rightShared ? 1 : 0;
}

void Builder::orientTowardSuccessor(
    _PolyhedralBoundedSolidSetOperatorNullEdge& current,
    const _PolyhedralBoundedSolidSetOperatorNullEdge& successor,
    bool successorSideIsRight)
{
    int sharedIsRight = successorSharedHalfIsRight(current, successor);

    if ( sharedIsRight < 0 ) {
        return;
    }
    if ( (sharedIsRight == 1) != successorSideIsRight ) {
        _PolyhedralBoundedSolidHalfEdge* tmp = current.e->rightHalf;
        current.e->rightHalf = current.e->leftHalf;
        current.e->leftHalf = tmp;
    }
}
