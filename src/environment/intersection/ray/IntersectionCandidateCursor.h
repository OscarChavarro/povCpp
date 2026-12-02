#ifndef __INTERSECTION_CANDIDATE_CURSOR__
#define __INTERSECTION_CANDIDATE_CURSOR__

#include "environment/intersection/hit/IntersectionCandidate.h"
#include "java/util/PriorityQueue.txx"

/**
Traversal, in heap order, of the candidates held by a queue, giving each one
for annotation in place. In Java the elements of a `PriorityQueue` are
references to mutable objects; `java::Iterator` gives them as const, and
copying each candidate out and back would be too costly in the ray queries.

A caller that changes the depth of a candidate breaks the heap order of the
queue, so it must not poll that queue afterwards: it offers the candidates to
another queue and clears this one.
*/
class IntersectionCandidateCursor {
  private:
    java::Iterator<IntersectionCandidate> iterator;

  public:
    explicit IntersectionCandidateCursor(
        java::PriorityQueue<IntersectionCandidate> &queue)
        : iterator(queue.iterator()) {}

    bool hasNext() const { return iterator.hasNext(); }

    // The queue is not const (see the constructor), nor are its elements
    IntersectionCandidate &next()
    {
        return const_cast<IntersectionCandidate &>(iterator.next());
    }
};

#endif
