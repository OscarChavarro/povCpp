#include "java/io/Reader.h"
namespace java {

Reader::~Reader() {
}

int
Reader::read() {
    char c;
    return read(&c, 0, 1) == -1 ? -1 : static_cast<unsigned char>(c);
}

}
