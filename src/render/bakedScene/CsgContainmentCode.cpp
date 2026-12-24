#include "java/lang/IllegalStateException.h"
#include "render/bakedScene/CsgContainmentCode.h"
#include "render/bakedScene/CsgProgram.h"

int
CsgContainmentCode::add(Operation operation, int level, int firstCoefficient, int ifInside, int ifOutside)
{
    Instruction instruction;
    instruction.operation = operation;
    instruction.level = level;
    instruction.coefficients = firstCoefficient;
    instruction.ifInside = ifInside;
    instruction.ifOutside = ifOutside;
    instructions.add(instruction);
    return (int)instructions.size() - 1;
}

void
CsgContainmentCode::addVector(const Vector3Dd &value)
{
    coefficients.add(value.x());
    coefficients.add(value.y());
    coefficients.add(value.z());
}

int
CsgContainmentCode::compileTransform(const CsgOperandRecord &operand, int level, int next)
{
    const int first = (int)coefficients.size();
    const Matrix4x4d &matrix = operand.getLocalToObject();
    // The products of Matrix4x4d::transformPoint
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 4; column++) {
            coefficients.add(matrix.get(column, row));
        }
    }
    return add(Operation::Transform, level, first, next, next);
}

int
CsgContainmentCode::compileSurface(const CsgOperandRecord &operand, int level, int ifInside, int ifOutside)
{
    const int first = (int)coefficients.size();
    switch (operand.getDetailFamily()) {
    case SurfaceDetailFamily::Quadric: {
        const QuadricSurface &quadric = *static_cast<const QuadricSurface *>(operand.getDetailSurface());
        addVector(quadric.linearCoefficients());
        coefficients.add(quadric.constantCoefficient());
        addVector(quadric.squareCoefficients());
        addVector(quadric.mixedCoefficients());
        return add(Operation::Quadric, level, first, ifInside, ifOutside);
    }
    case SurfaceDetailFamily::Plane: {
        const InfinitePlane &plane =
            static_cast<const PlanarHalfSpace *>(operand.getDetailSurface())->getBoundaryPlane();
        addVector(plane.getCoefficients());
        coefficients.add(plane.getConstantCoefficient());
        return add(Operation::Plane, level, first, ifInside, ifOutside);
    }
    case SurfaceDetailFamily::Sphere:
        coefficients.add(static_cast<const Sphere *>(operand.getDetailSurface())->getRadiusSquared());
        return add(operand.getIntersectionState()->isInverted() ? Operation::InvertedSphere : Operation::Sphere,
            level, first, ifInside, ifOutside);
    default:
        otherOperands.add(&operand);
        return add(Operation::Operand, level, (int)otherOperands.size() - 1, ifInside, ifOutside);
    }
}

int
CsgContainmentCode::compileOperand(const CsgOperandRecord &operand, const java::ArrayList<CsgProgram *> &programs,
    int level, int ifInside, int ifOutside)
{
    const auto compilePlane = [&](int planeLevel) {
        const int first = (int)coefficients.size();
        addVector(operand.getPlaneNormal());
        coefficients.add(operand.getPlaneDistance());
        return add(Operation::Plane, planeLevel, first, ifInside, ifOutside);
    };
    if (level + 1 >= MAXIMUM_LEVELS) {
        throw java::IllegalStateException("CSG nested too deep");
    }
    switch (operand.getKind()) {
    case BakedSceneCsgOperandKind::Empty:
        return ifOutside;
    case BakedSceneCsgOperandKind::DirectPlane:
        return compilePlane(level);
    case BakedSceneCsgOperandKind::TransformedPlane:
        return compileTransform(operand, level, compilePlane(level + 1));
    case BakedSceneCsgOperandKind::NestedCsg:
        return compileProgram(*programs.get(operand.getNestedCsgProgramIndex()), programs, level,
            ifInside, ifOutside);
    case BakedSceneCsgOperandKind::TransformedNestedCsg:
        return compileTransform(operand, level,
            compileProgram(*programs.get(operand.getNestedCsgProgramIndex()), programs, level + 1,
                ifInside, ifOutside));
    case BakedSceneCsgOperandKind::TransformedQuadric:
    case BakedSceneCsgOperandKind::TransformedSphere:
    case BakedSceneCsgOperandKind::TransformedPrimitive:
        return compileTransform(operand, level, compileSurface(operand, level + 1, ifInside, ifOutside));
    case BakedSceneCsgOperandKind::DirectAnnotatedPrimitive:
    case BakedSceneCsgOperandKind::DirectPrimitive:
        return operand.hasGeometry() ? compileSurface(operand, level, ifInside, ifOutside) : ifOutside;
    }
    return ifOutside;
}

// From the last operand to the first, so where each one goes on is known.
int
CsgContainmentCode::compileProgram(const CsgProgram &program, const java::ArrayList<CsgProgram *> &programs,
    int level, int ifInside, int ifOutside)
{
    const java::ArrayList<CsgOperandRecord> &operands = program.getOperands();
    if (operands.size() == 0) {
        return ifOutside;
    }
    const bool disjoint = program.getPlanKind() == BakedSceneCsgPlanKind::DisjointBoundedUnion;
    const CsgOperation operation = disjoint ? CsgOperation::UNION : program.getGeometryType();
    // Where the fold ends when no operand has decided it
    int next = operation == CsgOperation::UNION ? ifOutside : ifInside;
    for (long int i = operands.size() - 1; i >= 0; i--) {
        const CsgOperandRecord &operand = operands.get(i);
        if (operation == CsgOperation::UNION) {
            const int test = compileOperand(operand, programs, level, ifInside, next);
            if (disjoint) {
                const int first = (int)coefficients.size();
                addVector(operand.getBakedBounds().getMin());
                addVector(operand.getBakedBounds().getMax());
                next = add(Operation::Bounds, level, first, test, next);
            } else {
                next = test;
            }
        } else if (operation == CsgOperation::INTERSECTION || i == 0) {
            next = compileOperand(operand, programs, level, next, ifOutside);
        } else {
            next = compileOperand(operand, programs, level, ifOutside, next);
        }
    }
    return next;
}

void
CsgContainmentCode::compile(const CsgProgram &program, const java::ArrayList<CsgProgram *> &programs)
{
    instructions.clear();
    coefficients.clear();
    otherOperands.clear();
    entries.clear();
    for (long int i = 0; i < program.getOperands().size(); i++) {
        entries.add(compileOperand(program.getOperands().get(i), programs, 0, END_INSIDE, END_OUTSIDE));
    }
}
