#ifndef __AUTO_STEREOGRAM_PARAMETERS__
#define __AUTO_STEREOGRAM_PARAMETERS__

/**
Parameters of the single image random dot stereograms (SIRD) built by
`AutoStereogramGenerator` for the autostereogram stereo strategy. Distances
are in inches, resolutions in points per inch.

C++ counterpart of Java's
`vsdk.toolkit.render.stereo.AutoStereogramParameters`.
*/
class AutoStereogramParameters {
public:
    static constexpr double DEFAULT_OBSERVATION_DISTANCE = 14.0;
    static constexpr double DEFAULT_EYE_SEPARATION_DISTANCE = 2.3228;
    static constexpr double DEFAULT_MAX_DISTANCE = 12;
    static constexpr double DEFAULT_MIN_DISTANCE = 6;
    static constexpr int DEFAULT_HORIZONTAL_PPI = 112;
    static constexpr int DEFAULT_VERTICAL_PPI = 112;
    /// Side of the test pattern used when there is no tile pattern
    static constexpr int DEFAULT_TILE_PATTERN_SIZE = 64;

    /** The default parameters */
    AutoStereogramParameters();

    AutoStereogramParameters(double observationDistance,
                             double eyeSeparationDistance,
                             double maxDistance, double minDistance,
                             int horizontalPPI, int verticalPPI);

    double getObservationDistance() const;
    void setObservationDistance(double observationDistance);
    double getEyeSeparationDistance() const;
    void setEyeSeparationDistance(double eyeSeparationDistance);
    double getMaxDistance() const;
    void setMaxDistance(double maxDistance);
    double getMinDistance() const;
    void setMinDistance(double minDistance);
    int getHorizontalPPI() const;
    void setHorizontalPPI(int horizontalPPI);
    int getVerticalPPI() const;
    void setVerticalPPI(int verticalPPI);

private:
    double observationDistance;
    double eyeSeparationDistance;
    double maxDistance;
    double minDistance;
    int horizontalPPI;
    int verticalPPI;
};

#endif
