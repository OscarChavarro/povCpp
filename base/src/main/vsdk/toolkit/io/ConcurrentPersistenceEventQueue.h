#ifndef __CONCURRENT_EVENT_QUEUE__
#define __CONCURRENT_EVENT_QUEUE__

#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "vsdk/toolkit/io/PersistenceEventSink.h"

/**
The C++ counterpart of Java's `QueuePersistenceEventSink`: a queue of
`PersistenceEvent`s, protected by the mutex of
`java::ConcurrentLinkedQueue`, between the thread that runs a
`MonitoredPersistenceElement` (the producer, through `accept`) and another
thread that takes the events out (`poll`, or `drainAsNdjson` to send them
in the NDJSON format of `doc/persistenceEventFormat.md`). The queue is not
bounded: the producer never waits.
*/
class ConcurrentPersistenceEventQueue : public PersistenceEventSink {
  private:
    java::ConcurrentLinkedQueue<PersistenceEvent> queue;

  public:
    ConcurrentPersistenceEventQueue();
    virtual ~ConcurrentPersistenceEventQueue();

    virtual void accept(const PersistenceEvent &event);
    /// The next event; false when the queue is empty
    bool poll(PersistenceEvent *event);
    bool isEmpty() const;
    /**
    Takes out the events in the queue and appends each one to the text, as
    a line of NDJSON.
    @return the number of events taken out
    */
    int drainAsNdjson(java::String *lines);
};

#endif
