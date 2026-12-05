#include "java/io/IOException.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"
#include "vsdk/toolkit/io/SocketGuiViewerCommandReceiver.h"

static const long AWAIT_STEP_MILLISECONDS = 10;

SocketGuiViewerCommandReceiver::SocketGuiViewerCommandReceiver(
    GuiViewerCommandQueue* target, java::net::Socket* socket)
    : target(target), reader(*socket->getInputStream()), input(&reader),
      socket(socket), task([this]() { run(); }), thread(&task), stopping(0),
      running(0), started(0), closed(0), receivedCount(0), failure(),
      hasFailure(false)
{
    thread.setName("GuiViewerCommandReceiver");
}

SocketGuiViewerCommandReceiver::SocketGuiViewerCommandReceiver(
    GuiViewerCommandQueue* target, java::InputStream* input)
    : target(target), reader(*input), input(&reader), socket(nullptr),
      task([this]() { run(); }), thread(&task), stopping(0), running(0),
      started(0), closed(0), receivedCount(0), failure(), hasFailure(false)
{
    thread.setName("GuiViewerCommandReceiver");
}

SocketGuiViewerCommandReceiver::~SocketGuiViewerCommandReceiver()
{
    if ( closed.get() == 0 ) {
        try {
            close();
        }
        catch ( const java::IOException& ) {
            // A destructor does not report the failure
        }
    }
}

void SocketGuiViewerCommandReceiver::start()
{
    running.set(1);
    started.set(1);
    thread.start();
}

void SocketGuiViewerCommandReceiver::run()
{
    try {
        java::String line;
        while ( input.readLine(line) ) {
            if ( line.trim().isEmpty() ) {
                continue;
            }
            GuiViewerCommand* command = GuiViewerCommand::fromJson(line);
            if ( command != nullptr ) {
                target->push(*command);
                delete command;
                receivedCount.incrementAndGet();
            }
        }
    }
    catch ( const java::IOException& e ) {
        if ( stopping.get() == 0 ) {
            failure = e.getMessage();
            hasFailure = true;
        }
    }
    running.set(0);
}

long SocketGuiViewerCommandReceiver::getReceivedCount() const
{
    return (long)receivedCount.get();
}

bool SocketGuiViewerCommandReceiver::isRunning() const
{
    return running.get() != 0;
}

bool SocketGuiViewerCommandReceiver::awaitEnd(long timeoutMilliseconds)
{
    long waited = 0;
    long timeout = java::Math::max(1L, timeoutMilliseconds);

    while ( isRunning() && waited < timeout ) {
        java::Thread::sleep(AWAIT_STEP_MILLISECONDS);
        waited += AWAIT_STEP_MILLISECONDS;
    }
    return !isRunning();
}

void SocketGuiViewerCommandReceiver::close()
{
    if ( closed.get() != 0 ) {
        return;
    }
    closed.set(1);
    stopping.set(1);
    if ( socket != nullptr ) {
        socket->close();
    }
    else {
        input.close();
    }
    if ( started.get() != 0 ) {
        thread.join();
    }
    if ( hasFailure ) {
        throw java::IOException(failure);
    }
}
