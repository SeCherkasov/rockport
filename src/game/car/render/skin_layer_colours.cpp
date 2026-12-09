#include "game/car/render/skin_layer_colours.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>

namespace {
constexpr float byteScale = std::bit_cast<float>(0x3b808081u);
unsigned SwapChannels(unsigned value) {
    return (value & 0xff00ff00u) | ((value & 255) << 16) | ((value >> 16) & 255);
}
}

namespace nfs::world {
#if defined(__x86_64__)
unsigned GetBlendColour(const unsigned char* colours, const float* weights, int count, unsigned char largestAlpha) {
    return math::WithPrecision([&]<class Real>() {
        unsigned sums[4]{};
        for (int i = 0; i < count; ++i) {
            if (!(weights[i] > byteScale)) continue;
            for (int ch = 0; ch < 4; ++ch) {
                const auto mixed = math::RoundCalculation<Real>(math::Calculation(colours[4*i+ch]) * weights[i]);
                const unsigned amount = unsigned(math::IntegerConversion::ToInt32(mixed));
                if (ch == 3 && largestAlpha) sums[ch] = std::max(sums[ch], amount & 255);
                else sums[ch] += amount;
            }
        }
        unsigned packed = 0;
        for (unsigned c = 0; c < 4; ++c) {
            const unsigned channel = std::bit_cast<int>(sums[c]) > 255 ? 255 : sums[c] & 255;
            packed |= channel << (c * 8);
        }
        return packed;
    });
}
unsigned ScaleColours(unsigned first, unsigned second) {
    return math::WithPrecision([&]<class Real>() {
        unsigned value = 0;
        for (unsigned shift = 0; shift < 32; shift += 8) {
            const auto unit = math::RoundCalculation<Real>(math::Calculation((second >> shift) & 255) * byteScale);
            const auto product = math::RoundCalculation<Real>(unit * ((first >> shift) & 255));
            value |= (unsigned(math::IntegerConversion::ToInt32(product)) & 255) << shift;
        }
        return value;
    });
}
unsigned RemapColour(unsigned colour, const void* samples) {
    float weights[3];
    for (unsigned c = 0; c < 3; ++c)
        weights[c] = math::StoreCalculation32(math::Calculation((colour >> (c*8)) & 255) * byteScale);
    return GetBlendColour(static_cast<const unsigned char*>(samples), weights, 3, 1);
}
#endif
}

namespace nfs::car {
void RepaintSkinPixels(unsigned* pixels, int count, unsigned ground, unsigned (&keys)[4],
                       SkinLayerPixels* layers, int layerCount, SkinMarkerTable& markers) {
    constexpr unsigned markerColours[] = {0xbf0000ffu, 0xbf00ff00u, 0xbfff0000u, 0xbfff00ffu};
    if (!markers.initialized) {
        for (auto& positions : markers.positions)
            positions.clear();
        for (int i = 0; i < count; ++i) {
            for (unsigned key = 0; key < 4; ++key)
                if (pixels[i] == markerColours[key]) markers.positions[key].push_back(i);
        }
        markers.initialized = true;
    }
    std::fill_n(pixels, count, SwapChannels(ground));
    for (int layer = 0; layer < layerCount; ++layer) {
        auto& current = layers[layer];
        if (!current.enabled) continue;
        if (current.colourised)
            for (auto& colour : current.colours) colour = SwapChannels(colour);
        for (int i = 0; i < count; ++i) {
            unsigned pixel = current.pixels[i];
            const unsigned mask = current.mask[4*i+1];
            if (mask == 0) continue;
            if (current.colourised) pixel = world::RemapColour(SwapChannels(pixel), current.colours);
            if (mask < 128) {
                const float share = float(mask) * 0x1p-7f;
                const float weights[] = {share, 1.f-share};
                const unsigned pair[] = {pixel, pixels[i]};
                pixel = world::GetBlendColour(reinterpret_cast<const unsigned char*>(pair), weights, 2, 0);
            }
            pixels[i] = pixel;
        }
    }
    for (unsigned key = 0; key < 4; ++key) {
        keys[key] = SwapChannels(keys[key]);
        for (int position : markers.positions[key]) pixels[position] = keys[key];
    }
}
}
