#ifndef __TEXTURE_UTILS__
#define __TEXTURE_UTILS__

#include "java/util/ArrayList.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/SolidTextureStatistics.h"
#include "vsdk/toolkit/media/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
class TextureUtils {
  private:
    ProceduralNoise* proceduralNoise;
    java::ArrayList<double> frequencyInstance;
    java::ArrayList<Vector3Dd> waveSourcesInstance;
    explicit TextureUtils(SolidTextureStatistics *stats);

  public:
    TextureUtils() : proceduralNoise(nullptr) {}
    ~TextureUtils() { delete proceduralNoise; }

    void initialize(SolidTextureStatistics *stats);
    ProceduralNoise& getProceduralNoise();
    static double floorInline(double x);
    static double fabsInline(double x);
    inline double *waveFrequency() { return ArrayListStorage::data(frequencyInstance); }
    inline Vector3Dd *waveSources() { return ArrayListStorage::data(waveSourcesInstance); }
    static void computeColor(ColorRgba *color, const RGBAColorPalette *colorMap, double value);
    void initializeNoise(int numberOfWaves);
};

#endif
