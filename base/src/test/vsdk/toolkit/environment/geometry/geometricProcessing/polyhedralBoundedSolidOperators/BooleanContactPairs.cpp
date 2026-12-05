#include <cmath>

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"

/** Boxes of an array of numbers, six for each one. */
#define BOXES(numbers) boxes(numbers, (int)(sizeof(numbers) / sizeof(double)))
#define NONE java::ArrayList<CompositeBox>()

namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidVolumeOracle Oracle;

bool inUnion(const bool* member)
{
    return member[0] || member[1];
}

bool inIntersection(const bool* member)
{
    return member[0] && member[1];
}

bool inAMinusB(const bool* member)
{
    return member[0] && !member[1];
}

bool inBMinusA(const bool* member)
{
    return member[1] && !member[0];
}

java::ArrayList<CompositeBox> boxes(const double* n, int count)
{
    java::ArrayList<CompositeBox> list;
    int i;

    for ( i = 0; i < count; i += 6 ) {
        list.add(CompositeBox(n[i], n[i + 1], n[i + 2], n[i + 3], n[i + 4],
            n[i + 5]));
    }
    return list;
}

BooleanContactPairs::Pair newPair(const char* name,
    BooleanContactPairs::Operation operation, bool insideToleranceBand,
    const java::ArrayList<CompositeBox>& solidA,
    const java::ArrayList<CompositeBox>& cutsA,
    const java::ArrayList<CompositeBox>& solidB,
    const java::ArrayList<CompositeBox>& cutsB,
    const Matrix4x4d& common, const Matrix4x4d& relative)
{
    BooleanContactPairs::Pair pair;

    pair.name = name;
    pair.operation = operation;
    pair.insideToleranceBand = insideToleranceBand;
    pair.shapeA = CompositeShapeOracle::Shape("A", solidA, cutsA, common);
    pair.shapeB = CompositeShapeOracle::Shape("B", solidB, cutsB,
        common.multiply(relative));
    return pair;
}

}

double BooleanContactPairs::Pair::expectedVolume() const
{
    java::ArrayList<CompositeShapeOracle::Shape> shapes;

    shapes.add(shapeA);
    shapes.add(shapeB);
    return CompositeShapeOracle::volume(shapes,
        operation == A_UNION_B ? inUnion :
        operation == A_INTERSECTION_B ? inIntersection :
        operation == A_MINUS_B ? inAMinusB : inBMinusA);
}

PolyhedralBoundedSolid* BooleanContactPairs::Pair::apply(
    PolyhedralBoundedSolid* a, PolyhedralBoundedSolid* b) const
{
    switch ( operation ) {
    case A_UNION_B:
        return Modeler::setOp(a, b, Modeler::UNION);
    case A_INTERSECTION_B:
        return Modeler::setOp(a, b, Modeler::INTERSECTION);
    case A_MINUS_B:
        return Modeler::setOp(a, b, Modeler::SUBTRACT);
    default:
        return Modeler::setOp(b, a, Modeler::SUBTRACT);
    }
}

BooleanContactPairs::Pair BooleanContactPairs::get(int index)
{
    switch ( index ) {
    case 0: {
        const double solidA[] = {
            1, 0, 1, 4, 4, 2
        };
        const double solidB[] = {
            0, 0, 2, 1, 3, 4,
            0, 0, 0, 2, 4, 4
        };
        const double cutsB[] = {
            0, 2, 1, 4, 3, 4
        };
        return newPair("1: grid contacts, B turned by multiples of 45 degrees",
            A_INTERSECTION_B, false,
            BOXES(solidA), NONE, BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::translation(1, 1, 1)
            .multiply(Oracle::rotation(7 * M_PI / 4, 0, 0, 1)));
    }
    case 1: {
        const double solidA[] = {
            0, 1, 0, 2, 2, 1,
            0, 1, 1, 1, 2, 2
        };
        const double cutsA[] = {
            0, 1, 0, 1, 2, 2
        };
        const double solidB[] = {
            0, 0, 0, 2, 2, 2,
            0, 0, 1, 1, 2, 2,
            1, 0, 0, 2, 1, 1
        };
        return newPair("2: B turned by a tiny angle",
            B_MINUS_A, true,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), NONE,
            Oracle::rotation(2.339, 0.136, -0.147, 0.369),
            Oracle::rotation(1.0e-5, 1, 1, 1)
            .multiply(Oracle::translation(-1, 0, 0)));
    }
    case 2: {
        const double solidA[] = {
            2, 2, 0, 4, 3, 4,
            1, 0, 0, 4, 4, 3
        };
        const double solidB[] = {
            1, 3, 1, 2, 4, 2,
            0, 0, 0, 4, 2, 4
        };
        const double cutsB[] = {
            0, 1, 0, 2, 3, 4
        };
        return newPair("3: grid contacts",
            A_MINUS_B, false,
            BOXES(solidA), NONE, BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::translation(-1, 1, 1));
    }
    case 3: {
        const double solidA[] = {
            1, 3, 3, 3, 4, 4,
            1, 0, 3, 4, 2, 4,
            2, 2, 0, 3, 4, 4
        };
        const double solidB[] = {
            0, 0, 2, 2, 4, 4,
            1, 1, 1, 2, 4, 2
        };
        const double cutsB[] = {
            2, 0, 1, 3, 2, 3,
            0, 0, 1, 2, 3, 4
        };
        return newPair("4: B turned by a tiny angle",
            A_INTERSECTION_B, true,
            BOXES(solidA), NONE, BOXES(solidB), BOXES(cutsB),
            Oracle::rotation(2.006, -1.158, 0.529, 1.741),
            Oracle::rotation(1.0e-4, 0, 0, 1)
            .multiply(Oracle::translation(1, 0, 1)));
    }
    case 4: {
        const double solidA[] = {
            3, 0, 0, 4, 1, 4,
            0, 0, 2, 1, 1, 3,
            2, 2, 0, 4, 4, 3
        };
        const double solidB[] = {
            2, 0, 0, 4, 4, 3,
            1, 0, 0, 2, 1, 4,
            1, 1, 0, 2, 4, 4
        };
        return newPair("5: grid contacts",
            A_UNION_B, false,
            BOXES(solidA), NONE, BOXES(solidB), NONE,
            Oracle::rotation(0.718, 0.173, 0.798, -0.067),
            Oracle::translation(1, -1, 0));
    }
    case 5: {
        const double solidA[] = {
            0, 3, 2, 1, 4, 4,
            3, 0, 2, 4, 1, 4,
            0, 0, 2, 3, 1, 3
        };
        const double solidB[] = {
            3, 1, 0, 4, 3, 4,
            2, 2, 2, 4, 3, 3,
            0, 2, 3, 1, 3, 4
        };
        const double cutsB[] = {
            0, 3, 0, 3, 4, 4,
            2, 2, 0, 3, 4, 2
        };
        return newPair("6: B turned by a tiny angle",
            A_INTERSECTION_B, true,
            BOXES(solidA), NONE, BOXES(solidB), BOXES(cutsB),
            Oracle::rotation(1.421, -0.963, 0.508, 1.042),
            Oracle::rotation(1.0e-4, 0, 0, 1)
            .multiply(Oracle::translation(-1, 0, 1)));
    }
    case 6: {
        const double solidA[] = {
            1, 0, 1, 2, 1, 3
        };
        const double cutsA[] = {
            0, 1, 1, 3, 3, 2,
            2, 0, 0, 4, 4, 2
        };
        const double solidB[] = {
            0, 0, 1, 4, 4, 2,
            2, 2, 2, 3, 3, 4
        };
        return newPair("7: grid contacts",
            A_UNION_B, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), NONE,
            Oracle::rotation(1.391, -1.338, -0.129, 0.598),
            Oracle::translation(0, -1, 1));
    }
    case 7: {
        const double solidA[] = {
            0, 1, 1, 2, 2, 3,
            0, 0, 0, 1, 3, 2,
            0, 0, 0, 2, 2, 1
        };
        const double cutsA[] = {
            0, 2, 0, 2, 3, 1,
            0, 2, 2, 2, 3, 3
        };
        const double solidB[] = {
            0, 1, 2, 3, 3, 3,
            0, 1, 0, 3, 3, 2,
            0, 0, 0, 2, 1, 3
        };
        const double cutsB[] = {
            0, 2, 0, 1, 3, 3,
            1, 0, 0, 2, 3, 3
        };
        return newPair("8: B turned by a tiny angle",
            B_MINUS_A, true,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::rotation(1.0e-6, 0, 0, 1)
            .multiply(Oracle::translation(0, 0, 0)));
    }
    case 8: {
        const double solidA[] = {
            0, 0, 0, 1, 2, 2,
            1, 0, 0, 2, 2, 2,
            0, 0, 1, 1, 2, 2
        };
        const double cutsA[] = {
            0, 1, 0, 1, 2, 1
        };
        const double solidB[] = {
            0, 0, 0, 1, 1, 2
        };
        const double cutsB[] = {
            1, 1, 0, 2, 2, 1
        };
        return newPair("9: B turned about a grid vertex",
            B_MINUS_A, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::translation(0, 2, 2)
            .multiply(Oracle::rotation(4.915, 0, 1, 1))
            .multiply(Oracle::translation(-1, -1, -2)));
    }
    case 9: {
        const double solidA[] = {
            0, 1, 1, 4, 4, 4
        };
        const double solidB[] = {
            2, 1, 1, 4, 3, 4,
            2, 2, 1, 3, 4, 4,
            1, 2, 2, 3, 3, 3
        };
        return newPair("10: grid contacts",
            B_MINUS_A, false,
            BOXES(solidA), NONE, BOXES(solidB), NONE,
            Matrix4x4d(),
            Oracle::translation(1, -1, 0));
    }
    case 10: {
        const double solidA[] = {
            1, 0, 2, 4, 3, 3,
            0, 0, 1, 4, 3, 4
        };
        const double cutsA[] = {
            3, 1, 1, 4, 2, 2,
            1, 2, 3, 2, 3, 4
        };
        const double solidB[] = {
            3, 2, 0, 4, 3, 1,
            3, 1, 2, 4, 2, 3,
            0, 3, 0, 1, 4, 4
        };
        return newPair("11: B displaced by less than the tolerance",
            A_INTERSECTION_B, true,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), NONE,
            Oracle::rotation(1.379, -0.077, 3.698, 0.096),
            Oracle::translation(-1.0, 0, -1.0e-8));
    }
    case 11: {
        const double solidA[] = {
            0, 0, 0, 2, 1, 1,
            0, 0, 0, 2, 2, 2,
            1, 0, 0, 2, 2, 2
        };
        const double cutsA[] = {
            0, 1, 0, 1, 2, 1
        };
        const double solidB[] = {
            1, 0, 0, 2, 1, 1,
            0, 0, 0, 1, 1, 1,
            0, 0, 0, 2, 1, 1
        };
        return newPair("12: B turned by a tiny angle",
            B_MINUS_A, true,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), NONE,
            Oracle::rotation(0.042, -0.383, -1.988, -0.808),
            Oracle::rotation(1.0e-4, 1, 0, 1)
            .multiply(Oracle::translation(1, 0, -1)));
    }
    case 12: {
        const double solidA[] = {
            0, 1, 0, 1, 3, 2
        };
        const double solidB[] = {
            2, 0, 0, 3, 3, 3,
            1, 2, 1, 2, 3, 2
        };
        return newPair("13: B turned about a grid vertex",
            A_UNION_B, false,
            BOXES(solidA), NONE, BOXES(solidB), NONE,
            Matrix4x4d(),
            Oracle::translation(0, 3, 0)
            .multiply(Oracle::rotation(1.322, 0, 0, 1))
            .multiply(Oracle::translation(-2, -3, 0)));
    }
    case 13: {
        const double solidA[] = {
            1, 0, 1, 2, 1, 2,
            0, 1, 0, 2, 2, 2
        };
        const double cutsA[] = {
            0, 0, 0, 2, 1, 1
        };
        const double solidB[] = {
            0, 0, 1, 1, 1, 2,
            0, 0, 1, 1, 2, 2,
            0, 1, 1, 1, 2, 2
        };
        const double cutsB[] = {
            1, 0, 0, 2, 1, 2
        };
        return newPair("14: grid contacts, B turned by multiples of 45 degrees",
            A_INTERSECTION_B, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::translation(1, 1, -1)
            .multiply(Oracle::rotation(2 * M_PI / 4, 1, 0, 1)));
    }
    case 14: {
        const double solidA[] = {
            2, 0, 0, 3, 1, 1,
            0, 2, 1, 3, 3, 3
        };
        const double cutsA[] = {
            0, 0, 0, 1, 1, 2
        };
        const double solidB[] = {
            0, 1, 0, 2, 2, 3,
            0, 0, 2, 2, 1, 3
        };
        const double cutsB[] = {
            0, 1, 0, 1, 2, 2
        };
        return newPair("15: B turned by a tiny angle",
            B_MINUS_A, true,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Oracle::rotation(1.974, 1.252, 1.897, -1.167),
            Oracle::rotation(1.0e-5, 1, 0, 1)
            .multiply(Oracle::translation(0, 0, 1)));
    }
    case 15: {
        const double solidA[] = {
            0, 1, 1, 2, 2, 2,
            0, 2, 0, 3, 3, 2
        };
        const double cutsA[] = {
            2, 0, 0, 3, 3, 3
        };
        const double solidB[] = {
            2, 1, 0, 3, 3, 2
        };
        const double cutsB[] = {
            0, 0, 0, 3, 1, 3
        };
        return newPair("16: grid contacts, B turned by multiples of 45 degrees",
            B_MINUS_A, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Oracle::rotation(1.799, 0.491, 0.555, -0.222),
            Oracle::translation(1, 0, -1)
            .multiply(Oracle::rotation(M_PI / 4, 1, 0, 1)));
    }
    case 16: {
        const double solidA[] = {
            2, 0, 0, 3, 3, 4
        };
        const double cutsA[] = {
            1, 1, 1, 3, 2, 3
        };
        const double solidB[] = {
            0, 3, 0, 3, 4, 1,
            3, 1, 0, 4, 2, 4
        };
        const double cutsB[] = {
            0, 2, 0, 3, 4, 2
        };
        return newPair("17: grid contacts, B turned by multiples of 45 degrees",
            A_UNION_B, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::translation(3, 1, 1)
            .multiply(Oracle::rotation(2 * M_PI / 4, 0, 0, 1)));
    }
    case 17: {
        const double solidA[] = {
            0, 0, 0, 3, 3, 3,
            0, 2, 1, 1, 3, 3
        };
        const double cutsA[] = {
            1, 0, 1, 3, 1, 2
        };
        const double solidB[] = {
            0, 1, 1, 2, 2, 2,
            0, 2, 1, 2, 3, 2
        };
        const double cutsB[] = {
            2, 0, 0, 3, 3, 2
        };
        return newPair("18: grid contacts, B turned by multiples of 45 degrees",
            A_UNION_B, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Oracle::rotation(0.47, 0.335, -1.733, 1.164),
            Oracle::translation(0, 3, 0)
            .multiply(Oracle::rotation(4 * M_PI / 4, 1, 0, 1)));
    }
    case 18: {
        const double solidA[] = {
            0, 2, 1, 2, 3, 4,
            2, 0, 1, 4, 4, 3
        };
        const double cutsA[] = {
            1, 2, 1, 4, 3, 2
        };
        const double solidB[] = {
            3, 2, 0, 4, 3, 3,
            0, 1, 0, 1, 2, 4,
            0, 1, 1, 2, 2, 4
        };
        const double cutsB[] = {
            2, 0, 2, 4, 4, 3,
            0, 1, 2, 2, 4, 3
        };
        return newPair("19: general position",
            A_UNION_B, false,
            BOXES(solidA), BOXES(cutsA), BOXES(solidB), BOXES(cutsB),
            Matrix4x4d(),
            Oracle::translation(0.468, 0.264, 0.259)
            .multiply(Oracle::rotation(1.719, -0.117, 0.448, 1.361)));
    }
    default: {
        const double solidA[] = {
            1, 0, 1, 3, 1, 3,
            0, 0, 0, 3, 2, 3
        };
        const double solidB[] = {
            1, 1, 0, 3, 2, 2
        };
        const double cutsB[] = {
            2, 0, 0, 3, 2, 1,
            1, 0, 1, 3, 3, 2
        };
        return newPair("20: B turned by a tiny angle",
            A_INTERSECTION_B, true,
            BOXES(solidA), NONE, BOXES(solidB), BOXES(cutsB),
            Oracle::rotation(2.333, 0.11, 0.748, -1.138),
            Oracle::rotation(1.0e-4, 0, 0, 1)
            .multiply(Oracle::translation(1, 0, 0)));
    }
    }
}
