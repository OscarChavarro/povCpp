#ifndef __WEB_SOCKET_CLIENT__
#define __WEB_SOCKET_CLIENT__

#include "java/lang/String.h"
#include "java/net/Socket.h"

/**
Client side of a WebSocket connection (RFC 6455) over a `java::net::Socket`:
connects to a `ws://` URL and reads the text messages.
*/
class WebSocketClient {
private:
    struct ParsedUrl {
        java::String host;
        int port;
        java::String path;
    };

    java::net::Socket* socket;
    bool open;

    explicit WebSocketClient(java::net::Socket* socket);
    WebSocketClient(const WebSocketClient&);
    WebSocketClient& operator=(const WebSocketClient&);

    static bool parseUrl(const java::String& url, ParsedUrl* outUrl);
    static bool extractStringPrefix(const java::String& text, const char* prefix);
    static bool readHttpHeader(java::net::Socket* socket, java::String* outHeader);
    static bool sendHandshake(java::net::Socket* socket, const ParsedUrl& url);
    static bool readExact(java::net::Socket* socket, unsigned char* buffer, int length);
    static bool discard(java::net::Socket* socket, unsigned long long length);

public:
    ~WebSocketClient();

    static WebSocketClient* connect(const java::String& serviceUrl);
    /**
    Reads a text message, that may come in fragments.
    @return false when the server closes the connection or it fails
    */
    bool readText(java::String* outPayload);
    /**
    Sends a close frame, as Java's `WebSocket.sendClose`: the server ends the
    connection. `close` ends it from this side.
    @return false if the frame can not be sent
    */
    bool sendClose(int statusCode, const java::String& reason);
    void close();
    bool isOpen() const;
};

#endif
