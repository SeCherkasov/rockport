#include "game/video/decoder/numeric_consumers.h"
#include "game/video/decoder/frame_parameters.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include <cstring>

namespace nfs::video {
namespace {
template<class T> T Read(const T* value) { return *static_cast<const volatile T*>(value); }
template<class T> void Store(T* target, T value) { *static_cast<volatile T*>(target) = value; }
template<class T> T Header(const unsigned char* bytes, unsigned offset) {
    T value;
    std::memcpy(&value, bytes + offset, sizeof(value));
    return value;
}
template<class Real> int Reciprocal(double value) {
    const auto inverse = math::RoundCalculation<Real>(1.0 / value);
    const auto scaled = math::RoundCalculation<Real>(inverse * 65536.0);
    return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(scaled + 0.5));
}
int Shifted(int value) { return std::bit_cast<int>(std::bit_cast<unsigned>(value) << 2); }
}

void BuildVp6QuantizerTables(Vp6QuantizerTables out, const Vp6QuantizerCatalog& catalog) {
    math::WithPrecision([&]<class Real>() {
        const unsigned initialQuality = *out.quality;
        for (unsigned plane = 0; plane < 2; ++plane) {
            Store(out.reciprocal[plane], Reciprocal<Real>(int(Read(catalog.dc[plane] + initialQuality)) * 4));
            Store(out.first[plane], Read(catalog.dcFirst[plane] + initialQuality));
            Store(out.second[plane], Read(catalog.dcSecond[plane] + initialQuality));
            for (unsigned index = 1; index < 64; ++index) {
                const unsigned quality = *out.quality;
                const unsigned step = std::bit_cast<unsigned>(Shifted(Read(catalog.ac[plane] + quality)));
                // Signed FILD and a following 2^32 correction retain the input width.
                const auto loaded = step <= 0x7fffffffu ? double(step)
                    : math::RoundCalculation<Real>(double(std::bit_cast<int>(step)) + 0x1p32);
                Store(out.reciprocal[plane] + index, Reciprocal<Real>(loaded));
                Store(out.first[plane] + index, Read(catalog.acFirst[plane] + *out.quality));
                Store(out.second[plane] + index, Read(catalog.acSecond[plane] + *out.quality));
            }
        }
    });
    for (unsigned index = 0; index < 8; ++index) {
        Store(out.repeated[0] + index, static_cast<short>(Read(out.first[0] + 1)));
        Store(out.repeated[1] + index, static_cast<short>(Read(out.reciprocal[0] + 1)));
        Store(out.repeated[2] + index, static_cast<short>(static_cast<short>(Read(out.second[0] + 1)) - 1));
    }
    for (unsigned index = 0; index < 64; ++index) {
        const auto weight = Read(catalog.weights + index);
        for (unsigned plane = 0; plane < 2; ++plane) {
            const unsigned value = std::bit_cast<unsigned>(Read(catalog.ac[plane] + *out.quality));
            const int product = std::bit_cast<int>((value * weight) << 2);
            Store(out.weighted[plane] + index, product / 100);
        }
    }
}

int RoundVideoSample(float value) {
    return math::WithPrecision([&]<class Real>() {
        if (value > 0) return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(double(value) + 0.5));
        if (value < 0) return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(double(value) - 0.5));
        return 0;
    });
}

void ReadVp6Header(Vp6HeaderState& state, const unsigned char* header) {
    state.width = Header<unsigned short>(header, 0xc);
    state.height = Header<unsigned short>(header, 0xe);
    const unsigned rate = Header<unsigned>(header, 0x18);
    const auto scale = Header<unsigned short>(header, 0x1c);
    state.area = std::bit_cast<int>(state.height * state.width);
    state.chromaArea = state.area >> 2;
    state.frameRate = Vp6FrameRate(rate, scale);
}

void ReadMadHeader(MadHeaderState& state, const unsigned char* header) {
    state.rate = Header<int>(header, 0xc);
    state.frameRate = MadFrameRate(state.rate);
    state.width = Header<unsigned short>(header, 0x10);
    state.height = Header<unsigned short>(header, 0x12);
}
}
