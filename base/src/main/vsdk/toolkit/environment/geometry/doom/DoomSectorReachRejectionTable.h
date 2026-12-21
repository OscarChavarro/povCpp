#ifndef __DOOM_SECTOR_REACH_REJECTION_TABLE__
#define __DOOM_SECTOR_REACH_REJECTION_TABLE__

#include "java/util/ArrayList.txx"

/**
The REJECT lump: one bit for each ordered pair of sectors, a matrix of N x N
bits for the N sectors of a map, whose row is the sector where a monster is
(from) and whose column the sector of its target (to). A set bit rejects the
reach: the engine does not even check the line of sight from one sector to
the other (P_CheckSight), so the monster does not see its target there; a
clear bit leaves the decision to that check. The bit of the pair (from, to)
is the bit number from * sectorCount + to, counted from the lowest bit of
the first byte.

The bytes are kept as read. Some maps have a shorter lump than their sectors
need: `covers` tells whether a pair has its bit in the lump, and the engine
decides what the missing bits are.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable`.
*/
class DoomSectorReachRejectionTable
{
  private:
    int sectorCount;
    java::ArrayList<unsigned char> bytes;

  public:
    DoomSectorReachRejectionTable();

    DoomSectorReachRejectionTable(int inSectorCount, const java::ArrayList<unsigned char> &inBytes);

    int getSectorCount() const;
    const java::ArrayList<unsigned char> &getBytes() const;
    int getNeededBytes() const;
    bool covers(int from, int to) const;
    bool isRejected(int from, int to) const;
};

inline DoomSectorReachRejectionTable::DoomSectorReachRejectionTable()
    : sectorCount(), bytes()
{
}

inline DoomSectorReachRejectionTable::DoomSectorReachRejectionTable(int inSectorCount,
                                                                    const java::ArrayList<unsigned char> &inBytes)
    : sectorCount(inSectorCount), bytes(inBytes)
{
}

inline int DoomSectorReachRejectionTable::getSectorCount() const
{
    return sectorCount;
}

inline const java::ArrayList<unsigned char> &DoomSectorReachRejectionTable::getBytes() const
{
    return bytes;
}

/**
The number of bytes that all the pairs of sectors need
*/
inline int DoomSectorReachRejectionTable::getNeededBytes() const
{
    return (sectorCount * sectorCount + 7) / 8;
}

inline bool DoomSectorReachRejectionTable::covers(int from, int to) const
{
    return (from * sectorCount + to) / 8 < bytes.size();
}

inline bool DoomSectorReachRejectionTable::isRejected(int from, int to) const
{
    const int pair = from * sectorCount + to;
    return (bytes.get(pair / 8) & (1 << (pair % 8))) != 0;
}

#endif
