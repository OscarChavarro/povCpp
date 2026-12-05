#include "vsdk/toolkit/io/ConcurrentPersistenceEventQueue.h"

ConcurrentPersistenceEventQueue::ConcurrentPersistenceEventQueue()
{
}

ConcurrentPersistenceEventQueue::~ConcurrentPersistenceEventQueue()
{
}

void
ConcurrentPersistenceEventQueue::accept(const PersistenceEvent &event)
{
    queue.add(event);
}

bool
ConcurrentPersistenceEventQueue::poll(PersistenceEvent *event)
{
    return queue.poll(event);
}

bool
ConcurrentPersistenceEventQueue::isEmpty() const
{
    return queue.isEmpty();
}

int
ConcurrentPersistenceEventQueue::drainAsNdjson(java::String *lines)
{
    PersistenceEvent event;
    int count = 0;

    while ( queue.poll(&event) ) {
        if ( lines != nullptr ) {
            *lines += event.toJson();
            *lines += '\n';
        }
        count++;
    }
    return count;
}
