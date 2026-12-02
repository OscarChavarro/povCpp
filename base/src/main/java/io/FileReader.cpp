#include "java/io/FileReader.h"
namespace java {

FileReader::FileReader(const File &file):
    stream(file.getPath().c_str())
{
}

FileReader::FileReader(const char *path):
    stream(path)
{
}

FileReader::~FileReader() {
}

int
FileReader::read() {
    return stream.read();
}

int
FileReader::read(char *buffer, int offset, int length) {
    return stream.read(reinterpret_cast<unsigned char *>(buffer), offset, length);
}

void
FileReader::close() {
    stream.close();
}

}
