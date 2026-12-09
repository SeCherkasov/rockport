#include "game/sim/cinematic_storage.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/car/render/car_part_grid.h"
#include "game/car/render/car_render_conn.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::sweep19 {
int NFS_THISCALL EitherGlobalMatches_744c00(void*);
}

namespace nfs::car {
// These two words are the original incoming packet, not a private copy.
// Parts replaces the second word with its flag destination; steering later
// replaces the first with its rounded step and the second with its low bound.
struct __attribute__((may_alias)) CarControlArguments {
    volatile unsigned stepBits;
    volatile unsigned targetsOrFlagsBits;
};
struct __attribute__((may_alias)) CarControlTargets {
    unsigned char unk_00[0x44];
    volatile float steering[2];
    unsigned char unk_4c[8];
    volatile unsigned partFlags[3];
};
static_assert(sizeof(CarControlArguments) == 8);
static_assert(offsetof(CarControlTargets, steering) == 0x44);
static_assert(offsetof(CarControlTargets, partFlags) == 0x54);

namespace {
using ControlFloat = float __attribute__((may_alias));
using ControlWord = unsigned __attribute__((may_alias));
template<class T> const volatile T& Global(std::uintptr_t address) {
    return *reinterpret_cast<const volatile T*>(address);
}
volatile ControlFloat& Step(volatile CarControlArguments& incoming) {
    return reinterpret_cast<volatile ControlFloat&>(incoming.stepBits);
}
volatile ControlFloat& LowBound(volatile CarControlArguments& incoming) {
    return reinterpret_cast<volatile ControlFloat&>(incoming.targetsOrFlagsBits);
}
void ClearAngle(volatile float& angle) {
    *reinterpret_cast<volatile ControlWord*>(&angle) = 0u;
}

// Ordered comparisons reproduce the native C0/C2 tests: unordered replies
// keep the target in the walk and select the upper bound in the clamp.
void WalkAngle(volatile float& angle, const volatile float& wanted,
               const volatile float& step) {
    const long double target = wanted;
    if (target - step > angle) {
        angle = static_cast<float>(static_cast<long double>(step) + angle);
    } else if (static_cast<long double>(step) + target < angle) {
        angle = static_cast<float>(static_cast<long double>(angle) - step);
    } else {
        angle = static_cast<float>(target);
    }
}
void ClampAngle(volatile float& angle, const volatile float& bound,
                const volatile float& low) {
    long double value = angle;
    if (!(value < bound)) value = bound;
    const long double lower = low;
    if (lower > value) value = lower;
    angle = static_cast<float>(value);
}
__attribute__((noipa)) void UpdatePartsIncoming(CarRenderConn* owner,
                                               volatile CarControlArguments* incoming) {
    owner->UpdatePartsIncoming(*incoming);
}
__attribute__((noipa)) void UpdateSteeringIncoming(CarRenderConn* owner,
                                                  volatile CarControlArguments* incoming) {
    owner->UpdateSteeringIncoming(*incoming);
}
}  // namespace

void CarRenderConn::UpdatePartsIncoming(volatile CarControlArguments& incoming) {
    auto* targets = reinterpret_cast<CarControlTargets*>(incoming.targetsOrFlagsBits);
    asm volatile("" : "+r"(targets) : : "memory");
    incoming.targetsOrFlagsBits = reinterpret_cast<std::uintptr_t>(&partFlags[0]);
    unsigned word = 0;
    while (word < 3) {
        const unsigned current = partFlags[word];
        const unsigned wanted = targets->partFlags[word];
        if (current != wanted) break;
        ++word;
    }
    if (word == 3) return;

    for (unsigned bit = 0; bit < 76; ++bit) {
        const unsigned which = bit >> 5;
        const unsigned shift = bit & 31u;
        const unsigned wantedWord = targets->partFlags[which];
        const unsigned currentWord = partFlags[which];
        const auto wanted = static_cast<unsigned char>((wantedWord >> shift) & 1u);
        if (wanted != ((currentWord >> shift) & 1u)) {
            auto* grid = renderInfo;
            if (grid) SetCarPartColumn(reinterpret_cast<CarPartGrid*>(grid), static_cast<int>(bit), wanted);
        }
    }
    // 745C4C..745C61 reloads the published physical destination after all
    // callbacks. Its first source word is loaded before that pointer reload.
    const unsigned first = targets->partFlags[0];
    auto* destination = reinterpret_cast<volatile unsigned*>(incoming.targetsOrFlagsBits);
    destination[0] = first;
    destination[1] = targets->partFlags[1];
    destination[2] = targets->partFlags[2];
}

bool CarRenderConn::CanUpdateSteering(float reach, unsigned overrideActive) {
    if (overrideActive != 0) return true;
    if (static_cast<unsigned char>(sweep19::EitherGlobalMatches_744c00(this)) != 0)
        return true;
    const unsigned available = steeringSupportCount;
    return available >= steeringRequiredCount && available != 0 &&
           !(steeringDistance > reach);
}

void CarRenderConn::WalkSteering(CarControlTargets& targets,
                                 volatile CarControlArguments& incoming,
                                 float bound, float step) {
    // The rounded step lives in original S+4 and is reread by each walk.
    // Publish it before reading the first requested angle (745AAB/745AAF).
    Step(incoming) = step;
    WalkAngle(steering[0], targets.steering[0], Step(incoming));
    const long double lower = -static_cast<long double>(bound);
    LowBound(incoming) = static_cast<float>(lower);
    ClampAngle(steering[0], bound, LowBound(incoming));
    WalkAngle(steering[1], targets.steering[1], Step(incoming));
    LowBound(incoming) = static_cast<float>(lower);
    ClampAngle(steering[1], bound, LowBound(incoming));
}

void CarRenderConn::UpdateSteeringIncoming(volatile CarControlArguments& incoming) {
    const long double reachBase = ::nfs::render::VehicleEffectScale();
    const unsigned overrideActive = Global<unsigned>(::nfs::sim::CinematicDirectorAddress());
    const volatile float reach = static_cast<float>(reachBase * Global<float>(NFS_AT(rdata_008B2F54)));
    if (!CanUpdateSteering(reach, overrideActive)) {
        ClearAngle(steering[1]);
        ClearAngle(steering[0]);
        return;
    }
    auto* attributes = reinterpret_cast<unsigned char*>(this) + 0x14;
    const void* bandValue = attrib::GetValuePtr(attributes, 0xa9633fdeu, 0);
    if (!bandValue) bandValue = attrib::DefaultValuePtr(4);
    const float bound = static_cast<float>(
        static_cast<long double>(*static_cast<const volatile float*>(bandValue)) *
        Global<float>(NFS_AT(rdata_008AAE90)));
    const void* rateValue = attrib::GetValuePtr(attributes, 0x79356463u, 0);
    if (!rateValue) rateValue = attrib::DefaultValuePtr(4);
    const long double amount = Step(incoming);
    auto* targets = reinterpret_cast<CarControlTargets*>(incoming.targetsOrFlagsBits);
    asm volatile("" : "+r"(targets) : : "memory");
    const float step = static_cast<float>(amount *
        *static_cast<const volatile float*>(rateValue) * Global<float>(NFS_AT(rdata_008AAE90)));
    WalkSteering(*targets, incoming, bound, step);
}

// Both native entries consume two words and publish into their physical
// formals. Keep that boundary while the owned work remains ordinary C++.
__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarRenderParts(
    CarRenderConn*, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [update] "i"(&UpdatePartsIncoming) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarRenderSteering(
    CarRenderConn*, unsigned, RenderFrameState*) {
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [update] "i"(&UpdateSteeringIncoming) : "memory");
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00745bc0, nfs::car::UpdateCarRenderParts);
NFS_DIAGNOSTIC_CODE(0x00745bc0, nfs::car::UpdateCarRenderParts);
NFS_BIND_CODE(0x007459f0, nfs::car::UpdateCarRenderSteering);
NFS_DIAGNOSTIC_CODE(0x007459f0, nfs::car::UpdateCarRenderSteering);
