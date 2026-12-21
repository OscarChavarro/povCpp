#ifndef __VOXEL_VOLUME__
#define __VOXEL_VOLUME__

#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class ArrayAllocator;
class IndexedColorImageUncompressed;
class Ray;
class RayHit;
class Matrix4x4d;
class PolyhedralBoundedSolid;

class VoxelVolume : public Solid {

    /**
    Index of the voxel which contains the given coordinate of the volume cube
    (from -1 to 1) along an axis with `size` voxels. The end of the cube
    belongs to its last voxel.
    */
    static int getContainingIndex(double coordinate, int size);

public:
    /** Default lowest value of a voxel considered part of the solid */
    static const int DEFAULT_THRESHOLD = 127;

private:
    /** Smallest ray direction component not considered parallel to an axis */
    static const double PARALLEL_EPSILON;

    IndexedColorImageUncompressed** data;
    int xSize;
    int ySize;
    int zSize;
    int threshold;
    // Allocates the voxels of the slices (not owned)
    ArrayAllocator *arrayAllocator;

    /**
    Face of a voxel entered by a ray.
    */
    struct VoxelFaceHit {
        /** Distance along the ray to the face */
        double t;
        /** Axis perpendicular to the face (0: x, 1: y, 2: z) */
        int axis;
        /** Sign of the outer normal of the face along its axis */
        int side;
    };

    bool traceFirstFilledVoxel(const Ray& ray, VoxelFaceHit& outHit) const;
    static void fillSurfaceData(const Ray& hitRay, const VoxelFaceHit& hit,
                                RayHit* outData);

public:
    VoxelVolume();
    virtual ~VoxelVolume();

    int getXSize() const;
    int getYSize() const;
    int getZSize() const;

    /**
    @return lowest value of a voxel considered part of the solid (by the ray
    intersection and by the renderers)
    */
    int getThreshold() const;

    /**
    @param threshold lowest value of a voxel considered part of the solid
    */
    void setThreshold(int threshold);

    /**
    @param x voxel index along X
    @param y voxel index along Y
    @param z voxel index along Z
    @return true if the voxel is inside the volume and its value reaches the
    threshold
    */
    bool isFilled(int x, int y, int z) const;

    /**
    The allocator of the slices (not owned): the slices the volume holds move
    their voxels to it now, and the slices of the next `init` use it too
    */
    void setArrayAllocator(ArrayAllocator *inArrayAllocator);
    /** @return the allocator, `HeapArrayAllocator` by default */
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the volume: its slices and its fixed fields
    @return size in bytes
    */
    virtual int getSizeInBytes() const override;

    bool init(int xSize, int ySize, int zSize);

    void putVoxel(int x, int y, int z, char val);
    int getVoxel(int x, int y, int z) const;

    Vector3Dd getVoxelPosition(int x, int y, int z) const;
    int getNearestIFromX(double x) const;
    int getNearestJFromY(double y) const;
    int getNearestKFromZ(double z) const;

    int getVoxelAtPosition(double x, double y, double z) const;
    int getVoxelAtPosition(const Vector3Dd& p) const;
    void putVoxelAtPosition(double x, double y, double z, char val);
    void putVoxelAtPosition(const Vector3Dd& p, char val);

    virtual double* getMinMax() const override;
    // The other overloads of the base (the one with the workspace) stay visible
    using Solid::doIntersectionFirstHit;
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    virtual bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHit) const override;
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outData) const override;

    static Matrix4x4d getTransformFromVoxelFrameToMinMax(const double minmax[6]);
    virtual Vector3Dd doCenterOfMass() override;

    //= Boundary representation =============================================

    /// The default export samples at most this number of voxels along each
    /// axis
    static const int DEFAULT_EXPORT_MAXIMUM_SAMPLES = 32;

    /**
    Polyhedral approximation sampling at most
    `DEFAULT_EXPORT_MAXIMUM_SAMPLES` voxels along each axis (see
    `exportToPolyhedralBoundedSolid(int)`).
    */
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid() override;

    /**
    Polyhedral approximation of the voxels that reach the threshold, built
    with Euler operators by `PolyhedralBoundedSolidFieldConstructions`: the
    voxel values are taken as samples at the voxel centers (the field is
    `threshold - 0.5 - value`, negative for the filled voxels), surrounded by
    a layer of empty samples, so the surface is closed and passes half way
    between filled and empty voxel centers.
    @param step sampling step (at least 1): 1 uses every voxel, 2 every other
    one along each axis, and so on, for coarser approximations
    @return a new polyhedral approximation, or null if there are no filled
    voxels
    */
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(int step);
};

#endif
