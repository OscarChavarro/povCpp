#ifndef __VULKAN_POVRAY_GEOMETRY__
#define __VULKAN_POVRAY_GEOMETRY__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanBodyIndex.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"

#include "render/vulkan14/VulkanPovrayBounds.h"
#include "render/vulkan14/VulkanPovrayFrame.h"

class ConstructiveSolidGeometry;
class Material;
class Vector3Dd;
class PovrayBody;
class Scene;
class VulkanPovrayMaterials;

/**
The bodies of a POV scene in the tables that `povrayBodies.glsl` documents:
the surfaces of its solids, each one with the conditions that tell which of
its crossings belong to them.
*/
class VulkanPovrayGeometry {
  private:
    // A frame that contains the one of a surface: its map to the next frame
    // outwards, and where its solids can be, before that map
    class Level {
      public:
        const Level *outer;
        const Matrix4x4d *transformation;
        VulkanPovrayBounds limit;

        Level(const Level *outer, const Matrix4x4d *transformation, const VulkanPovrayBounds &limit) :
            outer(outer), transformation(transformation), limit(limit)
        {
        }
    };

    // What the surfaces of a body share
    class SurfaceOwner {
      public:
        const PovrayBody *body;
        // The one of the scene that contains it
        const PovrayBody *outermost;
        // Its bounding shapes, or -1
        int boundingShapes;
    };

    VulkanGeometryTables tables;
    VulkanBodyIndex index;
    VulkanPovrayMaterials &materials;
    java::ArrayList<java::String> unsupportedFeatures;
    // Record of the geometry of each surface, and body that tests its interior
    java::HashMap<const PovrayBody *, int> geometries;
    java::HashMap<const PovrayBody *, int> testers;
    // Where the bodies of a bounding shape go, instead of the scene
    java::ArrayList<int> *boundingBodies;

    void addUnsupported(const char *feature);
    // The triangles that are not inverted
    int packMesh(const PovrayBody &body);
    // The plane of a normal and a point, in the frame of a placement: a body
    // without appearance
    VulkanBodyRecord addPlane(const Vector3Dd &normal, const Vector3Dd &point, int placement,
        double tolerance, int condition, int boundingShapes);
    // -1 for a geometry without a shader
    int addGeometry(const PovrayBody &body);
    int addInformation(int condition, int boundingShapes, bool isInverted, double tolerance);
    int addInformation(const PovrayBody &body, int condition, int boundingShapes);
    // The body that only serves to know which points are inside of a surface
    int addTester(const PovrayBody &body, const VulkanPovrayFrame &frame);

    // Conditions: each function gives the entry of the instructions that go
    // to `inside` or to `outside`
    int addCondition(const PovrayBody &body, const VulkanPovrayFrame &outer, int inside, int outside);
    int addCsgCondition(
        const ConstructiveSolidGeometry &csg, const VulkanPovrayFrame &frame, int inside, int outside);

    int addBoundingShape(const PovrayBody &shape, const VulkanPovrayFrame &frame);
    void addBody(const PovrayBody &body, const VulkanPovrayFrame &outer, int condition,
        const java::ArrayList<int> &outerBoundingShapes, const Level *outerLevel, const PovrayBody &outermost);
    void addCsg(const ConstructiveSolidGeometry &csg, const VulkanPovrayFrame &frame, int condition,
        const Level *level, const SurfaceOwner &owner, const Material *material);
    // An inverted triangle is its plane without the triangle
    void addInvertedTriangles(const PovrayBody &body, const VulkanPovrayFrame &frame, int condition,
        const VulkanPovrayBounds &bounds, const SurfaceOwner &owner, const Material *material, bool isOperand);
    // The last step of a surface: in the scene or in a bounding shape
    void addSurfaceRecord(VulkanBodyRecord record, const VulkanPovrayBounds &bounds,
        const SurfaceOwner &owner, const Material *material, bool isOperand);
    void addSurface(const PovrayBody &body, const VulkanPovrayFrame &frame, int condition,
        const Level *level, const SurfaceOwner &owner, const Material *material, bool isOperand);

  public:
    explicit VulkanPovrayGeometry(VulkanPovrayMaterials &materials);

    void build(const Scene &scene);
    const VulkanGeometryTables &getTables() const { return tables; }
    // What has no shader, a line each; then the scene cannot be rendered
    const java::ArrayList<java::String> &getUnsupportedFeatures() const { return unsupportedFeatures; }
};

#endif
