#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/ginsusynthdata.h"

// The thirtieth slice of the band.
//
// A record of nineteen bytes unpacked into a chain of sixteen pairs. The first
// four bytes carry two starting values, each a high nibble taken as it stands
// plus a signed byte shifted a byte up, and two nibbles that pick a pair of
// constants and a row of the sixteen-by-sixteen table. The fifteen bytes that
// follow give two nibbles each, one for the leading half of a step and one for
// the other half, and every step is worked out from the pair before it.
//
// The two picked constants and every partial sum stay on the x87 stack from one
// end of the walk to the other; the pairs themselves are the only things that
// meet a float, and the leading half of a pair is written and then used again
// at full width in the same step. So a pair's second half is worked out from
// the unrounded first half, not from what was stored.
//
// MSVC unrolled the walk five deep, and the five are not all the same: the
// first gathers the leading half one way round, the second the other way round,
// and the last three gather the second half in a different order again. None of
// that changes the answer in exact arithmetic and all of it can change the last
// bit, so the three shapes are written out separately.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

// The two predictor windows start four entries apart, but the record selects
// any of sixteen entries. Keep both windows and the residual rows in one array
// so overlapping reads match the packed format.
constexpr unsigned kSecondPredictorOffset = 4;
constexpr unsigned kResidualOffset = 8;
constexpr float kChainCoefficients[] = {
    0.0f, 0.9375f, 1.796875f, 1.53125f,
    0.0f, 0.0f, -0.8125f, -0.859375f,
    0.0f, 4096.0f, 8192.0f, 12288.0f, 16384.0f, 20480.0f, 24576.0f, 28672.0f,
    -32768.0f, -28672.0f, -24576.0f, -20480.0f, -16384.0f, -12288.0f, -8192.0f,
    -4096.0f, 0.0f, 2048.0f, 4096.0f, 6144.0f, 8192.0f, 10240.0f, 12288.0f,
    14336.0f, -16384.0f, -14336.0f, -12288.0f, -10240.0f, -8192.0f, -6144.0f,
    -4096.0f, -2048.0f, 0.0f, 1024.0f, 2048.0f, 3072.0f, 4096.0f, 5120.0f,
    6144.0f, 7168.0f, -8192.0f, -7168.0f, -6144.0f, -5120.0f, -4096.0f,
    -3072.0f, -2048.0f, -1024.0f, 0.0f, 512.0f, 1024.0f, 1536.0f, 2048.0f,
    2560.0f, 3072.0f, 3584.0f, -4096.0f, -3584.0f, -3072.0f, -2560.0f, -2048.0f,
    -1536.0f, -1024.0f, -512.0f, 0.0f, 256.0f, 512.0f, 768.0f, 1024.0f, 1280.0f,
    1536.0f, 1792.0f, -2048.0f, -1792.0f, -1536.0f, -1280.0f, -1024.0f, -768.0f,
    -512.0f, -256.0f, 0.0f, 128.0f, 256.0f, 384.0f, 512.0f, 640.0f, 768.0f,
    896.0f, -1024.0f, -896.0f, -768.0f, -640.0f, -512.0f, -384.0f, -256.0f,
    -128.0f, 0.0f, 64.0f, 128.0f, 192.0f, 256.0f, 320.0f, 384.0f, 448.0f,
    -512.0f, -448.0f, -384.0f, -320.0f, -256.0f, -192.0f, -128.0f, -64.0f, 0.0f,
    32.0f, 64.0f, 96.0f, 128.0f, 160.0f, 192.0f, 224.0f, -256.0f, -224.0f,
    -192.0f, -160.0f, -128.0f, -96.0f, -64.0f, -32.0f, 0.0f, 16.0f, 32.0f,
    48.0f, 64.0f, 80.0f, 96.0f, 112.0f, -128.0f, -112.0f, -96.0f, -80.0f,
    -64.0f, -48.0f, -32.0f, -16.0f, 0.0f, 8.0f, 16.0f, 24.0f, 32.0f, 40.0f,
    48.0f, 56.0f, -64.0f, -56.0f, -48.0f, -40.0f, -32.0f, -24.0f, -16.0f, -8.0f,
    0.0f, 4.0f, 8.0f, 12.0f, 16.0f, 20.0f, 24.0f, 28.0f, -32.0f, -28.0f, -24.0f,
    -20.0f, -16.0f, -12.0f, -8.0f, -4.0f, 0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f,
    12.0f, 14.0f, -16.0f, -14.0f, -12.0f, -10.0f, -8.0f, -6.0f, -4.0f, -2.0f,
    0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, -8.0f, -7.0f, -6.0f, -5.0f,
    -4.0f, -3.0f, -2.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 0.0f
};
static_assert(sizeof(kChainCoefficients) / sizeof(float) == kResidualOffset + 16 * 16);

inline long double Wide(float value) { return value; }

// fild, so the whole word reaches the stack without rounding first.
inline long double FromInt(int value) { return value; }

// The original shifts in a whole register and lets the top bits go.
inline int ShiftLeft(int value, int by) {
    return static_cast<int>(static_cast<unsigned>(value) << by);
}

// The plain shape: the leading half gathers the second constant against the
// pair's leading half first, and the other half finishes with the new leading
// half against the first constant.
inline void StepPlain(const void* previous, void* current, float first,
                      float second, float high, float low) {
    const float wasLead = At<float>(previous, 0x00);
    const float wasAcross = At<float>(previous, 0x04);

    const long double lead =
        (second * Wide(wasLead) + high) + first * Wide(wasAcross);
    At<float>(current, 0x00) = lead;

    const long double across =
        (second * Wide(wasAcross) + low) + lead * first;
    At<float>(current, 0x04) = across;
}

// The same step with the leading half's two products the other way round.
inline void StepSwapped(const void* previous, void* current, float first,
                        float second, float high, float low) {
    const float wasLead = At<float>(previous, 0x00);
    const float wasAcross = At<float>(previous, 0x04);

    const long double lead =
        (first * Wide(wasAcross) + high) + second * Wide(wasLead);
    At<float>(current, 0x00) = lead;

    const long double across =
        (second * Wide(wasAcross) + low) + lead * first;
    At<float>(current, 0x04) = across;
}

// The same step with the other half gathered from the new leading half first.
inline void StepLate(const void* previous, void* current, float first,
                     float second, float high, float low) {
    const float wasLead = At<float>(previous, 0x00);
    const float wasAcross = At<float>(previous, 0x04);

    const long double lead =
        (second * Wide(wasLead) + high) + first * Wide(wasAcross);
    At<float>(current, 0x00) = lead;

    const long double across =
        (lead * first + low) + second * Wide(wasAcross);
    At<float>(current, 0x04) = across;
}

}  // namespace

// The record at the given place in the table the object keeps at thirty-six,
// unpacked into the sixteen pairs from forty-four onwards. The place itself is
// kept at one hundred and seventy-two.
void NFS_THISCALL ExpandPackedChain(void* self, int place) {
    auto* const synth = static_cast<GinsuSynthData*>(self);
    synth->field_ac = place;

    const char* const record =
        At<const char*>(static_cast<const void*>(self), 0x24) + place * 0x13;

    synth->field_2c =
        FromInt((At<unsigned char>(record, 0x00) & 0xf0) +
                ShiftLeft(At<signed char>(record, 0x01), 8));
    synth->field_30 =
        FromInt((At<unsigned char>(record, 0x02) & 0xf0) +
                ShiftLeft(At<signed char>(record, 0x03), 8));

    const unsigned turn = At<unsigned char>(record, 0x00) & 0x0fu;
    const float first = kChainCoefficients[turn];
    const float second = kChainCoefficients[kSecondPredictorOffset + turn];
    const unsigned row = (At<unsigned char>(record, 0x02) & 0x0fu) << 4;
    const float* const residuals = kChainCoefficients + kResidualOffset + row;

    const char* data = record + 4;
    const char* previous = reinterpret_cast<const char*>(self) + 0x2c;
    char* current = reinterpret_cast<char*>(self) + 0x34;

    for (int round = 0; round < 3; ++round) {
        const unsigned firstByte = At<unsigned char>(data, 0x00);
        StepPlain(previous, current, first, second,
                  residuals[firstByte >> 4],
                  residuals[firstByte & 0x0fu]);
        previous = current;
        current += 8;

        const unsigned secondByte = At<unsigned char>(data, 0x01);
        StepSwapped(previous, current, first, second,
                    residuals[secondByte >> 4],
                    residuals[secondByte & 0x0fu]);
        previous = current;
        current += 8;

        const unsigned thirdByte = At<unsigned char>(data, 0x02);
        StepLate(previous, current, first, second,
                 residuals[thirdByte >> 4],
                 residuals[thirdByte & 0x0fu]);
        previous = current;
        current += 8;

        const unsigned fourthByte = At<unsigned char>(data, 0x03);
        StepLate(previous, current, first, second,
                 residuals[fourthByte >> 4],
                 residuals[fourthByte & 0x0fu]);
        previous = current;
        current += 8;

        const unsigned fifthByte = At<unsigned char>(data, 0x04);
        StepLate(previous, current, first, second,
                 residuals[fifthByte >> 4],
                 residuals[fifthByte & 0x0fu]);
        previous = current;
        current += 8;

        data += 5;
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004e1070, nfs::math::ExpandPackedChain);
NFS_DIAGNOSTIC_CODE(0x004e1070, nfs::math::ExpandPackedChain);
