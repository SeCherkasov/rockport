#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/curves/sound_curves.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/runtime/exit_registry.h"
#include "game/attrib/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* NFS_THISCALL StoreInterval(void*, float, float, float, float);
}

namespace nfs::audio {
static_assert(sizeof(RangeCurve) == 0x1c);

namespace sound_curves::detail {
constinit RangeCurve gearbox{};
constinit RangeCurve roadNoiseGain{};
constinit RangeCurve bottomOut{};
constinit RangeCurve weatherGain{};
constinit RangeCurve roadNoisePitch{};
constinit RangeCurve tunnelSpeed{};
}  // namespace sound_curves::detail

namespace {
// The original initializes this curve but never samples it.
constinit RangeCurve startupOnlyCurve{};

RangeCurve& StartupOnlyCurve() {
    return startupOnlyCurve;
}

// Keep each original registration even though its exit callback has no work.
template <unsigned StartupEntry>
void StaticCurveCleanup() {}

template <unsigned StartupEntry>
int InitializeCurve(RangeCurve* curve, float outputStart, float outputEnd,
                    float inputStart, float inputEnd) {
    math::StoreInterval(curve, outputStart, outputEnd, inputStart, inputEnd);
    return runtime::ExitRegistry::RegisterAtExit(&StaticCurveCleanup<StartupEntry>);
}

using RawWord = unsigned __attribute__((may_alias));

RawWord ReadRawWord(unsigned address) {
    return *reinterpret_cast<const RawWord*>(address);
}

float ReadFloat(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

int InitializeGearboxCurve() {
    return InitializeCurve<0x885ab0>(&sound_curves::Gearbox(),
                                    26000.f, 32767.f, 4000.f, 7000.f);
}

int InitializeStartupOnlyCurve() {
    return InitializeCurve<0x885ae0>(&StartupOnlyCurve(),
                                    20000.f, 32767.f, 12.f, 60.f);
}

int InitializeRoadNoisePitch() {
    return InitializeCurve<0x885b10>(&sound_curves::RoadNoisePitch(),
                                    3600.f, 4400.f, 12.f, 60.f);
}

int InitializeRoadNoiseGain() {
    return InitializeCurve<0x885b60>(&sound_curves::RoadNoiseGain(),
                                    1500.f, 4500.f, 0.f, 100.f);
}

int InitializeWeatherGain() {
    return InitializeCurve<0x885b90>(&sound_curves::WeatherGain(),
                                    1.f, 0.25f, 0.f, 70.f);
}

int InitializeTunnelCurve() {
    return InitializeCurve<0x885c60>(&sound_curves::TunnelSpeed(),
                                    0.f, 1.f, 18.f, 45.f);
}

int InitializeBottomOutCurve() {
    return InitializeCurve<0x885cb0>(&sound_curves::BottomOut(),
                                    0.f, 1.f, 0.f, 0.65f);
}

int InitializeWheelInputRange() {
    const unsigned sourceLow = NFS_AT(data_008EE6B8);
    const unsigned sourceHigh = NFS_AT(data_008EE6BC);
    const float low = ReadFloat(sourceLow);
    const float high = ReadFloat(sourceHigh);
    const float step = ReadFloat(NFS_AT(sharedAudioAndMathFloat1eMinus6));
    StoreWordAt(NFS_AT(data_008EEB10), ReadRawWord(sourceLow));
    StoreWordAt(NFS_AT(data_008EEB14), ReadRawWord(sourceHigh));
    long double gap = static_cast<long double>(high) - low;
    if (gap < 0) gap = -gap;
    if (gap < step) {
        volatile float upper = static_cast<long double>(high) + step;
        StoreWordAt(NFS_AT(data_008EEB14), static_cast<float>(upper));
    }
    return runtime::ExitRegistry::RegisterAtExit(&StaticCurveCleanup<0x885850>);
}

}  // namespace
}  // namespace nfs::audio

#define NFS_SOUND_CURVE_ENTRY(address, entry)                    \
    NFS_BIND_CODE(address, nfs::audio::entry);                   \
    NFS_DIAGNOSTIC_CODE(address, nfs::audio::entry)
NFS_SOUND_CURVE_ENTRY(0x00885850, InitializeWheelInputRange);
NFS_SOUND_CURVE_ENTRY(0x00885ab0, InitializeGearboxCurve);
NFS_SOUND_CURVE_ENTRY(0x00885ae0, InitializeStartupOnlyCurve);
NFS_SOUND_CURVE_ENTRY(0x00885b10, InitializeRoadNoisePitch);
NFS_SOUND_CURVE_ENTRY(0x00885b60, InitializeRoadNoiseGain);
NFS_SOUND_CURVE_ENTRY(0x00885b90, InitializeWeatherGain);
NFS_SOUND_CURVE_ENTRY(0x00885c60, InitializeTunnelCurve);
NFS_SOUND_CURVE_ENTRY(0x00885cb0, InitializeBottomOutCurve);
#undef NFS_SOUND_CURVE_ENTRY
