#ifndef __DIRECT_SURFACE_RECORD__
#define __DIRECT_SURFACE_RECORD__

#include "environment/intersection/hit/IntersectionCandidate.h"
#include "environment/intersection/ray/IntersectionTolerances.h"
#include "environment/intersection/ray/RayWithTracingState.h"
#include "environment/intersection/surface/QuadricIntersector.h"
#include "render/bakedScene/TraceableObject.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricCoefficients.h"
#include "vsdk/toolkit/environment/geometry/volume/QuadricRayExpansion.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

// The ray test of a direct surface: a TraceableObject that is one quadric,
// sphere or plane, with no CSG and no bounding or clipping shapes. It holds by
// value everything the test reads, so a table of records (one per traceable
// object, BakedScene::directSurfaces) answers it with one switch on the type
// and without visiting the object, cloning the ray or building a candidate for
// a hit that is not the nearest one.
//
// The arithmetic is that of BakedTrace over the same object, operation by
// operation, which the golden images require: the ray goes to object space
// and then to geometry space, the hit point comes back the same way, and the
// parameter is measured again on the world ray.
class DirectSurfaceRecord {
  public:
    enum class Type {
        None, // Not a direct surface: BakedTrace traces the object
        Quadric,
        Sphere,
        Plane,
    };

    // Crossings of one ray, in world space, in the order BakedTrace offers them
    class Crossings {
      public:
        int count;
        Vector3Dd point[2];
        double t[2];
        Crossings() : count(0), t{0.0, 0.0} {}
    };

    DirectSurfaceRecord() :
        type(Type::None), hasObjectTransform(false), hasGeometryTransform(false),
        quadricSquareTerm(false), noShadow(false), constant(0.0) {}
    explicit DirectSurfaceRecord(const TraceableObject &object);

    Type getType() const { return type; }
    bool getNoShadowFlag() const { return noShadow; }

    // The same for a caller that knows the type, with no switch.
    template <Type TYPE>
    bool firstHitOf(RayWithTracingState *ray, Vector3Dd &point, double &t) const;
    template <Type TYPE>
    void allCrossingsOf(RayWithTracingState *ray, Crossings &out) const;

    // The nearest crossing. False when there is none.
    bool firstHit(RayWithTracingState *ray, Vector3Dd &point, double &t) const;
    // Both crossings.
    void allCrossings(RayWithTracingState *ray, Crossings &out) const;
    // Fills in the candidate of a crossing of the object of this record.
    static void makeCandidate(const TraceableObject &object, const Vector3Dd &point, double t,
        IntersectionCandidate &out);

  private:
    Type type;
    bool hasObjectTransform;
    bool hasGeometryTransform;
    bool quadricSquareTerm;
    bool noShadow;
    QuadricCoefficients quadric;
    Vector3Dd normal; // Plane
    double constant; // Plane constant, or radius of the sphere
    Matrix4x4d worldToObject;
    Matrix4x4d objectToGeometry;
    Matrix4x4d geometryToObject;
    Matrix4x4d objectToWorld;

    void toGeometrySpace(const RayWithTracingState &ray, Vector3Dd &origin, Vector3Dd &direction) const;
    template <Type TYPE>
    bool depths(RayWithTracingState *ray, const Vector3Dd &origin, const Vector3Dd &direction,
        double &depth1, double &depth2) const;
    void toWorld(const RayWithTracingState &ray, const Vector3Dd &origin, const Vector3Dd &direction,
        double depth, Vector3Dd &point, double &t) const;
};

inline
DirectSurfaceRecord::DirectSurfaceRecord(const TraceableObject &object) :
    type(Type::None),
    hasObjectTransform(object.getHasObjectTransform()),
    hasGeometryTransform(object.getHasGeometryTransform()),
    quadricSquareTerm(object.getQuadricSquareTerm()),
    noShadow(object.getNoShadowFlag()),
    constant(0.0),
    worldToObject(object.getWorldToObject()),
    objectToGeometry(object.getObjectToGeometry()),
    geometryToObject(object.getGeometryToObject()),
    objectToWorld(object.getObjectToWorld())
{
    const bool traced = object.getKind() == BakedSceneTraceKind::DirectPrimitive ||
        object.getKind() == BakedSceneTraceKind::BoundedGeneric;
    if (!traced || !object.hasGeometry() || object.getCsgProgramIndex() >= 0 ||
        object.getHasBoundingShapes() || object.getHasClippingShapes()) {
        return;
    }
    switch (object.getDetailFamily()) {
    case SurfaceDetailFamily::Quadric:
        type = Type::Quadric;
        quadric = QuadricCoefficients(*static_cast<const QuadricSurface *>(object.getDetailSurface()));
        break;
    case SurfaceDetailFamily::Sphere:
        type = Type::Sphere;
        constant = static_cast<const ::Sphere *>(object.getDetailSurface())->getRadius();
        break;
    case SurfaceDetailFamily::Plane: {
        const InfinitePlane &plane =
            static_cast<const PlanarHalfSpace *>(object.getDetailSurface())->getBoundaryPlane();
        type = Type::Plane;
        normal = plane.getCoefficients();
        constant = plane.getConstantCoefficient();
        break;
    }
    default:
        break;
    }
}

inline void
DirectSurfaceRecord::toGeometrySpace(const RayWithTracingState &ray, Vector3Dd &origin, Vector3Dd &direction) const
{
    origin = ray.getOrigin();
    direction = ray.getDirection();
    if (hasObjectTransform) {
        origin = worldToObject.transformPoint(origin);
        direction = worldToObject.transformDirection(direction);
    }
    if (hasGeometryTransform) {
        origin = objectToGeometry.transformPoint(origin);
        direction = objectToGeometry.transformDirection(direction);
    }
}

// The depth interval of the surface, in the order of its POV intersector
template <DirectSurfaceRecord::Type TYPE>
inline bool
DirectSurfaceRecord::depths(RayWithTracingState *ray, const Vector3Dd &origin, const Vector3Dd &direction,
    double &depth1, double &depth2) const
{
    GeometryStatistics &statistics = *ray->getGeometryStatistics();
    switch (TYPE) {
    case Type::Quadric: {
        statistics.incrementRayQuadricTests();
        double a;
        double b;
        double c;
        if (!hasObjectTransform && !hasGeometryTransform) {
            // The products of the ray are shared by all these surfaces
            if (!ray->areQuadricConstantsCached()) {
                ray->makeRay();
            }
            a = QuadricRayExpansion::squareTerm(quadric, quadricSquareTerm,
                ray->getDirection2(), ray->getMixedDirectionDirection());
            b = QuadricRayExpansion::linearTerm(quadric, ray->getPositionDirection(), direction,
                ray->getMixedPositionDirection());
            c = QuadricRayExpansion::constantTerm(quadric,
                QuadricRayExpansion::constantTermWithoutMixed(quadric, ray->getPosition2(), origin),
                ray->getMixedPositionPosition());
        } else {
            a = QuadricRayExpansion::squareTerm(quadric, quadricSquareTerm,
                direction.multiply(direction), QuadricRayExpansion::mixedProducts(direction, direction));
            b = QuadricRayExpansion::linearTerm(quadric, origin.multiply(direction), direction,
                QuadricRayExpansion::symmetricMixedProducts(origin, direction));
            c = QuadricRayExpansion::constantTerm(quadric,
                QuadricRayExpansion::constantTermWithoutMixed(quadric, origin.multiply(origin), origin),
                QuadricRayExpansion::mixedProducts(origin, origin));
        }
        if (!QuadricSurface::solve(a, b, c, depth1, depth2) ||
            !QuadricIntersector::clipToRenderDepths(&depth1, &depth2)) {
            return false;
        }
        statistics.incrementRayQuadricTestsSucceeded();
        return true;
    }
    case Type::Sphere: {
        statistics.incrementRaySphereTests();
        const RayCrossingQuery query(IntersectionTolerances::SMALL_TOLERANCE,
            IntersectionTolerances::MAX_DISTANCE, IntersectionTolerances::SMALL_TOLERANCE,
            IntersectionTolerances::SMALL_TOLERANCE);
        if (::Sphere::intersectionRoots(origin, direction, constant, query, depth1, depth2) == 0) {
            return false;
        }
        statistics.incrementRaySphereTestsSucceeded();
        return true;
    }
    case Type::Plane: {
        statistics.incrementRayPlaneTests();
        double normalDotOrigin = normal.dotProduct(origin);
        normalDotOrigin += constant;
        normalDotOrigin *= -1.0;
        if (InfinitePlane::intersectionDepth(normalDotOrigin, normal.dotProduct(direction),
                IntersectionTolerances::SMALL_TOLERANCE, IntersectionTolerances::SMALL_TOLERANCE,
                IntersectionTolerances::MAX_DISTANCE, false, depth1) != RayFirstHitStatus::Hit) {
            return false;
        }
        statistics.incrementRayPlaneTestsSucceeded();
        depth2 = depth1;
        return depth1 > IntersectionTolerances::SMALL_TOLERANCE;
    }
    case Type::None:
        break;
    }
    return false;
}

inline void
DirectSurfaceRecord::toWorld(const RayWithTracingState &ray, const Vector3Dd &origin, const Vector3Dd &direction,
    double depth, Vector3Dd &point, double &t) const
{
    point = direction.multiply(depth).add(origin);
    if (hasGeometryTransform) {
        point = geometryToObject.transformPoint(point);
    }
    if (hasObjectTransform) {
        point = objectToWorld.transformPoint(point);
    }
    const Vector3Dd &rayDirection = ray.getDirection();
    t = point.subtract(ray.getOrigin()).dotProduct(rayDirection) / rayDirection.dotProduct(rayDirection);
}

template <DirectSurfaceRecord::Type TYPE>
inline bool
DirectSurfaceRecord::firstHitOf(RayWithTracingState *ray, Vector3Dd &point, double &t) const
{
    Vector3Dd origin;
    Vector3Dd direction;
    double depth1;
    double depth2;
    toGeometrySpace(*ray, origin, direction);
    if (!depths<TYPE>(ray, origin, direction, depth1, depth2)) {
        return false;
    }
    toWorld(*ray, origin, direction, depth1 < depth2 ? depth1 : depth2, point, t);
    return true;
}

template <DirectSurfaceRecord::Type TYPE>
inline void
DirectSurfaceRecord::allCrossingsOf(RayWithTracingState *ray, Crossings &out) const
{
    Vector3Dd origin;
    Vector3Dd direction;
    double depth1;
    double depth2;
    toGeometrySpace(*ray, origin, direction);
    out.count = 0;
    if (!depths<TYPE>(ray, origin, direction, depth1, depth2)) {
        return;
    }
    toWorld(*ray, origin, direction, depth1, out.point[0], out.t[0]);
    out.count = 1;
    if (depth2 != depth1) {
        toWorld(*ray, origin, direction, depth2, out.point[1], out.t[1]);
        out.count = 2;
    }
}

inline bool
DirectSurfaceRecord::firstHit(RayWithTracingState *ray, Vector3Dd &point, double &t) const
{
    switch (type) {
    case Type::Quadric: return firstHitOf<Type::Quadric>(ray, point, t);
    case Type::Sphere: return firstHitOf<Type::Sphere>(ray, point, t);
    case Type::Plane: return firstHitOf<Type::Plane>(ray, point, t);
    case Type::None: break;
    }
    return false;
}

inline void
DirectSurfaceRecord::allCrossings(RayWithTracingState *ray, Crossings &out) const
{
    switch (type) {
    case Type::Quadric: allCrossingsOf<Type::Quadric>(ray, out); break;
    case Type::Sphere: allCrossingsOf<Type::Sphere>(ray, out); break;
    case Type::Plane: allCrossingsOf<Type::Plane>(ray, out); break;
    case Type::None: out.count = 0; break;
    }
}

inline void
DirectSurfaceRecord::makeCandidate(const TraceableObject &object, const Vector3Dd &point, double t,
    IntersectionCandidate &out)
{
    out = IntersectionCandidate();
    out.getIntersection().setT(t);
    out.getIntersection().setPoint(point);
    out.getAttributes().setHitSurface(object.getDetailSurface(), object.getDetailFamily());
    out.getAttributes().setMaterial(object.getGeometryMaterial());
    out.getAttributes().setObjectTexture(object.getObjectTexture());
    out.getAttributes().setObjectColor(object.getObjectColor());
    out.getAttributes().setNoShadowFlag(object.getNoShadowFlag());
    out.getAttributes().setHitBody(object.getObject());
}

#endif
