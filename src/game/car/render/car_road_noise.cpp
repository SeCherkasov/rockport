#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/nis/original_data/nis_road_noise_gate.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/car/render/car_render_conn.h"
#include "game/car/render/road_noise_shape.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "game/attrib/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::math { float InverseLerp_401ae0(float, float, float); }
namespace nfs::car {
struct __attribute__((may_alias)) RoadNoiseAddArguments {
    volatile unsigned stepOrWave;
    volatile unsigned mask;
    volatile unsigned shapeRatioOrFirstTerm;
};
struct __attribute__((may_alias)) RoadNoiseUpdateArguments {
    volatile unsigned unused;
    volatile unsigned speedOrSecondSine;
    volatile unsigned sourceSineOrCandidate;
};
struct __attribute__((may_alias)) RoadNoiseSource {
    unsigned char unk_00[0x4c];
    volatile unsigned activeMask;
    unsigned char unk_50[0x3c];
    volatile unsigned fixedMask;
};
struct __attribute__((may_alias)) RoadNoisePart {
    unsigned char unk_00[0x90];
    const struct RoadNoisePartProfile* volatile profile;
};
struct __attribute__((may_alias)) RoadNoisePartProfile {
    unsigned char unk_00[0xcc];
    RoadNoiseShape shape;
};
struct __attribute__((may_alias)) RoadNoisePose {
    unsigned char unk_00[0x90];
    volatile float firstPositiveWeight;
    volatile float secondPositiveWeight;
    unsigned char unk_98[0xc];
    volatile float secondNegativeWeight;
    unsigned char unk_a8[0x18];
    volatile float firstNegativeWeight;
    unsigned char unk_c4[0x2cc];
    volatile float secondAccumulator;
    volatile float firstAccumulator;
    volatile float intensity;
    unsigned char unk_39c[4];
    volatile float phase;
};
static_assert(sizeof(RoadNoiseAddArguments) == 12);
static_assert(sizeof(RoadNoiseUpdateArguments) == 12);
static_assert(offsetof(RoadNoiseSource, fixedMask) == 0x8c);
static_assert(offsetof(RoadNoisePart, profile) == 0x90);
static_assert(offsetof(RoadNoisePartProfile, shape) == 0xcc);
static_assert(offsetof(RoadNoisePose, firstNegativeWeight) == 0xc0);
static_assert(offsetof(RoadNoisePose, secondAccumulator) == 0x390);
static_assert(offsetof(RoadNoisePose, firstAccumulator) == 0x394);
static_assert(offsetof(RoadNoisePose, intensity) == 0x398);
static_assert(offsetof(RoadNoisePose, phase) == 0x3a0);
namespace {
using NoiseFloat = float __attribute__((may_alias));
using NoiseWord = unsigned __attribute__((may_alias));
template<class T> const volatile T& Global(std::uintptr_t address) {
    return *reinterpret_cast<const volatile T*>(address);
}
volatile NoiseFloat& FloatWord(volatile unsigned& word) {
    return reinterpret_cast<volatile NoiseFloat&>(word);
}
unsigned Raw(const volatile float& value) {
    return *reinterpret_cast<const volatile NoiseWord*>(&value);
}
void RawStore(volatile float& value, unsigned bits) {
    *reinterpret_cast<volatile NoiseWord*>(&value) = bits;
}
long double Sine(long double value) {
    long double result;
    asm("fsin" : "=t"(result) : "0"(value));
    return result;
}
long double FoldNegative(long double value) {
    if (value < Global<float>(NFS_AT(sharedFloatZero))) value = -value;
    return value;
}
// The native caller keeps both a F32 ratio and the original wide ST0 reply.
// A raw cdecl3 seam avoids an added float-return spill at that boundary.
__attribute__((naked, noipa)) long double MapNoiseRampRaw(unsigned, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "pushl 16(%%ebp); pushl 12(%%ebp); pushl 8(%%ebp);"
        "call %P[map]; addl $12,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [map] "i"(&math::InverseLerp_401ae0) : "memory");
}
void CopyShape(RoadNoiseShape& destination, const RoadNoiseShape& source) {
    RawStore(destination.frequency, Raw(source.frequency));
    RawStore(destination.depth, Raw(source.depth));
    const unsigned start = Raw(source.rampStart);
    const unsigned end = Raw(source.rampEnd);
    RawStore(destination.rampStart, start);
    RawStore(destination.rampEnd, end);
}
__attribute__((noipa)) void AddIncoming(CarRenderConn* owner,
                                       volatile RoadNoiseAddArguments* incoming) {
    owner->AddRoadNoiseIncoming(*incoming);
}
__attribute__((noipa)) void UpdateIncoming(CarRenderConn* owner,
                                          volatile RoadNoiseUpdateArguments* incoming) {
    owner->UpdateRoadNoiseIncoming(*incoming);
}
}  // namespace

void CarRenderConn::AddRoadNoiseIncoming(volatile RoadNoiseAddArguments& incoming) {
    auto* shape = reinterpret_cast<const RoadNoiseShape*>(incoming.shapeRatioOrFirstTerm);
    asm volatile("" : "+r"(shape) : : "memory");
    if (static_cast<long double>(shape->depth) * shape->frequency * shape->rampEnd <=
        Global<float>(NFS_AT(sharedFloatZero))) return;
    const unsigned high = Raw(shape->rampEnd);
    const unsigned low = Raw(shape->rampStart);
    const unsigned step = incoming.stepOrWave;
    const long double ratio = MapNoiseRampRaw(step, low, high);
    FloatWord(incoming.shapeRatioOrFirstTerm) = static_cast<float>(ratio);
    // 7390E4 keeps the original wide ratio for the frequency product while
    // publishing its F32 copy to the actual third formal for the callback.
    FloatWord(incoming.stepOrWave) = static_cast<float>(ratio * shape->frequency);
    auto* attributes = reinterpret_cast<unsigned char*>(this) + 0x14;
    const void* value = attrib::GetValuePtr(attributes, 0x13eb7da2u, 0);
    if (!value) value = attrib::DefaultValuePtr(4);
    const long double attribute = *static_cast<const volatile float*>(value);
    const unsigned mask = incoming.mask;
    const volatile float amplitude = static_cast<float>(attribute * shape->depth *
        FloatWord(incoming.shapeRatioOrFirstTerm) * Global<float>(NFS_AT(rdata_008AAE90)));
    const unsigned lowPair = mask & 3u;
    const unsigned highPair = mask & 12u;
    const unsigned firstAndFourth = mask & 9u;
    const unsigned middlePair = mask & 6u;
    auto& pose = *reinterpret_cast<RoadNoisePose*>(this);
    incoming.shapeRatioOrFirstTerm = 0u;
    if ((lowPair | highPair) != 0) {
        long double term = Sine(static_cast<long double>(FloatWord(incoming.stepOrWave)) *
            pose.phase * Global<float>(NFS_AT(vehicleRenderTurnConstants)) *
            Global<float>(NFS_AT(sharedUnitAndBaseInterface))) * amplitude *
            Global<float>(NFS_AT(sharedGeneralHalf));
        FloatWord(incoming.shapeRatioOrFirstTerm) = static_cast<float>(term);
        if (lowPair == 0) {
            term = FoldNegative(term);
            FloatWord(incoming.shapeRatioOrFirstTerm) = static_cast<float>(term);
        }
        if (highPair == 0) {
            term = -FoldNegative(term);
            FloatWord(incoming.shapeRatioOrFirstTerm) = static_cast<float>(term);
        }
    }
    long double second = Global<float>(NFS_AT(sharedFloatZero));
    if ((lowPair | highPair) != 0) {
        second = Sine((static_cast<long double>(pose.phase) +
            Global<float>(NFS_AT(rdata_008B4924))) * FloatWord(incoming.stepOrWave) *
            Global<float>(NFS_AT(vehicleRenderTurnConstants)) * Global<float>(NFS_AT(sharedUnitAndBaseInterface))) *
            amplitude;
        if (firstAndFourth == 0) second = FoldNegative(second);
        if (middlePair == 0) second = -FoldNegative(second);
    }
    pose.firstAccumulator = static_cast<float>(
        static_cast<long double>(FloatWord(incoming.shapeRatioOrFirstTerm)) + pose.firstAccumulator);
    pose.secondAccumulator = static_cast<float>(second + pose.secondAccumulator);
}

void CarRenderConn::SelectRoadNoiseShape(RoadNoiseShape& selected, unsigned mask) {
    RawStore(selected.frequency, 0u);
    RawStore(selected.depth, 0u);
    RawStore(selected.rampStart, 0u);
    RawStore(selected.rampEnd, 0u);
    for (unsigned wheel = 0; wheel < 4; ++wheel) {
        if ((mask & (1u << wheel)) == 0) continue;
        const auto* part = static_cast<const RoadNoisePart*>(wheelServices[wheel]);
        const auto* profile = part->profile;
        const long double candidate = static_cast<long double>(profile->shape.depth) *
                                      profile->shape.frequency;
        const long double current = wheel == 0 ? Global<float>(NFS_AT(sharedFloatZero)) :
            static_cast<long double>(selected.frequency) * selected.depth;
        if (candidate > current) CopyShape(selected, profile->shape);
    }
}

void CarRenderConn::PublishRoadNoiseIntensity(volatile RoadNoiseUpdateArguments& incoming) {
    auto& pose = *reinterpret_cast<RoadNoisePose*>(this);
    FloatWord(incoming.sourceSineOrCandidate) = static_cast<float>(Sine(
        static_cast<long double>(pose.firstAccumulator) * Global<float>(NFS_AT(sharedUnitAndBaseInterface))));
    FloatWord(incoming.speedOrSecondSine) = static_cast<float>(Sine(
        static_cast<long double>(pose.secondAccumulator) * Global<float>(NFS_AT(sharedUnitAndBaseInterface))));
    long double best = static_cast<long double>(FloatWord(incoming.sourceSineOrCandidate)) *
                       pose.firstPositiveWeight;
    if (!(best > Global<float>(NFS_AT(sharedFloatZero))))
        best = Global<float>(NFS_AT(sharedFloatZero));
    pose.intensity = static_cast<float>(best);
    long double candidate = static_cast<long double>(FloatWord(incoming.sourceSineOrCandidate)) *
                            pose.firstNegativeWeight;
    FloatWord(incoming.sourceSineOrCandidate) = static_cast<float>(candidate);
    if (candidate > best) best = FloatWord(incoming.sourceSineOrCandidate);
    pose.intensity = static_cast<float>(best);
    candidate = static_cast<long double>(FloatWord(incoming.speedOrSecondSine)) *
                pose.secondPositiveWeight;
    FloatWord(incoming.sourceSineOrCandidate) = static_cast<float>(candidate);
    if (candidate > best) best = FloatWord(incoming.sourceSineOrCandidate);
    pose.intensity = static_cast<float>(best);
    candidate = static_cast<long double>(FloatWord(incoming.speedOrSecondSine)) *
                pose.secondNegativeWeight;
    FloatWord(incoming.sourceSineOrCandidate) = static_cast<float>(candidate);
    if (candidate > best) best = FloatWord(incoming.sourceSineOrCandidate);
    pose.intensity = static_cast<float>(best);
}

void CarRenderConn::UpdateRoadNoiseIncoming(volatile RoadNoiseUpdateArguments& incoming) {
    auto& pose = *reinterpret_cast<RoadNoisePose*>(this);
    RawStore(pose.secondAccumulator, 0u);
    RawStore(pose.firstAccumulator, 0u);
    RawStore(pose.intensity, 0u);
    const long double scaledReach = static_cast<long double>(::nfs::render::VehicleEffectScale()) *
                                    Global<float>(NFS_AT(sharedFloat30));
    const unsigned overrideActive = Global<unsigned>(::nfs::sim::CinematicDirectorAddress());
    const volatile float reach = static_cast<float>(scaledReach);
    if (!CanUpdateSteering(reach, overrideActive)) return;
    if (Global<unsigned>(NFS_AT(nisRoadNoiseGate)) != 0) return;
    auto* source = reinterpret_cast<const RoadNoiseSource*>(incoming.sourceSineOrCandidate);
    asm volatile("" : "+r"(source) : : "memory");
    const unsigned mask = source->activeMask;
    RoadNoiseShape selected;
    SelectRoadNoiseShape(selected, mask);
    unsigned heldStep = incoming.speedOrSecondSine;
    asm volatile("" : "+r"(heldStep) : : "memory");
    AddCarRoadNoise(this, heldStep, mask, &selected);
    const unsigned fixedMask = source->fixedMask;
    const unsigned activeMask = source->activeMask;
    AddCarRoadNoise(this, heldStep, fixedMask & activeMask, FixedRoadNoiseShape());
    PublishRoadNoiseIntensity(incoming);
}

__attribute__((naked, noipa)) void NFS_THISCALL AddCarRoadNoise(
    CarRenderConn*, unsigned, unsigned, const RoadNoiseShape*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[add]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $12"
        : : [add] "i"(&AddIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarRoadNoise(
    CarRenderConn*, unsigned, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $12"
        : : [update] "i"(&UpdateIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x007390b0, nfs::car::AddCarRoadNoise);
NFS_DIAGNOSTIC_CODE(0x007390b0, nfs::car::AddCarRoadNoise);
NFS_BIND_CODE(0x00745c70, nfs::car::UpdateCarRoadNoise);
NFS_DIAGNOSTIC_CODE(0x00745c70, nfs::car::UpdateCarRoadNoise);
