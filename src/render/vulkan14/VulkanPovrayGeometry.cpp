#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryPackers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolynomialSurfacePacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanTriangleMeshPacker.h"

#include "environment/intersection/ProjectedTriangleTraversal.h"
#include "environment/material/povray/PovRayMaterial.h"
#include "environment/scene/RayCastingComposite.h"
#include "environment/scene/Scene.h"
#include "environment/scene/constructiveSolidGeometry/ConstructiveSolidGeometry.h"
#include "environment/scene/constructiveSolidGeometry/CsgOperand.h"
#include "render/vulkan14/VulkanPovrayGeometry.h"
#include "render/vulkan14/VulkanPovrayMaterials.h"
#include "render/vulkan14/VulkanPovrayRegions.h"

// Of `povrayBodies.glsl`
static const int CONDITION_ACCEPT = -1;
static const int CONDITION_REJECT = -2;

VulkanPovrayGeometry::VulkanPovrayGeometry(VulkanPovrayMaterials &materials) :
    materials(materials), boundingBodies(nullptr)
{
}

void
VulkanPovrayGeometry::addUnsupported(const char *feature)
{
    const java::String text(feature);
    for (long int i = 0; i < unsupportedFeatures.size(); i++) {
        if (unsupportedFeatures.get(i).equals(text)) {
            return;
        }
    }
    unsupportedFeatures.add(text);
}

void
VulkanPovrayGeometry::build(const Scene &scene)
{
    for (int i = 0; i < VulkanBodyIndex::HEADER_SIZE; i++) {
        tables.addInteger(0);
    }
    const java::ArrayList<int> noBoundingShapes;
    const java::ArrayList<PovrayBody *> &objects = scene.getObjects();
    // Of two surfaces at one distance the CPU shows the one of the last object
    for (long int i = objects.size() - 1; i >= 0; i--) {
        if (objects.get(i) != nullptr) {
            addBody(*objects.get(i), VulkanPovrayFrame(), CONDITION_ACCEPT, noBoundingShapes, nullptr,
                *objects.get(i));
        }
    }
    index.write(tables, static_cast<int>(tables.getBodies().size()));
}

int
VulkanPovrayGeometry::packMesh(const PovrayBody &body)
{
    const ProjectedTriangleTraversal &triangles = *body.getTriangleTraversal();
    java::ArrayList<double> positions;
    java::ArrayList<double> normals;
    java::ArrayList<double> textureCoordinates;
    for (int i = 0; i < triangles.getTriangleCount(); i++) {
        if (triangles.isDegenerate(i) || triangles.isInverted(i)) {
            continue;
        }
        Vector3Dd points[3];
        triangles.getTrianglePoints(i, points[0], points[1], points[2]);
        const Vector3Dd normal = triangles.getTriangleNormal(i);
        for (int k = 0; k < 3; k++) {
            positions.add(points[k].x());
            positions.add(points[k].y());
            positions.add(points[k].z());
            normals.add(normal.x());
            normals.add(normal.y());
            normals.add(normal.z());
            textureCoordinates.add(0.0);
            textureCoordinates.add(0.0);
        }
    }
    return VulkanTriangleMeshPacker::packTriangles(positions, normals, textureCoordinates, tables, false);
}

int
VulkanPovrayGeometry::addGeometry(const PovrayBody &body)
{
    const int *known = geometries.get(&body);
    if (known != nullptr) {
        return *known;
    }
    const int geometry = body.getSurfaceFamily() == SurfaceDetailFamily::Mesh ?
        packMesh(body) : VulkanGeometryPackers::pack(*body.getSurface(), tables);
    if (geometry < 0) {
        addUnsupported("a geometry without a shader");
    }
    geometries.put(&body, geometry);
    return geometry;
}

int
VulkanPovrayGeometry::addInformation(int condition, int boundingShapes, bool isInverted, double tolerance)
{
    const int place = tables.addInteger(condition);
    tables.addInteger(boundingShapes);
    tables.addInteger(isInverted ? 1 : 0);
    tables.addInteger(tables.addNumber(tolerance));
    return place;
}

int
VulkanPovrayGeometry::addInformation(const PovrayBody &body, int condition, int boundingShapes)
{
    double tolerance = VulkanPovrayRegions::TOLERANCE;
    if (body.getSurfaceFamily() == SurfaceDetailFamily::Polynomial) {
        tolerance *= VulkanPolynomialSurfacePacker::getScale(
            *static_cast<const PolynomialSurface *>(body.getSurface()));
    }
    return addInformation(condition, boundingShapes, body.isSurfaceInverted(), tolerance);
}

int
VulkanPovrayGeometry::addTester(const PovrayBody &body, const VulkanPovrayFrame &frame)
{
    // The same body may be in two frames: bounding shapes are tested in the
    // one of the object, and also in the one around it
    const int *known = testers.get(&body);
    if (known != nullptr) {
        const int placement = tables.getBodies().get(*known).placement;
        bool isSame = true;
        for (int i = 0; i < 12 && isSame; i++) {
            isSame = tables.getNumbers().get(placement + i) == frame.getInverse().get(i / 4, i % 4);
        }
        if (isSame) {
            return *known;
        }
    }
    const int geometry = addGeometry(body);
    if (geometry < 0) {
        return -1;
    }
    VulkanBodyRecord record;
    record.geometry = geometry;
    record.csg = addInformation(body, CONDITION_ACCEPT, -1);
    record.placement = tables.addPlacement(frame.getForward(), frame.getInverse());
    record.appearance = -1;
    const int tester = tables.addBody(record);
    testers.put(&body, tester);
    return tester;
}

int
VulkanPovrayGeometry::addCsgCondition(
    const ConstructiveSolidGeometry &csg, const VulkanPovrayFrame &frame, int inside, int outside)
{
    const java::ArrayList<CsgOperand *> &operands = csg.getOperands();
    if (operands.size() == 0) {
        return outside;
    }
    const bool isUnion = csg.getGeometryType() == CsgOperation::UNION;
    int entry = isUnion ? outside : inside;
    for (long int i = operands.size() - 1; i >= 0; i--) {
        entry = isUnion ? addCondition(*operands.get(i), frame, inside, entry) :
            addCondition(*operands.get(i), frame, entry, outside);
    }
    return entry;
}

int
VulkanPovrayGeometry::addCondition(
    const PovrayBody &body, const VulkanPovrayFrame &outer, int inside, int outside)
{
    if (inside == outside) {
        return inside;
    }
    const VulkanPovrayFrame objectFrame =
        outer.entered(body.getTransformation(), body.getTransformationInverse());
    int entry = outside;
    const RayCastingComposite *composite = dynamic_cast<const RayCastingComposite *>(&body);
    if (composite != nullptr) {
        for (long int i = 0; i < composite->getSimpleBodies().size(); i++) {
            entry = addCondition(*composite->getSimpleBodies().get(i), objectFrame, inside, entry);
        }
    } else {
        const VulkanPovrayFrame frame =
            objectFrame.entered(body.getGeometryTransformation(), body.getGeometryTransformationInverse());
        if (body.getCsg() != nullptr) {
            entry = addCsgCondition(*body.getCsg(), frame, inside, outside);
        } else if (body.getSurface() != nullptr && body.getSurfaceFamily() != SurfaceDetailFamily::Mesh &&
            body.getSurfaceFamily() != SurfaceDetailFamily::BicubicPatch) {
            if (body.getSurfaceFamily() == SurfaceDetailFamily::Generic) {
                addUnsupported("the interior of a geometry that is not of POV-Ray 1.0");
            }
            const int tester = addTester(body, frame);
            entry = tables.addInteger(tester);
            tables.addInteger(inside);
            tables.addInteger(outside);
        }
    }
    // The regions of a body are in the frame around it
    for (long int i = 0; i < body.getClippingShapes().size(); i++) {
        entry = addCondition(*body.getClippingShapes().get(i), outer, entry, outside);
    }
    for (long int i = 0; i < body.getBoundingShapes().size(); i++) {
        entry = addCondition(*body.getBoundingShapes().get(i), outer, entry, outside);
    }
    return entry;
}

int
VulkanPovrayGeometry::addBoundingShape(const PovrayBody &shape, const VulkanPovrayFrame &frame)
{
    java::ArrayList<int> bodies;
    java::ArrayList<int> *const previous = boundingBodies;
    const java::ArrayList<int> noBoundingShapes;
    boundingBodies = &bodies;
    addBody(shape, frame, CONDITION_ACCEPT, noBoundingShapes, nullptr, shape);
    boundingBodies = previous;

    const int condition = addCondition(shape, frame, CONDITION_ACCEPT, CONDITION_REJECT);
    const int place = tables.addInteger(condition);
    tables.addInteger(static_cast<int>(bodies.size()));
    for (long int i = 0; i < bodies.size(); i++) {
        tables.addInteger(bodies.get(i));
    }
    return place;
}

void
VulkanPovrayGeometry::addBody(const PovrayBody &body, const VulkanPovrayFrame &outer, int condition,
    const java::ArrayList<int> &outerBoundingShapes, const Level *outerLevel, const PovrayBody &outermost)
{
    VulkanPovrayBounds clippedBounds;
    for (long int i = 0; i < body.getClippingShapes().size(); i++) {
        const PovrayBody &shape = *body.getClippingShapes().get(i);
        condition = addCondition(shape, outer, condition, CONDITION_REJECT);
        clippedBounds = VulkanPovrayRegions::ofBody(shape, clippedBounds);
    }
    const Level clippedLevel(outerLevel, nullptr, clippedBounds);
    const Level objectLevel(&clippedLevel, body.getTransformation(), VulkanPovrayBounds());
    const VulkanPovrayFrame objectFrame =
        outer.entered(body.getTransformation(), body.getTransformationInverse());

    // POV tests the bounding shapes with the ray of the object
    java::ArrayList<int> boundingShapes(outerBoundingShapes);
    for (long int i = 0; i < body.getBoundingShapes().size(); i++) {
        boundingShapes.add(addBoundingShape(*body.getBoundingShapes().get(i), objectFrame));
    }

    // At equal distances, POV sees the last part of a composite and of a
    // solid; the shaders see the first body
    const RayCastingComposite *composite = dynamic_cast<const RayCastingComposite *>(&body);
    if (composite != nullptr) {
        for (long int i = composite->getSimpleBodies().size() - 1; i >= 0; i--) {
            addBody(*composite->getSimpleBodies().get(i), objectFrame, condition, boundingShapes,
                &objectLevel, outermost);
        }
        return;
    }

    SurfaceOwner owner;
    owner.body = &body;
    owner.outermost = &outermost;
    owner.boundingShapes = -1;
    if (boundingShapes.size() > 0) {
        owner.boundingShapes = tables.addInteger(static_cast<int>(boundingShapes.size()));
        for (long int i = 0; i < boundingShapes.size(); i++) {
            tables.addInteger(boundingShapes.get(i));
        }
    }
    const Level geometryLevel(&objectLevel, body.getGeometryTransformation(), VulkanPovrayBounds());
    const VulkanPovrayFrame frame =
        objectFrame.entered(body.getGeometryTransformation(), body.getGeometryTransformationInverse());
    if (body.getCsg() != nullptr) {
        addCsg(*body.getCsg(), frame, condition, &geometryLevel, owner, body.getGeometryMaterial());
    } else if (body.getSurface() != nullptr) {
        addSurface(body, frame, condition, &geometryLevel, owner, body.getGeometryMaterial(), false);
    }
}

void
VulkanPovrayGeometry::addCsg(const ConstructiveSolidGeometry &csg, const VulkanPovrayFrame &frame,
    int condition, const Level *level, const SurfaceOwner &owner, const Material *material)
{
    const java::ArrayList<CsgOperand *> &operands = csg.getOperands();
    const bool isUnion = csg.getGeometryType() == CsgOperation::UNION;
    const Level solidLevel(level, nullptr,
        isUnion ? VulkanPovrayBounds() : VulkanPovrayRegions::ofCsg(csg, VulkanPovrayBounds()));
    for (long int i = operands.size() - 1; i >= 0; i--) {
        const CsgOperand &operand = *operands.get(i);
        int operandCondition = condition;
        for (long int k = 0; k < operands.size() && !isUnion; k++) {
            if (k != i) {
                operandCondition =
                    addCondition(*operands.get(k), frame, operandCondition, CONDITION_REJECT);
            }
        }
        if (operandCondition == CONDITION_REJECT) {
            continue;
        }
        const VulkanPovrayFrame operandFrame =
            frame.entered(operand.getTransformation(), operand.getTransformationInverse());
        const Level operandLevel(&solidLevel, operand.getTransformation(), VulkanPovrayBounds());
        const Material *operandMaterial = operand.getMaterial() != nullptr ? operand.getMaterial() : material;
        if (operand.getCsg() != nullptr) {
            addCsg(*operand.getCsg(), operandFrame, operandCondition, &operandLevel, owner, operandMaterial);
        } else if (operand.getSurface() != nullptr) {
            addSurface(operand, operandFrame, operandCondition, &operandLevel, owner, operandMaterial, true);
        }
    }
}

void
VulkanPovrayGeometry::addSurface(const PovrayBody &body, const VulkanPovrayFrame &frame, int condition,
    const Level *level, const SurfaceOwner &owner, const Material *material, bool isOperand)
{
    // Where the surface is, from its frame to the world
    VulkanPovrayBounds bounds = VulkanPovrayRegions::ofSurface(body, VulkanPovrayBounds());
    for (const Level *l = level; l != nullptr && !bounds.isEmpty(); l = l->outer) {
        bounds.intersect(l->limit);
        if (l->transformation != nullptr && !bounds.isEmpty()) {
            const Matrix4x4d forward = l->transformation->transpose();
            bounds = bounds.transformed(&forward);
        }
    }
    if (bounds.isEmpty()) {
        return;
    }
    if (body.getSurfaceFamily() == SurfaceDetailFamily::Mesh) {
        addInvertedTriangles(body, frame, condition, bounds, owner, material, isOperand);
        bool hasTriangles = false;
        for (int i = 0; i < body.getTriangleTraversal()->getTriangleCount(); i++) {
            hasTriangles = hasTriangles ||
                !(body.getTriangleTraversal()->isInverted(i) || body.getTriangleTraversal()->isDegenerate(i));
        }
        if (!hasTriangles) {
            return;
        }
    }
    const int geometry = addGeometry(body);
    if (geometry < 0) {
        return;
    }
    VulkanBodyRecord record;
    record.geometry = geometry;
    record.csg = addInformation(body, condition, owner.boundingShapes);
    record.placement = tables.addPlacement(frame.getForward(), frame.getInverse());
    addSurfaceRecord(record, bounds, owner, material, isOperand);
}

VulkanBodyRecord
VulkanPovrayGeometry::addPlane(const Vector3Dd &normal, const Vector3Dd &point, int placement,
    double tolerance, int condition, int boundingShapes)
{
    const InfinitePlane plane(normal.x(), normal.y(), normal.z(), -normal.dotProduct(point));
    VulkanBodyRecord record;
    record.geometry = VulkanGeometryPackers::pack(plane, tables);
    record.csg = addInformation(condition, boundingShapes, false, tolerance);
    record.placement = placement;
    record.appearance = -1;
    return record;
}

void
VulkanPovrayGeometry::addInvertedTriangles(const PovrayBody &body, const VulkanPovrayFrame &frame,
    int condition, const VulkanPovrayBounds &bounds, const SurfaceOwner &owner, const Material *material,
    bool isOperand)
{
    const ProjectedTriangleTraversal &triangles = *body.getTriangleTraversal();
    int placement = -1;
    for (int i = 0; i < triangles.getTriangleCount(); i++) {
        if (!triangles.isInverted(i) || triangles.isDegenerate(i)) {
            continue;
        }
        if (placement < 0) {
            placement = tables.addPlacement(frame.getForward(), frame.getInverse());
        }
        Vector3Dd points[3];
        triangles.getTrianglePoints(i, points[0], points[1], points[2]);
        const Vector3Dd normal = triangles.getTriangleNormal(i);
        // The triangle is where a point is inside of the planes of its sides
        int entry = CONDITION_REJECT;
        for (int k = 0; k < 3; k++) {
            const Vector3Dd &begin = points[k];
            Vector3Dd side = points[(k + 1) % 3].subtract(begin).crossProduct(normal);
            if (side.dotProduct(points[(k + 2) % 3].subtract(begin)) > 0.0) {
                side = side.multiply(-1.0);
            }
            const int tester =
                tables.addBody(addPlane(side.normalized(), begin, placement, 0.0, CONDITION_ACCEPT, -1));
            const int place = tables.addInteger(tester);
            tables.addInteger(entry);
            tables.addInteger(condition);
            entry = place;
        }
        addSurfaceRecord(
            addPlane(normal, points[0], placement, VulkanPovrayRegions::TOLERANCE, entry, owner.boundingShapes),
            bounds, owner, material, isOperand);
    }
}

void
VulkanPovrayGeometry::addSurfaceRecord(VulkanBodyRecord record, const VulkanPovrayBounds &bounds,
    const SurfaceOwner &owner, const Material *material, bool isOperand)
{
    record.appearance = -1;
    if (boundingBodies != nullptr) {
        boundingBodies->add(tables.addBody(record));
        return;
    }
    const Material *visible = material != nullptr ? material : owner.body->getObjectTexture();
    if (visible == nullptr) {
        addUnsupported("a body without texture");
        return;
    }
    // The textures of the operands move with the outermost body
    record.appearance = materials.addAppearance(*static_cast<const PovRayMaterial *>(visible),
        owner.body->getNoShadowFlag(),
        material != nullptr && isOperand ? owner.outermost->getTransformationInverse() : nullptr,
        owner.body->getObjectColor());
    const int bodyIndex = tables.addBody(record);
    const VulkanPovrayBounds enclosing = bounds.expandedForSinglePrecision();
    if (enclosing.isFinite()) {
        double box[6];
        for (int a = 0; a < 3; a++) {
            box[a] = enclosing.getMinimum(a);
            box[3 + a] = enclosing.getMaximum(a);
        }
        index.addBounded(bodyIndex, box);
    } else {
        index.addUnbounded(bodyIndex);
    }
}
