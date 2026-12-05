#ifndef __BOOLEAN_CONTACT_PAIRS__
#define __BOOLEAN_CONTACT_PAIRS__

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CompositeShapeOracle.h"

class PolyhedralBoundedSolid;

/**
Pairs of non-convex solids with many simultaneous contacts (coplanar faces,
edges on faces, coincident edges and vertices), which need cases of the
classify, connect and finish stages that the pairs in general position never
reach. The pairs were chosen, among random ones, by the code that they
reach.

Each solid is a union of boxes minus other boxes, on an integer grid, so its
exact volume and the one of the result are known from
`CompositeShapeOracle`.
C++ counterpart of the pairs of Java's `BooleanContactPairsOracleTest` (test
code), which are a separate class because two tests use them.
*/
class BooleanContactPairs
{
public:
    enum Operation
    {
        A_UNION_B,
        A_INTERSECTION_B,
        A_MINUS_B,
        B_MINUS_A
    };

    /**
    The motion of B is the one with respect to A and then the motion of
    both. In the pairs inside the tolerance band some faces are closer than
    the tolerance of the kernel.
    */
    class Pair
    {
    public:
        java::String name;
        Operation operation;
        bool insideToleranceBand;
        CompositeShapeOracle::Shape shapeA;
        CompositeShapeOracle::Shape shapeB;

        /** Exact volume of the result. */
        double expectedVolume() const;

        /** New solid, owned by the caller, as the operands. */
        PolyhedralBoundedSolid* apply(PolyhedralBoundedSolid* a,
            PolyhedralBoundedSolid* b) const;
    };

    static const int COUNT = 20;

    /** @param index from 0 to COUNT - 1 */
    static Pair get(int index);

private:
    BooleanContactPairs();
};

#endif
