#include "game/world/weather/weather_field.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/sine.h"
#include <cmath>
#include <cstring>

namespace nfs::world {
namespace {
using math::Calculation;
using math::RoundCalculation;
using math::StoreCalculation32;

template<class Real, class Index>
unsigned Probe(const WeatherCellLayer& layer, const Index* nodes, float x, float y) {
    float xmin = layer.xMin, xmax = layer.xMax;
    float ymin = layer.yMin, ymax = layer.yMax;
    if (x < xmin && x > xmax && y < ymin && y > ymax)
        return 0;
    unsigned node = 0;
    while (nodes[node * 4]) {
        const Calculation midX = RoundCalculation<Real>(Calculation(xmax) + xmin) * 0.5;
        const float midY = StoreCalculation32(RoundCalculation<Real>(Calculation(ymax) + ymin) * 0.5);
        const bool right = !(x < midX);
        const bool bottom = !(y < midY);
        (right ? xmin : xmax) = StoreCalculation32(midX);
        (bottom ? ymin : ymax) = midY;
        node = nodes[node * 4 + 2 * right + bottom];
    }
    return nodes[node * 4 + 1];
}

template<class Real>
int PackedAngle(WeatherField& field, float mix) {
    Calculation phase = field.offlinePhase;
    if (field.online || field.pending(field.owner)) {
        const unsigned offset = (field.period % 503u) * 1000u - field.epochOffset;
        const unsigned position = (field.ticks(field.owner) + offset) % 503000u;
        phase = math::IntegerFloatProduct<Real>(static_cast<int>(position), 0.001f);
    }
    const auto sum = RoundCalculation<Real>(RoundCalculation<Real>(phase * 0.71428573f) +
                                            RoundCalculation<Real>(Calculation(mix) * 0.02f));
    return math::IntegerConversion::ToInt32(sum * 65536.0) / 360;
}

float ReadPlane(const unsigned char* plane, unsigned offset) {
    float value = 0;
    if (offset && plane)
        std::memcpy(&value, plane + std::bit_cast<std::int32_t>(offset), sizeof(value));
    return value;
}

float Sample(const WeatherCellLayer* layer, unsigned& lastCell, float x, float y,
             float reference, float fallback) {
    if (!layer)
        return fallback;
    lastCell = WeatherCellOffset(*layer, x, y);
    if (reference > ReadPlane(layer->ceilingPlane, lastCell))
        return fallback;
    return ReadPlane(layer->valuePlane, lastCell);
}
}

unsigned WeatherCellOffset(const WeatherCellLayer& layer, float x, float y) {
    return math::WithPrecision([&]<class Real>() {
        unsigned cell = 0;
        if (layer.byteNodes)
            cell = Probe<Real>(layer, layer.byteNodes, x, y);
        else if (layer.wordNodes)
            cell = Probe<Real>(layer, layer.wordNodes, x, y);
        return layer.bias + cell * layer.stride;
    });
}

float WeatherIntensityAt(WeatherField& field, float x, float y) {
    if (!field.online && !(field.pending(field.owner) & 255u)) {
        if (field.intensityOverride > 0)
            return field.intensityOverride;
        if (field.intensityOverride < 0)
            return 0;
    }
    return math::WithPrecision([&]<class Real>() {
        auto wave = math::CosineOfPackedAngle(PackedAngle<Real>(field, x));
        if (wave < 0)
            wave = 0;
        float sample = StoreCalculation32(RoundCalculation<Real>(1.0 - std::fabs(wave)));
        if (field.online || (field.pending(field.owner) & 255u))
            sample = StoreCalculation32(RoundCalculation<Real>(Calculation(sample) * sample));
        return Sample(field.intensityLayer, field.intensityCell, x, y, sample, 0);
    });
}

float WeatherTerrainHeightAt(WeatherField& field, float x, float y) {
    return math::WithPrecision([&]<class Real>() {
        const auto wave = math::SineOfPackedAngle(PackedAngle<Real>(field, x));
        float slot = StoreCalculation32(wave);
        if (wave < 0 && !field.online && !(field.pending(field.owner) & 255u))
            slot = 0;
        const float reference = StoreCalculation32(RoundCalculation<Real>(1.0 - std::fabs(Calculation(slot))));
        return Sample(field.terrainLayer, field.terrainCell, x, y, reference, field.fallbackHeight);
    });
}
}
