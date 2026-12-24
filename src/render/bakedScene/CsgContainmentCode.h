#ifndef __CSG_CONTAINMENT_CODE__
#define __CSG_CONTAINMENT_CODE__

#include "java/util/ArrayList.txx"
#include "render/bakedScene/BakedSceneKinds.h"
#include "render/bakedScene/CsgOperandRecord.h"

class CsgProgram;

// Point containment of the operands of a CSG program, compiled to a flat
// bytecode: the tree of nested programs in postfix order, over one contiguous
// table of coefficients. Each test says where to go on when the point is
// inside and when it is outside, so the operands that can not change the
// answer are jumped over, as the recursive evaluation of CsgContainmentTest
// does, without calls nor visits to the operand records.
//
// The arithmetic is that of the surface intersectors, operation by operation:
// transforms are applied one after the other, not composed.
class CsgContainmentCode {
  public:
    CsgContainmentCode() {}

    // Compiles the operands of a program, with those of its nested programs.
    void compile(const CsgProgram &program, const java::ArrayList<CsgProgram *> &programs);
    // Whether the point is not outside an operand of the compiled program.
    bool isInside(long int operand, const Vector3Dd &point, double tolerance) const;

  private:
    enum class Operation {
        Transform, // Point of the next level, in the space of a nested operand
        Bounds,
        Quadric,
        Plane,
        Sphere,
        InvertedSphere,
        Operand, // Any other surface: its record answers
    };

    class Instruction {
      public:
        Operation operation = Operation::Operand;
        int level = 0; // Of the point it reads
        int coefficients = 0; // First one, or index in otherOperands
        int ifInside = 0; // Next instruction, or one of the two ends
        int ifOutside = 0;
    };

    static constexpr int END_INSIDE = -1;
    static constexpr int END_OUTSIDE = -2;
    static constexpr int MAXIMUM_LEVELS = 16;

    java::ArrayList<Instruction> instructions;
    java::ArrayList<double> coefficients;
    java::ArrayList<const CsgOperandRecord *> otherOperands;
    java::ArrayList<int> entries; // First instruction of each operand

    int add(Operation operation, int level, int firstCoefficient, int ifInside, int ifOutside);
    void addVector(const Vector3Dd &value);
    int compileTransform(const CsgOperandRecord &operand, int level, int next);
    int compileSurface(const CsgOperandRecord &operand, int level, int ifInside, int ifOutside);
    int compileOperand(const CsgOperandRecord &operand, const java::ArrayList<CsgProgram *> &programs, int level,
        int ifInside, int ifOutside);
    int compileProgram(const CsgProgram &program, const java::ArrayList<CsgProgram *> &programs, int level,
        int ifInside, int ifOutside);
};

inline bool
CsgContainmentCode::isInside(long int operand, const Vector3Dd &point, double tolerance) const
{
    Vector3Dd points[MAXIMUM_LEVELS];
    points[0] = point;
    int next = entries.get(operand);
    while (next >= 0) {
        const Instruction &instruction = instructions.get(next);
        const Vector3Dd &p = points[instruction.level];
        const double x = p.x();
        const double y = p.y();
        const double z = p.z();
        const double *c = instruction.operation == Operation::Operand ? nullptr :
            &coefficients.get(instruction.coefficients);
        bool inside = true;
        switch (instruction.operation) {
        case Operation::Transform:
            points[instruction.level + 1] = Vector3Dd(
                c[0] * x + c[1] * y + c[2] * z + c[3],
                c[4] * x + c[5] * y + c[6] * z + c[7],
                c[8] * x + c[9] * y + c[10] * z + c[11]);
            break;
        case Operation::Bounds:
            inside = x >= c[0] - tolerance && x <= c[3] + tolerance &&
                y >= c[1] - tolerance && y <= c[4] + tolerance &&
                z >= c[2] - tolerance && z <= c[5] + tolerance;
            break;
        case Operation::Quadric: {
            double value = (x * c[0] + y * c[1] + z * c[2]) + c[3];
            value += (x * x) * c[4] + (y * y) * c[5] + (z * z) * c[6];
            value += c[7] * x * y + c[8] * x * z + c[9] * y * z;
            inside = value < tolerance;
            break;
        }
        case Operation::Plane:
            inside = (x * c[0] + y * c[1] + z * c[2]) + c[3] <= tolerance;
            break;
        case Operation::Sphere:
            inside = (x * x + y * y + z * z) - c[0] < tolerance;
            break;
        case Operation::InvertedSphere:
            inside = (x * x + y * y + z * z) - c[0] > tolerance;
            break;
        case Operation::Operand:
            inside = otherOperands.get(instruction.coefficients)->containment(p, tolerance) !=
                RayCastingContainment::OUTSIDE;
            break;
        }
        next = inside ? instruction.ifInside : instruction.ifOutside;
    }
    return next == END_INSIDE;
}

#endif
