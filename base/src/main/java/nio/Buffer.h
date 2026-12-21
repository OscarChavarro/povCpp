#ifndef __JAVA_BUFFER__
#define __JAVA_BUFFER__

namespace java {

/**
Emulation of `java.nio.Buffer`: a sequence of `capacity` elements, with the
index of the next one to be read or written (`position`) and the index of the
first one that should not be (`limit`), where
0 <= position <= limit <= capacity.

Deviation from Java: there is no mark.
*/
class Buffer {
  private:
    int positionIndex;
    int limitIndex;
    const int capacityCount;

  protected:
    explicit Buffer(int capacity) : positionIndex(0), limitIndex(capacity), capacityCount(capacity) {}

  public:
    int capacity() const { return capacityCount; }
    int position() const { return positionIndex; }

    /// @throws IllegalArgumentException when it is negative or after the limit
    Buffer &position(int newPosition);

    int limit() const { return limitIndex; }

    /**
    Changes the limit; a position after it goes to it.
    @throws IllegalArgumentException when it is negative or after the capacity
    */
    Buffer &limit(int newLimit);

    /// Position 0 and limit at the capacity, to fill the buffer
    Buffer &clear();

    /// Limit at the position and position 0, to read what was written
    Buffer &flip();

    int remaining() const { return limitIndex - positionIndex; }
    bool hasRemaining() const { return positionIndex < limitIndex; }
};

}

#endif
