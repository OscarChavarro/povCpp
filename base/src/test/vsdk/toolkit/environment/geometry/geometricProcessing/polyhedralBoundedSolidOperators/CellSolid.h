#ifndef __CELL_SOLID__
#define __CELL_SOLID__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"

class PolyhedralBoundedSolid;

/**
Set of unit cells of a grid. Set operations on it are exact: the volume is
the number of cells, and it is known whether the boundary is a manifold. Two
of them have every kind of contact between faces, edges and vertices. The
solid is built without set operations.
C++ counterpart of Java's `CellSolid` (test code).
*/
class CellSolid
{
public:
    /** Cells per axis. */
    static const int SIZE = 4;

    CellSolid();

    bool has(int x, int y, int z) const;

    /** Fills or empties the cells from a corner to the opposite one. */
    void set(int x0, int y0, int z0, int x1, int y1, int z1, bool value);

    /** Box from a corner to the opposite one. */
    static CellSolid ofBox(int x0, int y0, int z0, int x1, int y1, int z1);

    /** This solid and one more box (Java `ofBoxes` with several boxes). */
    CellSolid withBox(int x0, int y0, int z0, int x1, int y1, int z1) const;

    int volume() const;

    CellSolid combine(const CellSolid& other, int op) const;

    /**
    True when around every point of the grid the full cells are connected by
    their faces, and the empty ones too.
    */
    bool isManifold() const;

    /** New solid, owned by the caller. */
    PolyhedralBoundedSolid* toSolid(const Matrix4x4d& motion) const;

private:
    /** The grid with a layer of empty cells around it. */
    static const int PADDED = SIZE + 2;
    static const int COUNT = PADDED * PADDED * PADDED;

    bool cells[COUNT];

    static int index(int x, int y, int z);
    int cellsAround(int x, int y, int z) const;
    static bool isConnected(int bits);
};

/**
Small generator, so that the cases are the same in every port (Java
`BooleanCellSolidsTest.Cases`).
*/
class CellSolidCases
{
public:
    explicit CellSolidCases(int seed);

    /** One or two boxes, sometimes without a third one. */
    CellSolid solid();

private:
    long state;

    int next(int limit);
};

#endif
