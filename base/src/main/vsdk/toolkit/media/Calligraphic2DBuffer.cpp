#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/Calligraphic2DBuffer.h"

Calligraphic2DBuffer::Calligraphic2DBuffer() {
}

Calligraphic2DBuffer::Calligraphic2DBuffer(int initialNumberOfLines) {
    lineData.ensureCapacity(8L * (initialNumberOfLines > 1 ? initialNumberOfLines : 1));
}

void Calligraphic2DBuffer::init() {
    lineData.clear();
}

void Calligraphic2DBuffer::add2DLine(const Vector3Dd& p0, const Vector3Dd& p1) {
    add2DLine(p0.x(), p0.y(), p1.x(), p1.y());
}

void Calligraphic2DBuffer::add2DLine(double x0, double y0, double x1, double y1) {
    lineData.add(x0);
    lineData.add(y0);
    lineData.add(x1);
    lineData.add(y1);
    lineData.add(0.0);     // R
    lineData.add(0.0);     // G
    lineData.add(0.0);     // B
    lineData.add(1.0);     // Width
}

bool Calligraphic2DBuffer::get2DLine(int i, double& outX0, double& outY0,
                                     double& outX1, double& outY1) const {
    if (i < 0 || i >= getNumLines()) {
        return false;
    }
    outX0 = lineData.get(8*i);
    outY0 = lineData.get(8*i+1);
    outX1 = lineData.get(8*i+2);
    outY1 = lineData.get(8*i+3);
    return true;
}

Vector3Dd* Calligraphic2DBuffer::get2DLinePoint0(int i) const {
    if (i < 0 || i >= getNumLines()) {
        return nullptr;
    }
    return new Vector3Dd(lineData.get(8*i), lineData.get(8*i+1), 0.0);
}

Vector3Dd* Calligraphic2DBuffer::get2DLinePoint1(int i) const {
    if (i < 0 || i >= getNumLines()) {
        return nullptr;
    }
    return new Vector3Dd(lineData.get(8*i+2), lineData.get(8*i+3), 0.0);
}

void Calligraphic2DBuffer::append(const Calligraphic2DBuffer& other) {
    long int n = other.lineData.size();

    lineData.ensureCapacity(lineData.size() + n);
    for ( long int i = 0; i < n; i++ ) {
        lineData.add(other.lineData.get(i));
    }
}

int Calligraphic2DBuffer::getNumLines() const {
    return (int)lineData.size() / 8;
}
