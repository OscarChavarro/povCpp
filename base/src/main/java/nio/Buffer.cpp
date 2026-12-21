#include "java/lang/IllegalArgumentException.h"
#include "java/nio/Buffer.h"

namespace java {

Buffer &
Buffer::position(int newPosition)
{
    if ( newPosition > limitIndex ) {
        throw IllegalArgumentException(
            String::format("newPosition > limit: (%d > %d)", newPosition, limitIndex));
    }
    if ( newPosition < 0 ) {
        throw IllegalArgumentException(String::format("newPosition < 0: (%d < 0)", newPosition));
    }
    positionIndex = newPosition;
    return *this;
}

Buffer &
Buffer::limit(int newLimit)
{
    if ( newLimit > capacityCount ) {
        throw IllegalArgumentException(
            String::format("newLimit > capacity: (%d > %d)", newLimit, capacityCount));
    }
    if ( newLimit < 0 ) {
        throw IllegalArgumentException(String::format("newLimit < 0: (%d < 0)", newLimit));
    }
    limitIndex = newLimit;
    if ( positionIndex > newLimit ) {
        positionIndex = newLimit;
    }
    return *this;
}

Buffer &
Buffer::clear()
{
    positionIndex = 0;
    limitIndex = capacityCount;
    return *this;
}

Buffer &
Buffer::flip()
{
    limitIndex = positionIndex;
    positionIndex = 0;
    return *this;
}

}
