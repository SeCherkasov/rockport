#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/powertrain/engineracer.h"
#include "core/original_data/location.h"
#include "game/car/powertrain/clutch.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::math {
template <unsigned Pointer, unsigned First, unsigned Second, unsigned Third,
          auto FirstScale, auto SecondScale, auto ThirdScale>
float CombineTableEntries(void*, unsigned char);
}

namespace nfs::car {
namespace {
struct __attribute__((may_alias)) RatioWord { volatile unsigned bits; };
long double Wide(float value) { return value; }
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
float Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
}
float Quarter() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatQuarter));
}
float RatioFloor() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedVehicleAndMathEpsilon));
}
float RadiansPerRPM() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008A9398));
}
float RPMPerRadian() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008A9394));
}
unsigned RawRatio(const volatile void* address) {
    return reinterpret_cast<const volatile RatioWord*>(address)->bits;
}
const void* RatioAt(attrib::Array* held, volatile unsigned& originalIndex) {
    const unsigned count = Named<decltype(attrib::ArrayGetCount)>(
        &attrib::ArrayGetCount)(held);
    // Count may replace the caller's original index; read it after the call.
    const unsigned index = originalIndex;
    if (index >= count) {
        return attrib::DefaultValuePtr(4);
    }
    const unsigned address = static_cast<unsigned>(
        reinterpret_cast<std::uintptr_t>(held)) + index * 4u + 8u;
    return reinterpret_cast<const void*>(address);
}
long double CombineDemand(void* table, unsigned char half) {
    // Accepted float-declared provider leaves physical ST0 wide; native
    // 691DB5/691DC7 multiply before the first explicit F32 publication.
    long double answer;
    asm volatile("" : "=t"(answer) : "0"(
        math::CombineTableEntries<0x8u, 0x28u, 0x40u, 0x30u, NFS_COPY_LOCATION(earlySharedFloat0p01),
                                 NFS_COPY_LOCATION(sharedNumeric0p002), NFS_COPY_LOCATION(sharedInchesToMetres)>(table, half)) : "memory");
    return answer;
}
}

long double EngineRacer::RatioChange(EngineGearArguments& incoming) {
    attrib::Array* const firstArray = gearRatios;
    const void* const first = RatioAt(firstArray, incoming.first);
    attrib::Array* const secondArray = gearRatios;
    incoming.first = RawRatio(first);
    const void* const second = RatioAt(secondArray, incoming.second);
    const long double above = Wide(std::bit_cast<float>(incoming.first));
    const unsigned belowBits = RawRatio(second);
    bool aboveZero = above > Wide(Zero());
    // Native 691B8A compares before publishing the original second word.
    // Materialize the comparison so its FP exception boundary stays first.
    asm volatile("" : "+r"(aboveZero) : : "memory");
    incoming.second = belowBits;
    if (!aboveZero) {
        return Zero();
    }
    const long double below = Wide(std::bit_cast<float>(incoming.second));
    if (!(below > Wide(RatioFloor()))) {
        return Zero();
    }
    // Both arguments are now the actual numerator/denominator scratch words.
    return Wide(std::bit_cast<float>(incoming.first)) /
           Wide(std::bit_cast<float>(incoming.second));
}

long double EngineRacer::BlendGearDemand() {
    void* const table = reinterpret_cast<unsigned char*>(this) + 0x16c;
    const float lower = Narrow(CombineDemand(table, 0) * Half());
    const long double upper = CombineDemand(table, 1) * Half();
    return (upper + Wide(lower)) * Half();
}

long double EngineRacer::GuessRPM(EngineGearArguments& incoming) {
    const long double total = BlendGearDemand();
    if (total <= Wide(Zero())) {
        EngineRpmLimits* const limits = rpmLimits;
        return limits->minimum;
    }
    const bool negative =
        Wide(std::bit_cast<float>(incoming.first)) < Wide(Zero());
    long double magnitude = Wide(std::bit_cast<float>(incoming.first));
    if (negative) {
        magnitude = -magnitude;
    }
    const long double shareWide = magnitude / total;
    EngineRpmLimits* const heldLimits = rpmLimits;
    attrib::Array* const heldRatios = gearRatios;
    const unsigned gainBits = RawRatio(reinterpret_cast<const unsigned char*>(
        heldRatios) + 0x80);
    const float share = Narrow(shareWide);
    const float top = Narrow(Wide(heldLimits->maximum) * RadiansPerRPM());
    // Native reuses original demand before the count/index callback boundary.
    incoming.first = std::bit_cast<unsigned>(top);
    const float bottom = Narrow(Wide(heldLimits->minimum) * RadiansPerRPM());
    const void* const ratio = RatioAt(heldRatios, incoming.second);
    EngineRpmLimits* const freshLimits = rpmLimits;
    const long double topLimit = freshLimits->maximum;
    const unsigned bottomLimitBits = RawRatio(&freshLimits->minimum);
    incoming.second = bottomLimitBits;

    long double blend = Wide(std::bit_cast<float>(gainBits)) *
                        Wide(std::bit_cast<float>(RawRatio(ratio)));
    blend *= Wide(share);
    const long double topAfterLookup =
        Wide(std::bit_cast<float>(incoming.first));
    blend *= (topAfterLookup - Wide(bottom)) / topAfterLookup;
    blend += Wide(bottom);
    blend *= RPMPerRadian();
    const float rounded = Narrow(blend);
    long double answer = blend < topLimit ? Wide(rounded) : topLimit;
    const long double bottomLimit =
        Wide(std::bit_cast<float>(incoming.second));
    if (bottomLimit > answer) {
        answer = bottomLimit;
    }
    return answer;
}

int EngineRacer::SelectGear(volatile int& originalIndex) {
    attrib::Array* const heldRatios = gearRatios;
    const unsigned count = Named<decltype(attrib::ArrayGetCount)>(
        &attrib::ArrayGetCount)(heldRatios);
    const int index = originalIndex;
    if (static_cast<unsigned>(index) >= count) {
        return 0;
    }
    const int previous = selectedGear;
    if (index == previous || index < 0) {
        return 0;
    }
    long double delay = ShiftDurationEntry(this, static_cast<unsigned>(index));
    if (index < previous) {
        delay *= Quarter();
    }
    shiftTimer = Narrow(delay);
    selectedGear = index;
    // Existing Clutch72 prefix is embedded here; no new owner is invented.
    auto& clutch = *reinterpret_cast<Clutch*>(&field_198);
    if (clutch.mode == 0u) {
        clutch.mode = 2u;
    }
    return 1;
}
}  // namespace nfs::car
