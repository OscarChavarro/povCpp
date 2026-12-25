#ifndef __POV_RAY_HIT__
#define __POV_RAY_HIT__

#include "environment/intersection/hit/IntersectionCandidate.h"
#include "environment/intersection/hit/DetailMask.h"
#include "environment/intersection/hit/PostRayHitElement.h"
#include "vsdk/toolkit/environment/material/Material.h"
#include "vsdk/toolkit/common/color/ColorRgba.h"

// Read-only projection of IntersectionCandidate onto a record shaped like
// VITRAL's RayHit: the core fields below use exactly its names (p/n/t/u/v/
// hitDistance), so the two hit records can be diffed field by field. The
// remaining fields are povCpp/POV-Ray-specific extensions that VITRAL's
// RayHit does not have (see vitralNormalizationAnalysis.md, sec. 10).
//
// This does not replace Intersection/IntersectionAttributes as the storage
// format travelling through the depth queues; it is only built at the
// shading edge, from an already-resolved IntersectionCandidate.
class RayCastingHit {
  public:
    static constexpr int MAX_DETAIL_OWNERS = 8;

    // Same bit values as RayWithTracingState::DETAIL_* (see DetailMask.h): the
    // hit is the mask's authority at doExtraInformation time (VITRAL style -
    // see the scene binding's detail evaluation), even though the ray remains
    // the mask's pre-hit transport in povCpp.
    static constexpr int DETAIL_NONE = DetailMask::NONE;
    static constexpr int DETAIL_POINT = DetailMask::POINT;
    static constexpr int DETAIL_NORMAL = DetailMask::NORMAL;
    static constexpr int DETAIL_UV = DetailMask::UV;
    static constexpr int DETAIL_TANGENT = DetailMask::TANGENT;
    static constexpr int DETAIL_ALL = DetailMask::ALL;

    // --- core, same names as vsdk RayHit ---
    Vector3Dd p;
    Vector3Dd n;
    Vector3Dd t;          // surface tangent; povCpp does not compute this yet
    double u = 0.0;        // texture coordinates; povCpp computes these in the
    double v = 0.0;        // texture pipeline, not stored on the candidate
    double hitDistance = 0.0;
    int requiredDetailMask = DETAIL_NONE;
    int surfaceIndex = -1;

    // --- POV-specific extensions (no equivalent in vsdk RayHit) ---
    Geometry *hitSurface = nullptr;
    SurfaceDetailFamily hitSurfaceFamily = SurfaceDetailFamily::None;
    PostRayHitElement *hitBody = nullptr;
    PostRayHitElement *detailOwners[MAX_DETAIL_OWNERS] = {};
    int detailOwnerCount = 0;
    Material *material = nullptr;
    Material *objectTexture = nullptr;
    ColorRgba *objectColor = nullptr;
    bool noShadowFlag = false;
    bool materialUsesObjectLocalPoint = false;

    static RayCastingHit fromCandidate(const IntersectionCandidate &candidate, int requiredDetailMask);
    PostRayHitElement *popDetailOwner();
    PostRayHitElement *popDetailOwnerBack();
    bool needsPoint() const { return (requiredDetailMask & DETAIL_POINT) != 0; }
    bool needsNormal() const { return (requiredDetailMask & DETAIL_NORMAL) != 0; }
    bool needsUv() const { return (requiredDetailMask & DETAIL_UV) != 0; }
    bool needsTangent() const { return (requiredDetailMask & DETAIL_TANGENT) != 0; }
};

inline RayCastingHit
RayCastingHit::fromCandidate(const IntersectionCandidate &candidate, int requiredDetailMask)
{
    RayCastingHit hit;
    const Intersection &intersection = candidate.getIntersection();
    const IntersectionAttributes &attributes = candidate.getAttributes();

    hit.p = intersection.getPoint();
    hit.n = intersection.getNormal();
    hit.hitDistance = intersection.getT();
    hit.requiredDetailMask = requiredDetailMask;

    hit.hitSurface = attributes.getHitSurface();
    hit.hitSurfaceFamily = attributes.getHitSurfaceFamily();
    hit.hitBody = attributes.getHitBody();
    hit.surfaceIndex = attributes.getSurfaceIndex();
    hit.detailOwnerCount = attributes.getDetailOwnerCount();
    for (int i = 0; i < hit.detailOwnerCount; i++) {
        hit.detailOwners[i] = attributes.getDetailOwnerAt(i);
    }
    hit.material = attributes.getMaterial();
    hit.objectTexture = attributes.getObjectTexture();
    hit.objectColor = attributes.getObjectColor();
    hit.noShadowFlag = attributes.getNoShadowFlag();
    hit.materialUsesObjectLocalPoint = attributes.getMaterialUsesObjectLocalPoint();

    return hit;
}

inline PostRayHitElement *
RayCastingHit::popDetailOwner()
{
    if (detailOwnerCount <= 0) {
        return nullptr;
    }
    PostRayHitElement *owner = detailOwners[0];
    for (int i = 1; i < detailOwnerCount; i++) {
        detailOwners[i - 1] = detailOwners[i];
    }
    detailOwners[--detailOwnerCount] = nullptr;
    return owner;
}

inline PostRayHitElement *
RayCastingHit::popDetailOwnerBack()
{
    if (detailOwnerCount <= 0) {
        return nullptr;
    }
    PostRayHitElement *owner = detailOwners[--detailOwnerCount];
    detailOwners[detailOwnerCount] = nullptr;
    return owner;
}

#endif
