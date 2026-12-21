#ifndef __DOOM_LINE_BLOCK_GRID__
#define __DOOM_LINE_BLOCK_GRID__

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/common/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"

/**
The BLOCKMAP lump: a grid of square blocks of 128 map units over the map,
with the list of the lines that cross each block.

The lump is kept as its 16 bit words, as written, in three parts:

- the header: the origin x and y (the lower left corner of the grid, in map
  units), and the number of columns and of rows;
- the offsets: one per block, row after row from the lower left one, the
  word of the lump where the list of the block starts;
- the lists: the numbers of the lines that cross a block, each one starting
  with 0 and ending with -1.

Lists may be shared by several blocks, so the words are kept instead of a
list per block. The engine reads every word of a list up to the -1 as a line
(P_BlockLinesIterator), the 0 at its head included, so it checks the line 0
in every block.

C++ port of Java's `vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid`.
*/
class DoomLineBlockGrid
{
  private:
    java::ArrayList<short> words;

  public:
    static constexpr int HEADER_WORDS = 4;
    static constexpr int BLOCK_SIZE = 128;
    static constexpr int LIST_START = 0;
    static constexpr int LIST_END = -1;

    DoomLineBlockGrid();

    explicit DoomLineBlockGrid(const java::ArrayList<short> &inWords);

    const java::ArrayList<short> &getWords() const;
    bool hasHeader() const;
    Vector2Di getOrigin() const;
    int getColumns() const;
    int getRows() const;
    int getListOffset(int column, int row) const;

    /**
    The blocks that have an offset: columns x rows, or fewer when the lump is
    shorter, and none without a header
    */
    int getBlockCount() const;

    /**
    @param block the index of a block, row after row from the lower left one
    */
    int getColumnOf(int block) const;

    int getRowOf(int block) const;

    /**
    The offset, in words from the start of the lump, of the list of a block
    */
    int getListOffsetOf(int block) const;

    /**
    The square of a block, in map units
    */
    Bounds2Di getBlockBounds(int block) const;

    /**
    The box of the whole grid, in map units: from the origin to the upper
    right corner of the last block
    */
    Bounds2Di getBounds() const;

    /**
    The first word of each list, in the order of the lump: the lists start
    after the offsets and each one ends with LIST_END, but the last one may
    end with the lump
    */
    java::ArrayList<int> getListStarts() const;

    /**
    The words of a list as the engine reads them, from an offset up to
    LIST_END, without it, as numbers of lines from 0 to 65535; none for an
    offset out of the lump
    */
    java::ArrayList<int> getListWords(int offset) const;

    /**
    The lines of a block: the words of its list, without the LIST_START at
    its head
    */
    java::ArrayList<int> getLines(int block) const;

    /**
    The blocks whose offset is a word of a list, from its first word to its
    LIST_END
    @param list the index of the list in getListStarts
    */
    java::ArrayList<int> getBlocksOfList(int list) const;

    /**
    The index in getListStarts of the list that holds a word of the lump, or
    -1 for a word before the lists or out of the lump
    */
    int getListIndexOf(int offset) const;

    /**
    The lines of some blocks (getLines), each one once, from the lowest
    */
    java::ArrayList<int> getLinesOf(const java::ArrayList<int> &blocks) const;
};

inline DoomLineBlockGrid::DoomLineBlockGrid()
    : words()
{
}

inline DoomLineBlockGrid::DoomLineBlockGrid(const java::ArrayList<short> &inWords)
    : words(inWords)
{
}

inline const java::ArrayList<short> &DoomLineBlockGrid::getWords() const
{
    return words;
}

/**
False for an empty or truncated lump, which has no header
*/
inline bool DoomLineBlockGrid::hasHeader() const
{
    return words.size() >= HEADER_WORDS;
}

inline Vector2Di DoomLineBlockGrid::getOrigin() const
{
    return Vector2Di(words.get(0), words.get(1));
}

inline int DoomLineBlockGrid::getColumns() const
{
    return words.get(2);
}

inline int DoomLineBlockGrid::getRows() const
{
    return words.get(3);
}

/**
The offset, in words from the start of the lump, of the list of a block
*/
inline int DoomLineBlockGrid::getListOffset(int column, int row) const
{
    return words.get(HEADER_WORDS + row * getColumns() + column);
}

inline int DoomLineBlockGrid::getBlockCount() const
{
    if ( !hasHeader() ) {
        return 0;
    }
    const int blocks = java::Math::max(0, getColumns()) * java::Math::max(0, getRows());
    return java::Math::min(blocks, static_cast<int>(words.size()) - HEADER_WORDS);
}

inline int DoomLineBlockGrid::getColumnOf(int block) const
{
    return block % getColumns();
}

inline int DoomLineBlockGrid::getRowOf(int block) const
{
    return block / getColumns();
}

inline int DoomLineBlockGrid::getListOffsetOf(int block) const
{
    return words.get(HEADER_WORDS + block);
}

inline Bounds2Di DoomLineBlockGrid::getBlockBounds(int block) const
{
    const int x = getOrigin().x() + getColumnOf(block) * BLOCK_SIZE;
    const int y = getOrigin().y() + getRowOf(block) * BLOCK_SIZE;
    return Bounds2Di(Vector2Di(x, y), Vector2Di(x + BLOCK_SIZE, y + BLOCK_SIZE));
}

inline Bounds2Di DoomLineBlockGrid::getBounds() const
{
    const Vector2Di origin = getOrigin();
    return Bounds2Di(origin, Vector2Di(origin.x() + java::Math::max(0, getColumns()) * BLOCK_SIZE,
        origin.y() + java::Math::max(0, getRows()) * BLOCK_SIZE));
}

inline java::ArrayList<int> DoomLineBlockGrid::getListStarts() const
{
    java::ArrayList<int> starts;
    if ( !hasHeader() ) {
        return starts;
    }
    bool starting = true;
    for ( int k = HEADER_WORDS + getBlockCount(); k < words.size(); k++ ) {
        if ( starting ) {
            starts.add(k);
        }
        starting = words.get(k) == LIST_END;
    }
    return starts;
}

inline java::ArrayList<int> DoomLineBlockGrid::getListWords(int offset) const
{
    java::ArrayList<int> lines;
    if ( offset < 0 ) {
        return lines;
    }
    for ( int k = offset; k < words.size() && words.get(k) != LIST_END; k++ ) {
        lines.add(words.get(k) & 0xFFFF);
    }
    return lines;
}

inline java::ArrayList<int> DoomLineBlockGrid::getLines(int block) const
{
    java::ArrayList<int> lines = getListWords(getListOffsetOf(block));
    if ( !lines.isEmpty() && lines.get(0) == LIST_START ) {
        lines.remove(0L);
    }
    return lines;
}

inline java::ArrayList<int> DoomLineBlockGrid::getBlocksOfList(int list) const
{
    java::ArrayList<int> blocks;
    const java::ArrayList<int> starts = getListStarts();
    if ( list < 0 || list >= starts.size() ) {
        return blocks;
    }
    const int first = starts.get(list);
    const int last = list + 1 < starts.size() ? starts.get(list + 1) - 1 : static_cast<int>(words.size()) - 1;
    for ( int block = 0; block < getBlockCount(); block++ ) {
        const int offset = getListOffsetOf(block);
        if ( offset >= first && offset <= last ) {
            blocks.add(block);
        }
    }
    return blocks;
}

inline int DoomLineBlockGrid::getListIndexOf(int offset) const
{
    const java::ArrayList<int> starts = getListStarts();
    if ( offset >= words.size() ) {
        return -1;
    }
    int list = -1;
    for ( int i = 0; i < starts.size() && starts.get(i) <= offset; i++ ) {
        list = i;
    }
    return list;
}

inline java::ArrayList<int> DoomLineBlockGrid::getLinesOf(const java::ArrayList<int> &blocks) const
{
    java::TreeSet<int> lines;
    for ( int i = 0; i < blocks.size(); i++ ) {
        const java::ArrayList<int> linesOfBlock = getLines(blocks.get(i));
        for ( int k = 0; k < linesOfBlock.size(); k++ ) {
            lines.add(linesOfBlock.get(k));
        }
    }
    return java::ArrayList<int>(lines);
}

#endif
