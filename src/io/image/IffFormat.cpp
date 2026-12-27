/**
iff.c

This file implements a simple IFF format file reader.
*/


#include "java/io/FileNotFoundException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "io/image/IffFormat.h"

static constexpr long FORM = 0x464f524dL;
static constexpr long ILBM = 0x494c424dL;
static constexpr long BMHD = 0x424d4844L;
static constexpr long CAMG = 0x43414d47L;
static constexpr long CMAP = 0x434d4150L;
static constexpr long BODY = 0x424f4459L;
static constexpr int CMPNONE = 0;
static constexpr int HAM = 0x800;

void
IffFormat::iffError()
{
    Logger::reportMessage("IffFormat", Logger::FATAL_ERROR, "", "Invalid IFF file\n");
}

int
IffFormat::readByte(java::FileInputStream &is)
{
    const int c = is.read();
    if (c == -1) {
        IffFormat::iffError();
    }
    return c;
}

int
IffFormat::readWord(java::FileInputStream &is)
{
    int result = IffFormat::readByte(is) * 256;
    result += IffFormat::readByte(is);
    return result;
}

long
IffFormat::readLong(java::FileInputStream &is)
{
    long result = 0;
    for (int i = 0; i < 4; i++) {
        result = result * 256 + IffFormat::readByte(is);
    }
    return result;
}

void
IffFormat::readChunkHeader(java::FileInputStream &is, ChunkHeader *dest)
{
    dest->setName(IffFormat::readLong(is));
    dest->setSize(IffFormat::readLong(is));
}

IndexedColorImageHDRUncompressed *
IffFormat::readIffImage(RGBAImageHDRUncompressed *directOut, const char *filename,
    const FileLocator &locator)
{
    unsigned char **rowBytes;
    int c;
    int i;
    int j;
    int k;
    int nBytes;
    int nPlanes = 0;
    int compression = 0;
    int mask;
    int byteIndex;
    int count;
    int viewmodes;
    int previousRed;
    int previousGreen;
    int previousBlue;
    unsigned long creg;
    RGBAPixelHDR *iffColorMap = nullptr;
    int colorMapSize = 0;
    ChunkHeader chunkHeader;

    // Dimensions are written to directOut in all cases so callers can read
    // width/height regardless of which branch is taken.
    int iwidth = 0;
    int iheight = 0;

    java::FileInputStream *fileStream = nullptr;
    {
        java::File * const located = locator.locate(filename);
        if (located != nullptr) {
            try {
                fileStream = new java::FileInputStream(located->getPath().c_str());
            }
            catch (const java::FileNotFoundException &) {
                // Reported below
            }
            delete located;
        }
    }
    if (fileStream == nullptr) {
        {
            char _logMsg[1024];
            snprintf(_logMsg, sizeof(_logMsg), "Cannot open IFF file %s\n", filename);
            Logger::reportMessage("IffFormat", Logger::FATAL_ERROR, "", _logMsg);
        }
    }

    java::FileInputStream &is = *fileStream;

    previousRed = previousGreen = previousBlue = 0;
    viewmodes = 0;
    iffColorMap = nullptr;

    while (true) {
        IffFormat::readChunkHeader(is, &chunkHeader);
        switch (static_cast<int>(chunkHeader.getName())) {
        case FORM:
            if (IffFormat::readLong(is) != ILBM) {
                IffFormat::iffError();
            }
            break;

        case BMHD:
            iwidth  = IffFormat::readWord(is);
            iheight = IffFormat::readWord(is);

            IffFormat::readWord(is);
            IffFormat::readWord(is);
            nPlanes = IffFormat::readByte(is);
            colorMapSize = 1 << nPlanes;
            IffFormat::readByte(is);
            compression = IffFormat::readByte(is);
            IffFormat::readByte(is);
            IffFormat::readWord(is);
            IffFormat::readWord(is);
            IffFormat::readWord(is);
            IffFormat::readWord(is);
            break;

        case CAMG:
            viewmodes = (int)IffFormat::readLong(is);
            if (viewmodes & HAM) {
                colorMapSize = 16;
            }
            break;

        case CMAP:
            colorMapSize = (int)chunkHeader.getSize() / 3;
            iffColorMap = new RGBAPixelHDR[colorMapSize];
            if (iffColorMap == nullptr) {
                Logger::reportMessage("IffFormat", Logger::FATAL_ERROR, "", "Cannot allocate memory for IFF color map\n");
            }

            for (i = 0; i < colorMapSize; i++) {
                iffColorMap[i].setR(IffFormat::readByte(is));
                iffColorMap[i].setG(IffFormat::readByte(is));
                iffColorMap[i].setB(IffFormat::readByte(is));
                iffColorMap[i].setA(0);
            }

            previousRed = iffColorMap[0].getR();
            previousGreen = iffColorMap[0].getG();
            previousBlue = iffColorMap[0].getB();
            for (i = colorMapSize * 3; (long)i < chunkHeader.getSize(); i++) {
                IffFormat::readByte(is);
            }
            break;

        case BODY: {
            const bool isIndexed = (iffColorMap != nullptr) && !(viewmodes & HAM);

            rowBytes = new unsigned char *[nPlanes];
            if (rowBytes == nullptr) {
                Logger::reportMessage("IffFormat", Logger::FATAL_ERROR, "", "Cannot allocate memory for row bytes\n");
            }

            for (i = 0; i < nPlanes; i++) {
                if ((rowBytes[i] = new unsigned char[((iwidth + 7) / 8)]) == nullptr) {
                    Logger::reportMessage("IffFormat", Logger::FATAL_ERROR, "", "Cannot allocate memory for row bytes\n");
                }
            }

            if (isIndexed) {
                // --- Indexed (paletted) path ---
                IndexedColorImageHDRUncompressed * const indexed = new IndexedColorImageHDRUncompressed;
                indexed->setColorMapSize(colorMapSize);
                indexed->setColorTable(iffColorMap);

                indexed->allocate(iwidth, iheight);

                for (i = 0; i < iheight; i++) {
                    for (j = 0; j < nPlanes; j++) {
                        if (compression == CMPNONE) {
                            for (k = 0; k < (iwidth + 7) / 8; k++) {
                                rowBytes[j][k] = (unsigned char)IffFormat::readByte(is);
                            }
                            if ((k & 1) != 0) {
                                IffFormat::readByte(is);
                            }
                        } else {
                            nBytes = 0;
                            while (nBytes != (iwidth + 7) / 8) {
                                c = IffFormat::readByte(is);
                                if ((c >= 0) && (c <= 127)) {
                                    for (k = 0; k <= c; k++) {
                                        rowBytes[j][nBytes++] = (unsigned char)IffFormat::readByte(is);
                                    }
                                } else if ((c >= 129) && (c <= 255)) {
                                    count = 257 - c;
                                    c = IffFormat::readByte(is);
                                    for (k = 0; k < count; k++) {
                                        rowBytes[j][nBytes++] = (unsigned char)c;
                                    }
                                }
                            }
                        }
                    }

                    mask = 0x80;
                    byteIndex = 0;
                    for (j = 0; j < iwidth; j++) {
                        creg = 0;
                        for (k = nPlanes - 1; k >= 0; k--) {
                            if (rowBytes[k][byteIndex] & mask) {
                                creg = creg * 2 + 1;
                            } else {
                                creg *= 2;
                            }
                        }

                        if (creg > (unsigned long)indexed->getColorMapSize()) {
                            Logger::reportMessage("IffFormat", Logger::FATAL_ERROR, "", "Error - IFF Image Map Colour out of range\n");
                        }
                        indexed->setPixel(j, i, (unsigned char)creg);

                        mask >>= 1;
                        if (mask == 0) {
                            mask = 0x80;
                            byteIndex++;
                        }
                    }
                }

                for (i = 0; i < nPlanes; i++) {
                    delete[] rowBytes[i];
                }
                delete[] rowBytes;
                fileStream->close();
                delete fileStream;
                return indexed;

            } else {
                // --- Direct-color path (HAM or 24-plane) ---
                directOut->allocate(iwidth, iheight);

                for (i = 0; i < iheight; i++) {
                    for (j = 0; j < nPlanes; j++) {
                        if (compression == CMPNONE) {
                            for (k = 0; k < (iwidth + 7) / 8; k++) {
                                rowBytes[j][k] = (unsigned char)IffFormat::readByte(is);
                            }
                            if ((k & 1) != 0) {
                                IffFormat::readByte(is);
                            }
                        } else {
                            nBytes = 0;
                            while (nBytes != (iwidth + 7) / 8) {
                                c = IffFormat::readByte(is);
                                if ((c >= 0) && (c <= 127)) {
                                    for (k = 0; k <= c; k++) {
                                        rowBytes[j][nBytes++] = (unsigned char)IffFormat::readByte(is);
                                    }
                                } else if ((c >= 129) && (c <= 255)) {
                                    count = 257 - c;
                                    c = IffFormat::readByte(is);
                                    for (k = 0; k < count; k++) {
                                        rowBytes[j][nBytes++] = (unsigned char)c;
                                    }
                                }
                            }
                        }
                    }

                    mask = 0x80;
                    byteIndex = 0;
                    for (j = 0; j < iwidth; j++) {
                        creg = 0;
                        for (k = nPlanes - 1; k >= 0; k--) {
                            if (rowBytes[k][byteIndex] & mask) {
                                creg = creg * 2 + 1;
                            } else {
                                creg *= 2;
                            }
                        }

                        RGBAPixelHDR pixel;
                        pixel.setA(0);

                        if (viewmodes & HAM) {
                            switch (creg >> 4) {
                            case 0:
                                pixel.setR((unsigned short)iffColorMap[creg].getR());
                                pixel.setG((unsigned short)iffColorMap[creg].getG());
                                pixel.setB((unsigned short)iffColorMap[creg].getB());
                                previousRed   = pixel.getR();
                                previousGreen = pixel.getG();
                                previousBlue  = pixel.getB();
                                break;
                            case 1:
                                pixel.setR((unsigned short)previousRed);
                                pixel.setG((unsigned short)previousGreen);
                                pixel.setB((unsigned short)(((creg & 0xf) << 4) + (creg & 0xf)));
                                previousBlue = pixel.getB();
                                break;
                            case 2:
                                pixel.setR((unsigned short)(((creg & 0xf) << 4) + (creg & 0xf)));
                                pixel.setG((unsigned short)previousGreen);
                                pixel.setB((unsigned short)previousBlue);
                                previousRed = pixel.getR();
                                break;
                            case 3:
                                pixel.setR((unsigned short)previousRed);
                                pixel.setG((unsigned short)(((creg & 0xf) << 4) + (creg & 0xf)));
                                pixel.setB((unsigned short)previousBlue);
                                previousGreen = pixel.getG();
                                break;
                            default:
                                pixel.setR(0);
                                pixel.setG(0);
                                pixel.setB(0);
                                break;
                            }
                        } else {
                            // 24-plane direct-color
                            pixel.setR((unsigned short)((creg >> 16) & 0xFF));
                            pixel.setG((unsigned short)((creg >> 8) & 0xFF));
                            pixel.setB((unsigned short)(creg & 0xFF));
                        }
                        directOut->setPixel(j, i, pixel);

                        mask >>= 1;
                        if (mask == 0) {
                            mask = 0x80;
                            byteIndex++;
                        }
                    }
                }

                for (i = 0; i < nPlanes; i++) {
                    delete[] rowBytes[i];
                }
                delete[] rowBytes;
                delete[] iffColorMap;
                fileStream->close();
                delete fileStream;
                return nullptr;
            }
        }

        default:
            for (i = 0; (long)i < chunkHeader.getSize(); i++) {
                if (is.read() == -1) {
                    IffFormat::iffError();
                }
            }
            break;
        }
    }
}
