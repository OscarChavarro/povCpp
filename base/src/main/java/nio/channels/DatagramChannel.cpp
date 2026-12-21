#include <cerrno>
#include <cstring>

#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "java/lang/UnsupportedOperationException.h"
#include "java/net/BindException.h"
#include "java/net/StandardSocketOptions.h"
#include "java/nio/channels/AlreadyBoundException.h"
#include "java/nio/channels/AsynchronousCloseException.h"
#include "java/nio/channels/DatagramChannel.h"

using java::net::InetAddress;
using java::net::InetSocketAddress;

namespace java {

namespace {

// What sendDatagram gives when the system has no room for the datagram
const int UNAVAILABLE = -2;

/**
Holds a lock until the end of its block, also when it ends with an exception.
*/
class Locked {
  private:
    ReentrantLock &lock;

    Locked(const Locked &other);
    Locked &operator=(const Locked &other);

  public:
    explicit Locked(ReentrantLock &inLock) : lock(inLock) { lock.lock(); }
    ~Locked() { lock.unlock(); }
};

/**
The exception of an error of the system, as `sun.nio.ch.Net` gives it.
*/
void
throwSocketException(int error)
{
    const String message = std::strerror(error);
    if ( error == EADDRINUSE || error == EADDRNOTAVAIL || error == EACCES ) {
        throw net::BindException(message);
    }
    throw net::SocketException(message);
}

sockaddr_in
toSystemAddress(const InetSocketAddress &address)
{
    sockaddr_in result;
    std::memset(&result, 0, sizeof(result));
    result.sin_family = AF_INET;
    std::memcpy(&result.sin_addr, address.getAddress().getAddress(), sizeof(result.sin_addr));
    result.sin_port = htons(static_cast<uint16_t>(address.getPort()));
    return result;
}

InetSocketAddress *
fromSystemAddress(const sockaddr_in &address)
{
    return new InetSocketAddress(
        InetAddress::getByAddress(reinterpret_cast<const unsigned char *>(&address.sin_addr), 4),
        ntohs(address.sin_port));
}

}

DatagramChannel::DatagramChannel()
    : fd(-1), unused(nullptr), users(0), closed(false), blocking(true), bound(false)
{
    wakeUpPipe[0] = -1;
    wakeUpPipe[1] = -1;
    // The system never makes the operations wait: waitFor does it
    fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if ( fd < 0 || ::fcntl(fd, F_SETFL, O_NONBLOCK) != 0 || ::pipe(wakeUpPipe) != 0 ) {
        const int error = errno;
        closeDescriptors();
        throwSocketException(error);
    }
    unused = stateLock.newCondition();
}

DatagramChannel::~DatagramChannel()
{
    close();
    delete unused;
}

DatagramChannel *
DatagramChannel::open()
{
    return new DatagramChannel();
}

void
DatagramChannel::closeDescriptors()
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

void
DatagramChannel::ensureOpen() const
{
    if ( closed ) {
        throw ClosedChannelException();
    }
}

void
DatagramChannel::bindInternal(const InetSocketAddress &local)
{
    const sockaddr_in address = toSystemAddress(local);
    if ( ::bind(fd, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) != 0 ) {
        throwSocketException(errno);
    }
    bound = true;
}

/**
Starts an operation with the descriptor, that stays open until endUse.
*/
void
DatagramChannel::beginUse()
{
    Locked state(stateLock);
    if ( closed && blocking ) {
        // As Java, where an operation that may wait ends in the same way
        // when the channel is closed before it and during it
        throw AsynchronousCloseException();
    }
    ensureOpen();
    if ( !bound ) {
        bindInternal(InetSocketAddress(0));
    }
    users++;
}

void
DatagramChannel::endUse()
{
    Locked state(stateLock);
    users--;
    if ( users == 0 ) {
        unused->signalAll();
    }
}

/**
Waits until the operation that the system refused may be tried again.
@return false when the channel is not blocking, so the operation ends
@throws AsynchronousCloseException if the channel is closed
*/
bool
DatagramChannel::waitFor(short event)
{
    if ( !isBlocking() ) {
        return false;
    }
    pollfd events[2];
    events[0].fd = fd;
    events[0].events = event;
    events[0].revents = 0;
    events[1].fd = wakeUpPipe[0];
    events[1].events = POLLIN;
    events[1].revents = 0;
    if ( ::poll(events, 2, -1) < 0 && errno != EINTR ) {
        throwSocketException(errno);
    }
    if ( events[1].revents != 0 ) {
        throw AsynchronousCloseException();
    }
    return true;
}

/**
Receives a datagram, if there is one.
@return the address of the sender, or nullptr
*/
InetSocketAddress *
DatagramChannel::receiveDatagram(ByteBuffer &destination)
{
    // A datagram is also received, and lost, when the buffer is full
    unsigned char lost;
    const bool full = !destination.hasRemaining();
    unsigned char *bytes = full ? &lost : destination.array() + destination.position();
    const size_t room = full ? sizeof(lost) : static_cast<size_t>(destination.remaining());
    sockaddr_in source;
    std::memset(&source, 0, sizeof(source));

    ssize_t received;
    do {
        socklen_t length = sizeof(source);
        received = ::recvfrom(fd, bytes, room, 0, reinterpret_cast<sockaddr *>(&source), &length);
        // A port that nobody listens at is not an error without a connection
    } while ( received < 0 && (errno == EINTR || errno == ECONNREFUSED) );

    if ( received < 0 ) {
        if ( errno != EAGAIN && errno != EWOULDBLOCK ) {
            throwSocketException(errno);
        }
        return nullptr;
    }
    if ( !full ) {
        destination.position(destination.position() + static_cast<int>(received));
    }
    return fromSystemAddress(source);
}

/**
Sends a datagram, if the system has room for it.
@return its length, or UNAVAILABLE
*/
int
DatagramChannel::sendDatagram(ByteBuffer &source, const InetSocketAddress &target)
{
    const sockaddr_in destination = toSystemAddress(target);
    const int length = source.remaining();
    ssize_t sent;
    do {
        sent = ::sendto(fd, source.array() + source.position(), static_cast<size_t>(length), 0,
            reinterpret_cast<const sockaddr *>(&destination), sizeof(destination));
    } while ( sent < 0 && errno == EINTR );

    if ( sent < 0 ) {
        if ( errno == EAGAIN || errno == EWOULDBLOCK ) {
            return UNAVAILABLE;
        }
        if ( errno != ECONNREFUSED ) {
            throwSocketException(errno);
        }
        // The answer to a previous datagram: as in Java, this one is lost
    }
    source.position(source.position() + length);
    return length;
}

DatagramChannel &
DatagramChannel::bind(const InetSocketAddress *local)
{
    Locked read(readLock);
    Locked write(writeLock);
    Locked state(stateLock);
    ensureOpen();
    if ( bound ) {
        throw AlreadyBoundException();
    }
    bindInternal(local == nullptr ? InetSocketAddress(0) : *local);
    return *this;
}

InetSocketAddress *
DatagramChannel::getLocalAddress() const
{
    Locked state(stateLock);
    ensureOpen();
    if ( !bound ) {
        return nullptr;
    }
    sockaddr_in local;
    socklen_t length = sizeof(local);
    if ( ::getsockname(fd, reinterpret_cast<sockaddr *>(&local), &length) != 0 ) {
        throwSocketException(errno);
    }
    return fromSystemAddress(local);
}

DatagramChannel &
DatagramChannel::setOption(const net::SocketOption<bool> &option, bool value)
{
    if ( &option != &net::StandardSocketOptions::SO_BROADCAST_OPTION ) {
        throw UnsupportedOperationException(String("'") + option.name() + "' not supported");
    }
    const int number = value ? 1 : 0;
    Locked state(stateLock);
    ensureOpen();
    if ( ::setsockopt(fd, SOL_SOCKET, SO_BROADCAST, &number, sizeof(number)) != 0 ) {
        throwSocketException(errno);
    }
    return *this;
}

InetSocketAddress *
DatagramChannel::receive(ByteBuffer &destination)
{
    Locked read(readLock);
    beginUse();
    InetSocketAddress *sender;
    try {
        do {
            sender = receiveDatagram(destination);
        } while ( sender == nullptr && waitFor(POLLIN) );
    }
    catch ( ... ) {
        endUse();
        throw;
    }
    endUse();
    return sender;
}

int
DatagramChannel::send(ByteBuffer &source, const InetSocketAddress &target)
{
    Locked write(writeLock);
    beginUse();
    int sent;
    try {
        if ( target.getPort() == 0 ) {
            throw net::SocketException("Can't send to port 0");
        }
        do {
            sent = sendDatagram(source, target);
        } while ( sent == UNAVAILABLE && waitFor(POLLOUT) );
    }
    catch ( ... ) {
        endUse();
        throw;
    }
    endUse();
    return sent == UNAVAILABLE ? 0 : sent;
}

DatagramChannel &
DatagramChannel::configureBlocking(bool block)
{
    Locked read(readLock);
    Locked write(writeLock);
    Locked state(stateLock);
    ensureOpen();
    blocking = block;
    return *this;
}

bool
DatagramChannel::isBlocking() const
{
    Locked state(stateLock);
    return blocking;
}

bool
DatagramChannel::isOpen() const
{
    Locked state(stateLock);
    return !closed;
}

void
DatagramChannel::close()
{
    Locked state(stateLock);
    if ( closed ) {
        return;
    }
    closed = true;
    // This byte is never read: it wakes up every blocked operation
    while ( ::write(wakeUpPipe[1], "", 1) < 0 && errno == EINTR ) {
    }
    while ( users > 0 ) {
        unused->await();
    }
    closeDescriptors();
}

}
