#include <cstdio>

#include "java/io/File.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "io/image/PngFormat.h"

PngFormat::PngFormat() : image(nullptr)
{
}

PngFormat::~PngFormat()
{
    close();
}

bool
PngFormat::isAvailable()
{
    return ImagePersistence::isPngExportAvailable();
}

const char *
PngFormat::defaultFileName() const
{
    return "data.png";
}

int
PngFormat::open(char *name, int *width, int *height, int, int mode, int)
{
    if (mode != WRITE_MODE || !isAvailable()) {
        return 0;
    }
    // Before the time of the render is spent
    FILE *file = std::fopen(name, "wb");
    if (file == nullptr) {
        return 0;
    }
    std::fclose(file);
    fileName = java::String(name);
    image = new RGBImageUncompressed();
    if (!image->init(*width, *height)) {
        delete image;
        image = nullptr;
        return 0;
    }
    return 1;
}

static char
toByte(double value)
{
    return static_cast<char>(static_cast<int>(java::Math::floor(value * 255.0)));
}

void
PngFormat::writeLine(const ColorRgba *lineData, int lineNumber)
{
    if (image == nullptr || lineNumber < 0 || lineNumber >= image->getYSize()) {
        return;
    }
    for (int x = 0; x < image->getXSize(); x++) {
        image->putPixel(
            x, lineNumber, toByte(lineData[x].getR()), toByte(lineData[x].getG()), toByte(lineData[x].getB()));
    }
}

int
PngFormat::readLine(ColorRgba *, int *)
{
    return 0;
}

void
PngFormat::close()
{
    if (image == nullptr) {
        return;
    }
    const bool isWritten = ImagePersistence::exportPNG(java::File(fileName), image);
    delete image;
    image = nullptr;
    if (!isWritten) {
        char text[1024];
        snprintf(text, sizeof(text), "Cannot write the PNG file %s\n", fileName.c_str());
        Logger::reportMessage("PngFormat", Logger::FATAL_ERROR, "", text);
    }
}
