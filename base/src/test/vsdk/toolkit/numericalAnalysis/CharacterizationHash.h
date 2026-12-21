#ifndef __CHARACTERIZATION_HASH__
#define __CHARACTERIZATION_HASH__

#include <cstddef>

/**
FNV-1a 64-bit hash of a stream of values, by their bytes (offset basis
14695981039346656037, prime 1099511628211). The tests of the numerical
analysis classes compare long output streams against hashes of the output of
the implementation before its immutable redesign (RenderPark, 2026), so any
change of a single bit of output fails the test. The output was first shown
identical with an earlier seed (the offset basis missing its last digit); the
hashes were then recomputed with the standard offset basis
*/
class CharacterizationHash {
  private:
    static constexpr unsigned long long OFFSET_BASIS = 14695981039346656037uLL;
    static constexpr unsigned long long PRIME = 1099511628211uLL;

  public:
    CharacterizationHash(): hash(OFFSET_BASIS) {
    }

    void addDouble(double x) {
        addBytes(&x, sizeof(x));
    }

    void addUnsigned(unsigned x) {
        addBytes(&x, sizeof(x));
    }

    void addUnsignedLongLong(unsigned long long x) {
        addBytes(&x, sizeof(x));
    }

    unsigned long long getHash() const {
        return hash;
    }

  private:
    unsigned long long hash;

    void addBytes(const void *data, size_t size) {
        const unsigned char *bytes = static_cast<const unsigned char *>(data);
        for ( size_t i = 0; i < size; i++ ) {
            hash ^= bytes[i];
            hash *= PRIME;
        }
    }
};

#endif
