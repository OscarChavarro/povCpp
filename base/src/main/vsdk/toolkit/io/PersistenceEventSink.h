#ifndef __PERSISTENCE_EVENT_SINK__
#define __PERSISTENCE_EVENT_SINK__

#include "vsdk/toolkit/io/PersistenceEvent.h"

/// C++ port of `vsdk.toolkit.io.PersistenceEventSink`: receives the events of a `MonitoredPersistenceElement`
class PersistenceEventSink {
  public:
    virtual ~PersistenceEventSink();
    virtual void accept(const PersistenceEvent &event) = 0;
};

#endif
