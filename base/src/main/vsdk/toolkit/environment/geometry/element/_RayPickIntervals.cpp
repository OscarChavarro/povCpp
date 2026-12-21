#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/_RayPickIntervals.h"

_RayPickIntervals::_RayPickIntervals()
{
}

bool
_RayPickIntervals::sphere(const Ray& ray, const Vector3Dd& center, double radius,
    double* start, double* end)
{
    Vector3Dd d = ray.getDirection();
    Vector3Dd w = ray.getOrigin().subtract(center);
    double a = d.dotProduct(d);
    double b = d.dotProduct(w);
    double c = w.dotProduct(w) - radius * radius;
    double discriminant = b * b - a * c;
    if ( !(discriminant >= 0) || !(a > 0) ) {
        return false;
    }
    double root = std::sqrt(discriminant);
    // No cancellation in either root
    double q = b > 0 ? -b - root : root - b;
    double t0 = q / a;
    double t1 = q != 0 ? c / q : t0;
    *start = t0 < t1 ? t0 : t1;
    *end = t0 < t1 ? t1 : t0;
    return true;
}

bool
_RayPickIntervals::capsule(const Ray& ray, const Vector3Dd& a, const Vector3Dd& b,
    double radius, double* start, double* end)
{
    const double infinity = java::Double::POSITIVE_INFINITY;
    bool found = false;
    double s = 0;
    double e = 0;
    // The capsule is convex: its interval is the hull of the intervals of
    // its two spheres and its cylinder, which overlap
    for ( int k = 0; k < 2; k++ ) {
        if ( sphere(ray, k == 0 ? a : b, radius, &s, &e) ) {
            *start = found && *start < s ? *start : s;
            *end = found && *end > e ? *end : e;
            found = true;
        }
    }
    Vector3Dd axis = b.subtract(a);
    double length = axis.length();
    if ( !(length > 0) ) {
        return found;
    }
    Vector3Dd u = axis.multiply(1.0 / length);
    Vector3Dd d = ray.getDirection();
    Vector3Dd w = ray.getOrigin().subtract(a);
    double du = d.dotProduct(u);
    double wu = w.dotProduct(u);

    // Slab 0 <= (P - a) . u <= length
    double low = -infinity;
    double high = infinity;
    if ( du == 0 ) {
        if ( wu < 0 || wu > length ) {
            return found;
        }
    } else {
        double t0 = -wu / du;
        double t1 = (length - wu) / du;
        low = t0 < t1 ? t0 : t1;
        high = t0 < t1 ? t1 : t0;
    }

    // Infinite cylinder: the parts of d and w across the axis
    Vector3Dd dp = d.subtract(u.multiply(du));
    Vector3Dd wp = w.subtract(u.multiply(wu));
    double qa = dp.dotProduct(dp);
    double qb = dp.dotProduct(wp);
    double qc = wp.dotProduct(wp) - radius * radius;
    if ( qa == 0 ) {
        if ( qc > 0 ) {
            return found;
        }
    } else {
        double discriminant = qb * qb - qa * qc;
        if ( !(discriminant >= 0) ) {
            return found;
        }
        double root = std::sqrt(discriminant);
        double q = qb > 0 ? -qb - root : root - qb;
        double t0 = q / qa;
        double t1 = q != 0 ? qc / q : t0;
        low = java::Math::max(low, t0 < t1 ? t0 : t1);
        high = java::Math::min(high, t0 < t1 ? t1 : t0);
    }
    if ( low <= high ) {
        *start = found && *start < low ? *start : low;
        *end = found && *end > high ? *end : high;
        found = true;
    }
    return found;
}

RayFirstHitStatus
_RayPickIntervals::validate(const Ray& ray, const RayCrossingQuery& query)
{
    const Vector3Dd& p = ray.getOrigin();
    const Vector3Dd& d = ray.getDirection();
    if ( java::Double::isNaN(query.minT) || java::Double::isNaN(query.maxT) ||
         query.minT > query.maxT ||
         !java::Double::isFinite(query.minimumChordSquared) ||
         query.minimumChordSquared < 0 ||
         java::Double::isNaN(query.minimumExteriorApproach) ||
         !java::Double::isFinite(p.x()) || !java::Double::isFinite(p.y()) ||
         !java::Double::isFinite(p.z()) || !java::Double::isFinite(d.x()) ||
         !java::Double::isFinite(d.y()) || !java::Double::isFinite(d.z()) ||
         (d.x() == 0 && d.y() == 0 && d.z() == 0) ) {
        return RayFirstHitStatus::InvalidInput;
    }
    if ( query.minimumChordSquared != 0 ||
         query.minimumExteriorApproach != java::Double::NEGATIVE_INFINITY ) {
        return RayFirstHitStatus::Unsupported;
    }
    return RayFirstHitStatus::Hit;
}

void
_RayPickIntervals::add(int owner, double start, double end)
{
    // Sorted by start
    long at = starts.size();
    while ( at > 0 && starts.get(at - 1) > start ) {
        at--;
    }
    starts.add(at, start);
    ends.add(at, end);
    owners.add(at, owner);
}

void
_RayPickIntervals::merge()
{
    boundaries.clear();
    boundaryOwners.clear();
    long i = 0;
    while ( i < starts.size() ) {
        double end = ends.get(i);
        int endOwner = owners.get(i);
        boundaries.add(starts.get(i));
        boundaryOwners.add(owners.get(i));
        long j = i + 1;
        while ( j < starts.size() && starts.get(j) <= end ) {
            if ( ends.get(j) > end ) {
                end = ends.get(j);
                endOwner = owners.get(j);
            }
            j++;
        }
        boundaries.add(end);
        boundaryOwners.add(endOwner);
        i = j;
    }
}

int _RayPickIntervals::getBoundaryCount() const { return (int)boundaries.size(); }
double _RayPickIntervals::getBoundary(int index) const { return boundaries.get(index); }
int _RayPickIntervals::getBoundaryOwner(int index) const { return boundaryOwners.get(index); }
