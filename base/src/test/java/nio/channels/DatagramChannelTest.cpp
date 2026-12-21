#include <gtest/gtest.h>
#include <memory>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"
#include "java/net/BindException.h"
#include "java/net/StandardSocketOptions.h"
#include "java/nio/channels/AlreadyBoundException.h"
#include "java/nio/channels/AsynchronousCloseException.h"
#include "java/nio/channels/DatagramChannel.h"

using java::ByteBuffer;
using java::DatagramChannel;
using java::net::InetAddress;
using java::net::InetSocketAddress;

namespace {

typedef std::unique_ptr<DatagramChannel> ChannelPointer;
typedef std::unique_ptr<InetSocketAddress> AddressPointer;

ChannelPointer
openLocal()
{
    ChannelPointer channel(DatagramChannel::open());
    const InetSocketAddress anyPort(InetAddress::getLoopbackAddress(), 0);
    channel->bind(&anyPort);
    return channel;
}

}

TEST(DatagramChannelTest, DatagramsGoFromOneChannelToAnother)
{
    // 1. Arrange
    ChannelPointer sender = openLocal();
    ChannelPointer receiver = openLocal();
    const AddressPointer from(sender->getLocalAddress());
    const AddressPointer to(receiver->getLocalAddress());
    unsigned char message[] = {1, 2, 3, 4};
    unsigned char bytes[8] = {};
    ByteBuffer source = ByteBuffer::wrap(message, 4);
    ByteBuffer destination = ByteBuffer::wrap(bytes, 8);
    source.position(1);

    // Action
    const int sent = sender->send(source, *to);
    const AddressPointer origin(receiver->receive(destination));

    // Assert
    EXPECT_EQ(3, sent);
    EXPECT_FALSE(source.hasRemaining());
    EXPECT_EQ(3, destination.position());
    EXPECT_EQ(2, bytes[0]);
    EXPECT_EQ(4, bytes[2]);
    EXPECT_EQ(0, bytes[3]);
    EXPECT_TRUE(origin->equals(*from));
}

TEST(DatagramChannelTest, TheRestOfALongDatagramIsLost)
{
    // 1. Arrange
    ChannelPointer channel = openLocal();
    const AddressPointer address(channel->getLocalAddress());
    unsigned char message[] = {1, 2, 3, 4};
    unsigned char bytes[2] = {};
    ByteBuffer source = ByteBuffer::wrap(message, 4);
    ByteBuffer destination = ByteBuffer::wrap(bytes, 2);

    // Action
    channel->send(source, *address);
    const AddressPointer first(channel->receive(destination));
    channel->configureBlocking(false);
    destination.clear();
    const AddressPointer second(channel->receive(destination));

    // Assert
    EXPECT_NE(nullptr, first.get());
    EXPECT_EQ(2, bytes[1]);
    EXPECT_EQ(nullptr, second.get());
    EXPECT_EQ(0, destination.position());
}

TEST(DatagramChannelTest, TheFirstOperationBindsTheChannel)
{
    // 1. Arrange
    const ChannelPointer channel(DatagramChannel::open());
    unsigned char bytes[2];
    ByteBuffer buffer = ByteBuffer::wrap(bytes, 2);

    // Assert
    EXPECT_TRUE(channel->isBlocking());
    EXPECT_EQ(nullptr, channel->getLocalAddress());

    // Action
    channel->configureBlocking(false);
    const AddressPointer sender(channel->receive(buffer));
    const AddressPointer local(channel->getLocalAddress());

    // Assert
    EXPECT_EQ(nullptr, sender.get());
    EXPECT_TRUE(local->getAddress().isAnyLocalAddress());
    EXPECT_GT(local->getPort(), 0);
    EXPECT_THROW(channel->bind(nullptr), java::AlreadyBoundException);
}

TEST(DatagramChannelTest, APortHasOneChannel)
{
    // 1. Arrange
    const ChannelPointer first = openLocal();
    const ChannelPointer second(DatagramChannel::open());
    const AddressPointer address(first->getLocalAddress());

    // Action / Assert
    EXPECT_THROW(second->bind(address.get()), java::net::BindException);
    EXPECT_THROW(InetSocketAddress(65536), java::IllegalArgumentException);
}

TEST(DatagramChannelTest, BroadcastNeedsItsOption)
{
    // 1. Arrange
    const ChannelPointer channel = openLocal();
    const InetSocketAddress everybody(InetAddress::getByName("255.255.255.255"), 9);
    unsigned char bytes[1] = {};
    ByteBuffer source = ByteBuffer::wrap(bytes, 1);

    // Action / Assert
    EXPECT_THROW(channel->send(source, everybody), java::net::SocketException);
    EXPECT_EQ(1, source.remaining());
    EXPECT_NO_THROW(channel->setOption(java::net::StandardSocketOptions::SO_BROADCAST_OPTION, true));
}

TEST(DatagramChannelTest, CloseEndsTheOperationThatWaits)
{
    // 1. Arrange
    struct Receiver : public java::Runnable {
        DatagramChannel *channel = nullptr;
        bool ended = false;
        void run() override
        {
            unsigned char bytes[1];
            ByteBuffer buffer = ByteBuffer::wrap(bytes, 1);
            try {
                delete channel->receive(buffer);
            }
            catch ( const java::AsynchronousCloseException & ) {
                ended = true;
            }
        }
    };
    const ChannelPointer channel = openLocal();
    Receiver receiver;
    receiver.channel = channel.get();
    java::Thread thread(&receiver);

    // Action
    thread.start();
    java::Thread::sleep(50);
    channel->close();
    thread.join();

    // Assert
    EXPECT_TRUE(receiver.ended);
    EXPECT_FALSE(channel->isOpen());
    EXPECT_THROW(channel->getLocalAddress(), java::ClosedChannelException);
    EXPECT_NO_THROW(channel->close());
}
