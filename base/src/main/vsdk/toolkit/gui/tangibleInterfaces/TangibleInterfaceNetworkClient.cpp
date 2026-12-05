#include "java/lang/String.h"
#include "java/util/function/Consumer.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "vsdk/toolkit/io/network/WebSocketClient.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceListener.h"
#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.h"

static int findText(const java::String& text, const char* needle, int fromIndex = 0)
{
    const char* base = text.c_str();
    const char* p = std::strstr(base + fromIndex, needle);
    if ( p == 0 ) {
        return -1;
    }
    return static_cast<int>(p - base);
}

/// Java's `\s` white space
static bool isJavaSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\x0B' || c == '\f' || c == '\r';
}

/**
@return the index after the white space from `p` on
*/
static int skipSpaces(const java::String& text, int p)
{
    while ( p < text.length() && isJavaSpace(text.charAt(p)) ) {
        p++;
    }
    return p;
}

/**
Finds, as Java's `Matcher.find`, the pattern `"key"\s*:\s*<open>([^<close>]*)<close>`
in the text.
@return TRUE and the group of the first match, or FALSE if there is none
*/
static bool findField(const java::String& text, const char* key, char open, char close, java::String* out)
{
    java::String needle = java::String("\"") + key + "\"";
    int from = 0;
    int p;
    while ( (p = findText(text, needle.c_str(), from)) != -1 ) {
        from = p + 1;
        int q = skipSpaces(text, p + needle.length());
        if ( q >= text.length() || text.charAt(q) != ':' ) {
            continue;
        }
        q = skipSpaces(text, q + 1);
        if ( q >= text.length() || text.charAt(q) != open ) {
            continue;
        }
        int end = text.indexOf(close, q + 1);
        if ( end == -1 ) {
            continue;
        }
        *out = text.substring(q + 1, end);
        return true;
    }
    return false;
}

/**
Java's `Double.parseDouble`, without its exception: leading and trailing
white space is ignored, and a float or double suffix accepted.
@return FALSE if the text is not a number
*/
static bool parseNumber(const java::String& text, double* outValue)
{
    java::String trimmed = text.trim();
    const char* start = trimmed.c_str();
    if ( *start == '\0' ) {
        return false;
    }
    char* end = nullptr;
    *outValue = std::strtod(start, &end);
    if ( end == start ) {
        return false;
    }
    if ( *end == 'd' || *end == 'D' || *end == 'f' || *end == 'F' ) {
        end++;
    }
    return *end == '\0';
}

TangibleInterfaceNetworkClient::TangibleInterfaceNetworkClient(const java::String& serviceUrl)
    : serviceUrl(serviceUrl),
      threadStarted(false),
      stopRequested(false),
      webSocket(0)
{
    pthread_mutex_init(&listenersMutex, 0);
}

TangibleInterfaceNetworkClient::~TangibleInterfaceNetworkClient()
{
    disconnect();
    pthread_mutex_destroy(&listenersMutex);
}

void TangibleInterfaceNetworkClient::addListener(TangibleInterfaceListener* listener)
{
    if ( listener == 0 ) {
        return;
    }

    pthread_mutex_lock(&listenersMutex);
    listeners.add(listener);
    pthread_mutex_unlock(&listenersMutex);
}

void TangibleInterfaceNetworkClient::removeListener(TangibleInterfaceListener* listener)
{
    pthread_mutex_lock(&listenersMutex);
    listeners.remove(listener);
    pthread_mutex_unlock(&listenersMutex);
}

void TangibleInterfaceNetworkClient::run()
{
    run(java::Consumer<bool>());
}

void TangibleInterfaceNetworkClient::run(
    const java::Consumer<bool>& connectionListener)
{
    if ( threadStarted ) {
        return;
    }
    this->connectionListener = connectionListener;
    threadStarted = pthread_create(&connectionThread, 0, threadEntry, this) == 0;
}

void TangibleInterfaceNetworkClient::disconnect()
{
    stopRequested = true;
    if ( webSocket != 0 ) {
        webSocket->sendClose(1000, "Client disconnect");
        webSocket->close();
    }
    if ( threadStarted && !pthread_equal(pthread_self(), connectionThread) ) {
        pthread_join(connectionThread, 0);
        threadStarted = false;
    }
    delete webSocket;
    webSocket = 0;
}

void* TangibleInterfaceNetworkClient::threadEntry(void* arg)
{
    TangibleInterfaceNetworkClient* client = static_cast<TangibleInterfaceNetworkClient*>(arg);
    if ( client != 0 ) {
        client->connectAndListen();
    }
    return 0;
}

void TangibleInterfaceNetworkClient::connectAndListen()
{
    webSocket = WebSocketClient::connect(serviceUrl);
    if ( webSocket == 0 ) {
        std::printf("Tangible interface server not found at %s\n", serviceUrl.c_str());
        if ( connectionListener ) {
            connectionListener.accept(false);
        }
        return;
    }
    if ( stopRequested ) {
        webSocket->close();
        return;
    }
    if ( connectionListener ) {
        connectionListener.accept(true);
    }

    while ( !stopRequested ) {
        java::String payload;
        if ( !webSocket->readText(&payload) ) {
            break;
        }
        if ( !processMessage(payload) ) {
            std::printf("Tangible interface connection error on %s: invalid number\n",
                        serviceUrl.c_str());
            break;
        }
    }
    if ( webSocket != 0 ) {
        webSocket->close();
    }
}

void TangibleInterfaceNetworkClient::notifyListeners(const TangibleInterfaceEvent& event)
{
    java::ArrayList<TangibleInterfaceListener*> snapshot;

    pthread_mutex_lock(&listenersMutex);
    for ( long i = 0; i < listeners.size(); i++ ) {
        snapshot.add(listeners.get(i));
    }
    pthread_mutex_unlock(&listenersMutex);

    for ( long i = 0; i < snapshot.size(); i++ ) {
        TangibleInterfaceListener* listener = snapshot.get(i);
        if ( listener != 0 ) {
            listener->tangibleInterfaceEventReceived(event);
        }
    }
}

bool TangibleInterfaceNetworkClient::processMessage(const java::String& message)
{
    // The groups of the pattern `\{[^{}]*\}`, found as Java's `Matcher.find`
    int len = message.length();
    int i = 0;
    while ( i < len ) {
        if ( message.charAt(i) != '{' ) {
            i++;
            continue;
        }
        int j = i + 1;
        while ( j < len && message.charAt(j) != '{' && message.charAt(j) != '}' ) {
            j++;
        }
        if ( j >= len || message.charAt(j) == '{' ) {
            i++;
            continue;
        }
        TangibleInterfaceEvent event;
        int parsed = parseEvent(message.substring(i, j + 1), &event);
        if ( parsed < 0 ) {
            return false;
        }
        if ( parsed > 0 ) {
            notifyListeners(event);
        }
        i = j + 1;
    }
    return true;
}

int TangibleInterfaceNetworkClient::parseEvent(const java::String& groupJson, TangibleInterfaceEvent* outEvent)
{
    java::String id;
    double positionValues[3];
    double quaternionValues[4];

    bool hasId = extractString(groupJson, "label", &id);
    int position = extractNumbers(groupJson, "position", positionValues, 3);
    if ( position < 0 ) {
        return -1;
    }
    int quaternion = extractNumbers(groupJson, "quaternion", quaternionValues, 4);
    if ( quaternion < 0 ) {
        return -1;
    }
    if ( !hasId || position == 0 || quaternion == 0 ) {
        return 0;
    }

    Vector3Dd positionVector(positionValues[0], positionValues[1], positionValues[2]);
    Vector3Dd direction(quaternionValues[1], quaternionValues[2], quaternionValues[3]);
    Quaterniond rotation(direction, quaternionValues[0]);
    *outEvent = TangibleInterfaceEvent(id, positionVector, rotation);
    return 1;
}

bool TangibleInterfaceNetworkClient::extractString(const java::String& text, const char* key, java::String* out)
{
    return findField(text, key, '"', '"', out);
}

int TangibleInterfaceNetworkClient::extractNumbers(const java::String& text, const char* key, double* values, int count)
{
    java::String list;
    if ( !findField(text, key, '[', ']', &list) ) {
        return 0;
    }

    // Java's `split(",")`: the empty tokens at the end are left out, but a
    // list without commas is one token, even if it is empty
    int last = list.length();
    while ( last > 0 && list.charAt(last - 1) == ',' ) {
        last--;
    }
    int tokens = (list.length() == 0) ? 1 : 0;
    int i;
    if ( last > 0 ) {
        tokens = 1;
        for ( i = 0; i < last; i++ ) {
            if ( list.charAt(i) == ',' ) {
                tokens++;
            }
        }
    }
    if ( tokens != count ) {
        return 0;
    }

    int start = 0;
    for ( i = 0; i < count; i++ ) {
        int end = list.indexOf(',', start);
        if ( end == -1 || end > last ) {
            end = last;
        }
        if ( !parseNumber(list.substring(start, end), &values[i]) ) {
            // Java ends the stream with a NumberFormatException
            return -1;
        }
        start = end + 1;
    }
    return 1;
}
