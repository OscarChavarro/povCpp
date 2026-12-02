#ifndef __PRIORITY_QUEUE__
#define __PRIORITY_QUEUE__

#include "java/lang/Object.h"
#include "java/util/Comparator.h"
#include "java/util/Iterator.h"
namespace java {

template <class T>
class PriorityQueue final : public Object {
  private:
    static const int DEFAULT_CAPACITY = 11;

    int currentSize;
    int maxSize;
    int activeLimit;
    T *data;

    void init(int initialCapacity);
    void allocateStorage(int capacity);
    void releaseStorage();
    void ensureCapacity(int requiredCapacity);
    void siftUp(int index);
    void siftDown(int index);
    bool lessThan(const T& a, const T& b) const;

  public:

    PriorityQueue();
    PriorityQueue(int initialCapacity);
    virtual ~PriorityQueue();

    bool add(const T& elem);
    bool offer(const T& elem);
    T peek();
    T poll();
    int size() const;
    void clear();

    /**
    As Java `PriorityQueue.iterator`: the elements in no particular order
    (the order of the heap).
    */
    Iterator<T> iterator() const;

    template <class Predicate> bool removeIf(Predicate p);
    template <class Consumer> void forEach(Consumer action) const;

    bool contains(const T& elem) const;
    bool remove(const T& elem);
    T* toArray() const;
    T* toArray(T* target) const;
};

}

#endif
