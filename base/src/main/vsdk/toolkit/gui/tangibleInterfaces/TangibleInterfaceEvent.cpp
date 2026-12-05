#include <cstdio>

#include "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.h"

TangibleInterfaceEvent::TangibleInterfaceEvent()
    : id(""), position(0, 0, 0), rotation()
{
}

TangibleInterfaceEvent::TangibleInterfaceEvent(
    const java::String& id, const Vector3Dd& position, const Quaterniond& rotation)
    : id(id), position(position), rotation(rotation)
{
}

const java::String& TangibleInterfaceEvent::getId() const
{
    return id;
}

const Vector3Dd& TangibleInterfaceEvent::getPosition() const
{
    return position;
}

const Quaterniond& TangibleInterfaceEvent::getRotation() const
{
    return rotation;
}

java::String TangibleInterfaceEvent::toString() const
{
    java::String* positionText = position.toString();
    java::String* rotationText = rotation.toString();
    java::String text = java::String("TangibleInterfaceEvent{id=") + id + ", position=" +
        *positionText + ", rotation=" + *rotationText + "}";
    delete positionText;
    delete rotationText;
    return text;
}
