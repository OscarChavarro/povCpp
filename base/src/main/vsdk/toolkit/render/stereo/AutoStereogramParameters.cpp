#include "vsdk/toolkit/render/stereo/AutoStereogramParameters.h"

constexpr double AutoStereogramParameters::DEFAULT_OBSERVATION_DISTANCE;
constexpr double AutoStereogramParameters::DEFAULT_EYE_SEPARATION_DISTANCE;
constexpr double AutoStereogramParameters::DEFAULT_MAX_DISTANCE;
constexpr double AutoStereogramParameters::DEFAULT_MIN_DISTANCE;
constexpr int AutoStereogramParameters::DEFAULT_HORIZONTAL_PPI;
constexpr int AutoStereogramParameters::DEFAULT_VERTICAL_PPI;
constexpr int AutoStereogramParameters::DEFAULT_TILE_PATTERN_SIZE;

AutoStereogramParameters::AutoStereogramParameters() :
    AutoStereogramParameters(DEFAULT_OBSERVATION_DISTANCE,
        DEFAULT_EYE_SEPARATION_DISTANCE, DEFAULT_MAX_DISTANCE,
        DEFAULT_MIN_DISTANCE, DEFAULT_HORIZONTAL_PPI, DEFAULT_VERTICAL_PPI)
{
}

AutoStereogramParameters::AutoStereogramParameters(
    double observationDistance, double eyeSeparationDistance,
    double maxDistance, double minDistance, int horizontalPPI,
    int verticalPPI) :
    observationDistance(observationDistance),
    eyeSeparationDistance(eyeSeparationDistance),
    maxDistance(maxDistance),
    minDistance(minDistance),
    horizontalPPI(horizontalPPI),
    verticalPPI(verticalPPI)
{
}

double AutoStereogramParameters::getObservationDistance() const
{
    return observationDistance;
}

void AutoStereogramParameters::setObservationDistance(
    double observationDistance)
{
    this->observationDistance = observationDistance;
}

double AutoStereogramParameters::getEyeSeparationDistance() const
{
    return eyeSeparationDistance;
}

void AutoStereogramParameters::setEyeSeparationDistance(
    double eyeSeparationDistance)
{
    this->eyeSeparationDistance = eyeSeparationDistance;
}

double AutoStereogramParameters::getMaxDistance() const
{
    return maxDistance;
}

void AutoStereogramParameters::setMaxDistance(double maxDistance)
{
    this->maxDistance = maxDistance;
}

double AutoStereogramParameters::getMinDistance() const
{
    return minDistance;
}

void AutoStereogramParameters::setMinDistance(double minDistance)
{
    this->minDistance = minDistance;
}

int AutoStereogramParameters::getHorizontalPPI() const
{
    return horizontalPPI;
}

void AutoStereogramParameters::setHorizontalPPI(int horizontalPPI)
{
    this->horizontalPPI = horizontalPPI;
}

int AutoStereogramParameters::getVerticalPPI() const
{
    return verticalPPI;
}

void AutoStereogramParameters::setVerticalPPI(int verticalPPI)
{
    this->verticalPPI = verticalPPI;
}
