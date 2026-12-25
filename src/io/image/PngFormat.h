#ifndef __PNG_FORMAT__
#define __PNG_FORMAT__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "io/image/ImageOutput.h"

// PNG through `ImagePersistence` of VITRAL. The file is written at the end, in
// `close`; the lines that were not computed are black.
class PngFormat : public ImageOutput {
  public:
    PngFormat();
    ~PngFormat() override;
    static bool isAvailable();
    const char *defaultFileName() const override;
    // Only writes: an unfinished PNG has no lines to continue from
    int open(char *name, int *width, int *height, int bufferSize, int mode,
             int firstLine) override;
    void writeLine(const ColorRgba *lineData, int lineNumber) override;
    int readLine(ColorRgba *lineData, int *lineNumber) override;
    void close() override;

  private:
    java::String fileName;
    RGBImageUncompressed *image;
};

#endif
