#pragma once
#include <cstdint>

namespace nfs::world {

struct WeatherCellLayer {
    float xMin, yMin, xMax, yMax;
    std::uint32_t stride, bias;
    const std::uint8_t* byteNodes;
    const std::uint16_t* wordNodes;
    const unsigned char* valuePlane;
    const unsigned char* ceilingPlane;
};

struct WeatherField {
    bool online;
    unsigned period, epochOffset;
    float offlinePhase, intensityOverride, fallbackHeight;
    const WeatherCellLayer* intensityLayer;
    const WeatherCellLayer* terrainLayer;
    unsigned intensityCell, terrainCell;
    void* owner;
    unsigned (*pending)(void*);
    unsigned (*ticks)(void*);
};

unsigned WeatherCellOffset(const WeatherCellLayer&, float across, float down);
float WeatherIntensityAt(WeatherField&, float across, float down);
float WeatherTerrainHeightAt(WeatherField&, float across, float down);
}
