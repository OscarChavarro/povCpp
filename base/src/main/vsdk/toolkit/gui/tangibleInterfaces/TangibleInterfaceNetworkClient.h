#ifndef __TANGIBLE_INTERFACE_NETWORK_CLIENT__
#define __TANGIBLE_INTERFACE_NETWORK_CLIENT__

#include "java/util/function/Consumer.h"
#include <pthread.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"
class TangibleInterfaceListener;
class WebSocketClient;

class TangibleInterfaceNetworkClient {
private:
    java::String serviceUrl;
    java::ArrayList<TangibleInterfaceListener*> listeners;
    pthread_mutex_t listenersMutex;
    pthread_t connectionThread;
    bool threadStarted;
    bool stopRequested;
    WebSocketClient* webSocket;
    java::Consumer<bool> connectionListener;

    static void* threadEntry(void* arg);
    void connectAndListen();
    void notifyListeners(const TangibleInterfaceEvent& event);
    /**
    Notifies an event by marker group of the message.
    @return false if a group has an invalid number, which ends the stream
    */
    bool processMessage(const java::String& message);
    /**
    @return 1 if the group is a pose, 0 if it is not, and -1 if it has an
    invalid number
    */
    int parseEvent(const java::String& groupJson, TangibleInterfaceEvent* outEvent);
    static bool extractString(const java::String& text, const char* key, java::String* out);
    /**
    @return 1 if the list of the key has `count` numbers, 0 if it is
    missing or has another count, and -1 if it has an invalid number
    */
    static int extractNumbers(const java::String& text, const char* key, double* values, int count);

public:
    explicit TangibleInterfaceNetworkClient(const java::String& serviceUrl);
    ~TangibleInterfaceNetworkClient();

    void addListener(TangibleInterfaceListener* listener);
    void removeListener(TangibleInterfaceListener* listener);
    void run();

    /**
    Starts the client and reports whether the websocket handshake succeeds,
    as `run(Consumer<Boolean>)` does in the Java port. The listener, if
    given, runs in the connection thread.
    @param connectionListener receives true once the client is ready to
    receive websocket messages, or false on failure
    */
    void run(const java::Consumer<bool>& connectionListener);
    void disconnect();
};

#endif
