#include <cstdlib>
#include <cstring>

#include "java/lang/String.h"
#include "java/io/InputStream.h"
#include "java/io/OutputStream.h"
#include "java/net/Socket.h"
#include "java/lang/StringBuilder.h"
#include "vsdk/toolkit/io/network/WebSocketClient.h"

static int findText(const java::String& text, const char* needle, int fromIndex = 0)
{
    const char* base = text.c_str();
    const char* p = std::strstr(base + fromIndex, needle);
    if ( p == 0 ) {
        return -1;
    }
    return static_cast<int>(p - base);
}

WebSocketClient::WebSocketClient(java::net::Socket* socket)
    : socket(socket), open(socket != 0 && socket->isConnected())
{
}

WebSocketClient::~WebSocketClient()
{
    close();
    delete socket;
}

WebSocketClient* WebSocketClient::connect(const java::String& serviceUrl)
{
    ParsedUrl url;
    if ( !parseUrl(serviceUrl, &url) ) {
        return 0;
    }

    java::net::Socket* socket = new java::net::Socket(url.host, url.port);
    if ( !socket->isConnected() ) {
        delete socket;
        return 0;
    }

    bool handshakeOk = false;
    try {
        handshakeOk = sendHandshake(socket, url);
    }
    catch ( ... ) {
        handshakeOk = false;
    }
    if ( !handshakeOk ) {
        delete socket;
        return 0;
    }

    return new WebSocketClient(socket);
}

bool WebSocketClient::readText(java::String* outPayload)
{
    if ( socket == 0 || !open || outPayload == 0 ) {
        return false;
    }

    // A message is a text frame and its continuation frames, up to the one
    // marked as the last (FIN); the other frames (pings and pongs) are skipped
    java::StringBuilder message;
    bool inMessage = false;
    while ( true ) {
        unsigned char header[2];
        if ( !readExact(socket, header, 2) ) {
            open = false;
            return false;
        }

        bool last = (header[0] & 0x80) != 0;
        int opcode = header[0] & 0x0F;
        bool masked = (header[1] & 0x80) != 0;
        unsigned long long payloadLen = header[1] & 0x7F;

        if ( payloadLen == 126 ) {
            unsigned char ext[2];
            if ( !readExact(socket, ext, 2) ) {
                open = false;
                return false;
            }
            payloadLen = (static_cast<unsigned long long>(ext[0]) << 8) | ext[1];
        }
        else if ( payloadLen == 127 ) {
            unsigned char ext[8];
            if ( !readExact(socket, ext, 8) ) {
                open = false;
                return false;
            }
            payloadLen = 0;
            int i;
            for ( i = 0; i < 8; i++ ) {
                payloadLen = (payloadLen << 8) | ext[i];
            }
        }

        unsigned char mask[4] = {0, 0, 0, 0};
        if ( masked && !readExact(socket, mask, 4) ) {
            open = false;
            return false;
        }

        if ( opcode == 8 ) {
            open = false;
            return false;
        }
        bool text = (opcode == 1 && !inMessage) || (opcode == 0 && inMessage);
        if ( !text || payloadLen > 1024 * 1024 ) {
            if ( !discard(socket, payloadLen) ) {
                open = false;
                return false;
            }
            continue;
        }

        char* payload = new char[static_cast<size_t>(payloadLen) + 1];
        if ( !readExact(socket, (unsigned char*)payload, (int)payloadLen) ) {
            delete[] payload;
            open = false;
            return false;
        }
        unsigned long long i;
        for ( i = 0; i < payloadLen; i++ ) {
            if ( masked ) {
                payload[i] = (char)(payload[i] ^ mask[i % 4]);
            }
        }
        payload[payloadLen] = '\0';
        message.append(payload);
        delete[] payload;
        if ( last ) {
            *outPayload = message.toString();
            return true;
        }
        inMessage = true;
    }
}

bool WebSocketClient::sendClose(int statusCode, const java::String& reason)
{
    if ( socket == 0 || !open ) {
        return false;
    }

    // The frames of a client are masked: a zero mask leaves the payload
    // (the status code and the reason) as it is
    int length = 2 + reason.length();
    if ( length > 125 ) {
        length = 125;
    }
    unsigned char frame[6 + 125];
    frame[0] = 0x88;
    frame[1] = (unsigned char)(0x80 | length);
    frame[2] = frame[3] = frame[4] = frame[5] = 0;
    frame[6] = (unsigned char)((statusCode >> 8) & 0xFF);
    frame[7] = (unsigned char)(statusCode & 0xFF);
    std::memcpy(frame + 8, reason.c_str(), length - 2);

    bool sent = false;
    try {
        java::OutputStream* output = socket->getOutputStream();
        output->write(frame, 0, 6 + length);
        output->flush();
        sent = true;
    }
    catch ( ... ) {
        sent = false;
    }
    return sent;
}

void WebSocketClient::close()
{
    open = false;
    if ( socket != 0 ) {
        socket->close();
    }
}

bool WebSocketClient::isOpen() const
{
    return open;
}

bool WebSocketClient::parseUrl(const java::String& url, ParsedUrl* outUrl)
{
    const char* prefix = "ws://";
    if ( !extractStringPrefix(url, prefix) ) {
        return false;
    }

    int hostStart = 5;
    int pathStart = url.indexOf('/', hostStart);
    java::String hostPort = pathStart == -1 ?
        url.substring(hostStart) : url.substring(hostStart, hostStart + (pathStart - hostStart));
    outUrl->path = pathStart == -1 ? java::String("/") : url.substring(pathStart);

    int colon = hostPort.indexOf(':');
    if ( colon == -1 ) {
        outUrl->host = hostPort;
        outUrl->port = 80;
    }
    else {
        outUrl->host = hostPort.substring(0, colon);
        outUrl->port = std::atoi(hostPort.substring(colon + 1).c_str());
    }
    return !outUrl->host.isEmpty() && outUrl->port > 0;
}

bool WebSocketClient::extractStringPrefix(const java::String& text, const char* prefix)
{
    return findText(text, prefix) == 0;
}

bool WebSocketClient::readHttpHeader(java::net::Socket* socket, java::String* outHeader)
{
    char buffer[8192];
    int n = 0;
    java::InputStream* input = socket->getInputStream();
    while ( n < 8191 ) {
        int c = input->read();
        if ( c < 0 ) {
            return false;
        }
        buffer[n++] = static_cast<char>(c);
        if ( n >= 4 && buffer[n - 4] == '\r' && buffer[n - 3] == '\n' &&
             buffer[n - 2] == '\r' && buffer[n - 1] == '\n' ) {
            break;
        }
    }
    buffer[n] = '\0';
    *outHeader = java::String(buffer);
    return true;
}

bool WebSocketClient::sendHandshake(java::net::Socket* socket, const ParsedUrl& url)
{
    java::String request = java::String("GET ") + url.path + " HTTP/1.1\r\n"
        + "Host: " + url.host + "\r\n"
        + "Upgrade: websocket\r\n"
        + "Connection: Upgrade\r\n"
        + "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
        + "Sec-WebSocket-Version: 13\r\n\r\n";

    java::OutputStream* output = socket->getOutputStream();
    output->write(reinterpret_cast<const unsigned char*>(request.c_str()), 0, request.length());
    output->flush();

    java::String response;
    return readHttpHeader(socket, &response) && findText(response, "101") != -1;
}

bool WebSocketClient::readExact(java::net::Socket* socket, unsigned char* buffer, int length)
{
    int done = 0;
    java::InputStream* input = socket->getInputStream();
    while ( done < length ) {
        int n = input->read(buffer, done, length - done);
        if ( n <= 0 ) {
            return false;
        }
        done += n;
    }
    return true;
}

bool WebSocketClient::discard(java::net::Socket* socket, unsigned long long length)
{
    unsigned char buffer[512];
    while ( length > 0 ) {
        int chunk = length > sizeof(buffer) ? static_cast<int>(sizeof(buffer)) : static_cast<int>(length);
        if ( !readExact(socket, buffer, chunk) ) {
            return false;
        }
        length -= static_cast<unsigned long long>(chunk);
    }
    return true;
}

