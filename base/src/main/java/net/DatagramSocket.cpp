#include <cerrno>
#include <cstring>

#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "java/lang/IllegalArgumentException.h"
#include "java/net/BindException.h"
#include "java/net/DatagramSocket.h"
namespace java {
namespace net {

DatagramSocket::DatagramSocket() : fd(-1), unused(nullptr), users(0), closed(false)
{
    open(0);
}

DatagramSocket::DatagramSocket(int port) : fd(-1), unused(nullptr), users(0), closed(false)
{
    open(port);
}

DatagramSocket::~DatagramSocket()
{
    close();
    delete unused;
}

void DatagramSocket::open(int port)
{
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
    if ( port < 0 || port > 0xFFFF ) {
        throw java::IllegalArgumentException(java::String::format("port out of range:%d", port));
    }

    fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if ( fd < 0 || ::pipe(wakeUpPipe) != 0 ) {
        const java::String message = std::strerror(errno);
        closeDescriptors();
        throw SocketException(message);
    }

    // As in Java, broadcast is enabled by default
    const int yes = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));

    sockaddr_in local;
    std::memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(static_cast<uint16_t>(port));
    if ( ::bind(fd, reinterpret_cast<const sockaddr *>(&local), sizeof(local)) != 0 ) {
        const java::String message = std::strerror(errno);
        closeDescriptors();
        throw BindException(message);
    }
    unused = lock.newCondition();
}

void DatagramSocket::closeDescriptors()
{
    const int descriptors[] = {fd, wakeUpPipe[0], wakeUpPipe[1]};
    for ( int i = 0; i < 3; i++ ) {
        if ( descriptors[i] >= 0 ) {
            ::close(descriptors[i]);
        }
    }
    fd = -1;
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
}

// The descriptors stay open while there are users
void DatagramSocket::beginUse()
{
    lock.lock();
    const bool usable = !closed;
    if ( usable ) {
        users++;
    }
    lock.unlock();
    if ( !usable ) {
        throw SocketException("Socket closed");
    }
}

void DatagramSocket::endUse()
{
    lock.lock();
    users--;
    if ( users == 0 ) {
        unused->signalAll();
    }
    lock.unlock();
}

void DatagramSocket::send(const DatagramPacket &packet)
{
    const InetAddress *address = packet.getAddress();
    if ( address == nullptr ) {
        throw java::IllegalArgumentException("Address not set");
    }

    sockaddr_in destination;
    std::memset(&destination, 0, sizeof(destination));
    destination.sin_family = AF_INET;
    std::memcpy(&destination.sin_addr, address->getAddress(), sizeof(destination.sin_addr));
    destination.sin_port = htons(static_cast<uint16_t>(packet.getPort()));

    beginUse();
    ssize_t sent;
    do {
        sent = ::sendto(fd, packet.getData() + packet.getOffset(), static_cast<size_t>(packet.getLength()), 0,
            reinterpret_cast<const sockaddr *>(&destination), sizeof(destination));
    } while ( sent < 0 && errno == EINTR );
    const int error = sent < 0 ? errno : 0;
    endUse();

    if ( error != 0 ) {
        throw SocketException(std::strerror(error));
    }
}

void DatagramSocket::receive(DatagramPacket &packet)
{
    beginUse();

    pollfd events[2];
    events[0].fd = fd;
    events[0].events = POLLIN;
    events[1].fd = wakeUpPipe[0];
    events[1].events = POLLIN;

    sockaddr_in sender;
    ssize_t received = -1;
    int error = 0;
    bool interrupted = false;
    while ( received < 0 && error == 0 && !interrupted ) {
        events[0].revents = 0;
        events[1].revents = 0;
        if ( ::poll(events, 2, -1) < 0 ) {
            error = errno == EINTR ? 0 : errno;
        }
        else if ( events[1].revents != 0 ) {
            interrupted = true;
        }
        else {
            // Another thread may have taken the datagram: then poll again
            socklen_t senderLength = sizeof(sender);
            received = ::recvfrom(fd, packet.getData() + packet.getOffset(),
                static_cast<size_t>(packet._getBufferLength()), MSG_DONTWAIT,
                reinterpret_cast<sockaddr *>(&sender), &senderLength);
            if ( received < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR ) {
                error = errno;
            }
        }
    }
    endUse();

    if ( interrupted ) {
        throw SocketException("Socket closed");
    }
    if ( error != 0 ) {
        throw SocketException(std::strerror(error));
    }
    packet._setReceived(static_cast<int>(received),
        InetAddress::getByAddress(reinterpret_cast<const unsigned char *>(&sender.sin_addr), 4),
        ntohs(sender.sin_port));
}

int DatagramSocket::getLocalPort()
{
    int port = -1;
    lock.lock();
    if ( !closed ) {
        sockaddr_in local;
        socklen_t length = sizeof(local);
        if ( ::getsockname(fd, reinterpret_cast<sockaddr *>(&local), &length) == 0 ) {
            port = ntohs(local.sin_port);
        }
    }
    lock.unlock();
    return port;
}

bool DatagramSocket::isClosed()
{
    lock.lock();
    const bool result = closed;
    lock.unlock();
    return result;
}

void DatagramSocket::close()
{
    lock.lock();
    if ( !closed ) {
        closed = true;
        // This byte is never read: it wakes up every receiver
        while ( ::write(wakeUpPipe[1], "", 1) < 0 && errno == EINTR ) {
        }
        while ( users > 0 ) {
            unused->await();
        }
        closeDescriptors();
    }
    lock.unlock();
}

} // net
} // java
