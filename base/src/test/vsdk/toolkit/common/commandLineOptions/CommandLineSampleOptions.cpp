#include "vsdk/toolkit/common/commandLineOptions/CommandLineSampleOptions.h"

const CommandLineChoice SampleGeneralOptions::METHODS[] = {
    {"ray-casting", 0, "One ray per pixel, no shadows"},
    {"path-tracing", 1, "Monte Carlo path tracing"},
    {"gauss-seidel", 2, "Radiosity solved by Gauss-Seidel iterations"}
};

const CommandLineChoice SampleGeneralOptions::FEATURES[] = {
    {"lights", 0, "Light sources"},
    {"shadows", 1, "Shadows"},
    {"textures", 2, "Textures"}
};
