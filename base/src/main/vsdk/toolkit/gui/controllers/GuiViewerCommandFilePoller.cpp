#include "java/io/IOException.h"
#include "java/io/RandomAccessFile.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"

GuiViewerCommandFilePoller::GuiViewerCommandFilePoller(const java::File& file)
    : file(file), consumedBytes(0)
{
}

const java::File& GuiViewerCommandFilePoller::getFile() const
{
    return file;
}

long GuiViewerCommandFilePoller::getConsumedBytes() const
{
    return consumedBytes;
}

int GuiViewerCommandFilePoller::poll(GuiViewerCommandQueue* queue)
{
    if ( !file.isFile() ) {
        return 0;
    }
    java::ArrayList<unsigned char> appended;
    {
        java::RandomAccessFile input(file.getPath(), "r");
        if ( !input.getFD().valid() ) {
            throw java::IOException(file.getPath() +
                " (cannot be opened for reading)");
        }
        long length = input.length();
        if ( length < consumedBytes ) {
            consumedBytes = 0;
        }
        if ( length == consumedBytes ) {
            input.close();
            return 0;
        }
        long count = length - consumedBytes;
        unsigned char buffer[4096];
        input.seek(consumedBytes);
        appended.ensureCapacity(count);
        while ( appended.size() < count ) {
            long wanted = count - appended.size();
            int n = input.read(buffer, 0,
                wanted < (long)sizeof(buffer) ? (int)wanted :
                (int)sizeof(buffer));
            if ( n < 0 ) {
                // Java: readFully throws EOFException
                input.close();
                throw java::IOException(file.getPath() +
                    " ended before its length");
            }
            for ( int i = 0; i < n; i++ ) {
                appended.add(buffer[i]);
            }
        }
        input.close();
    }

    int pushed = 0;
    long lineStart = 0;
    for ( long i = 0; i < appended.size(); i++ ) {
        if ( appended.get(i) != '\n' ) {
            continue;
        }
        java::String line;
        for ( long j = lineStart; j < i; j++ ) {
            line += (char)appended.get(j);
        }
        lineStart = i + 1;
        java::String text = line.trim();
        if ( text.isEmpty() ) {
            continue;
        }
        GuiViewerCommand* command = GuiViewerCommand::fromJson(text);
        if ( command != nullptr ) {
            queue->push(*command);
            delete command;
            pushed++;
        }
    }
    consumedBytes += lineStart;
    return pushed;
}
