#include "game/car/effects/car_wheel_effects.h"
#include "game/attrib/instances/attrib.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "core/hook.h"

namespace nfs::attrib {
unsigned NFS_THISCALL ArrayGetCount(const Array*);
}

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) EffectProfile {
    volatile unsigned unk_00;
    volatile unsigned key;
    volatile unsigned unk_08;
    volatile unsigned lowerSpeedBits;
    volatile unsigned upperSpeedBits;
};
struct ProfileArray {
    unsigned char header[8];
    EffectProfile profiles[3];
};
struct SurfaceProfiles {
    ProfileArray base;
    ProfileArray middle;
    ProfileArray upper;
};
static_assert(sizeof(EffectProfile) == 20);
static_assert(sizeof(ProfileArray) == 0x44);
static_assert(offsetof(SurfaceProfiles, middle) == 0x44);
static_assert(offsetof(SurfaceProfiles, upper) == 0x88);

SurfaceProfiles* Tables(volatile attrib::CollectionHandle* surface) {
    return reinterpret_cast<SurfaceProfiles*>(surface->base);
}
unsigned Count(ProfileArray& array) {
    return attrib::ArrayGetCount(reinterpret_cast<const attrib::Array*>(&array));
}
const EffectProfile* Select(ProfileArray* array, unsigned index) {
    // The array base is held across the second count call, while the next
    // array selection reloads the enclosing handle's base.
    asm volatile("" : "+r"(array) : : "memory");
    const unsigned count = Count(*array);
    if (index < count) return reinterpret_cast<const EffectProfile*>(
        reinterpret_cast<unsigned>(array) + 8u + index * 20u);
    return static_cast<const EffectProfile*>(attrib::DefaultValuePtr(20));
}
const EffectProfile* SelectUpper(ProfileArray* array, volatile WheelSurfaceInput& incoming) {
    asm volatile("" : "+r"(array) : : "memory");
    const unsigned count = Count(*array);
    // The upper index lives in the original argument cell, including across
    // this second ArrayGetCount callback (738E20).
    const unsigned index = incoming.surfaceOrUpperIndex;
    if (index < count) return reinterpret_cast<const EffectProfile*>(
        reinterpret_cast<unsigned>(array) + 8u + index * 20u);
    return static_cast<const EffectProfile*>(attrib::DefaultValuePtr(20));
}
void PublishKey(TireStateEffect& effect, unsigned key) {
    if (effect.key == key) return;
    effect.key = key;
    effect.dirty = 1;
    effect.idleUpdates = 0;
}
void ApplyLowerFirst(TireStateEffect& effect, const EffectProfile& profile) {
    const unsigned lower = profile.lowerSpeedBits;
    const unsigned key = profile.key;
    effect.lowerSpeedBits = lower;
    effect.upperSpeedBits = profile.upperSpeedBits;
    PublishKey(effect, key);
}
void ApplyKeyFirst(TireStateEffect& effect, const EffectProfile& profile) {
    const unsigned key = profile.key;
    effect.lowerSpeedBits = profile.lowerSpeedBits;
    effect.upperSpeedBits = profile.upperSpeedBits;
    PublishKey(effect, key);
}

// Native FCOMP status masks deliberately treat unordered slips as inside.
// Borrow the original cell for both comparisons rather than a float copy.
__attribute__((noipa)) bool InsideSlip(const volatile AliasWord& bits) {
    unsigned inside;
    const auto& high = *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008B4BB4));
    const auto& low = *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008B4BB0));
    asm volatile(
        "flds %[slip]\n\tfcomps %[high]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tje 1f\n\t"
        "flds %[slip]\n\tfcomps %[low]\n\tfnstsw %%ax\n\t"
        "testb $0x05,%%ah\n\tjnp 1f\n\tmovl $1,%%eax\n\tjmp 2f\n\t"
        "1: xorl %%eax,%%eax\n\t2:"
        : "=&a"(inside) : [slip] "m"(bits), [high] "m"(high), [low] "m"(low)
        : "st", "cc", "memory");
    return inside != 0;
}
__attribute__((noipa)) void RefreshIncoming(CarWheelEffects* owner,
                                           volatile WheelSurfaceInput* incoming) {
    owner->RefreshSurfaceIncoming(*incoming);
}
__attribute__((noipa)) void UpdateIncoming(CarWheelEffects* owner,
                                          volatile WheelEffectInput* incoming) {
    owner->UpdateIncoming(*incoming);
}
}  // namespace

void CarWheelEffects::RefreshSurfaceIncoming(volatile WheelSurfaceInput& incoming) {
    auto* owner = this;
    auto* surface = reinterpret_cast<volatile attrib::CollectionHandle*>(incoming.surfaceOrUpperIndex);
    asm volatile("" : "+r"(owner), "+r"(surface) : : "memory");
    const unsigned upperCount = Count(Tables(surface)->upper);
    const unsigned middleCount = Count(Tables(surface)->middle);
    const unsigned baseCount = Count(Tables(surface)->base);
    const unsigned char heldUpper = owner->upperTier;
    unsigned upperIndex;
    if (heldUpper && upperCount > 2u) upperIndex = 2;
    else upperIndex = owner->middleTier && upperCount > 1u ? 1u : 0u;
    // 738D95..738DB8 overwrite the original surface argument, after EDI has
    // retained its pointer. The following tier reads must see that publication.
    incoming.surfaceOrUpperIndex = upperIndex;
    unsigned middleIndex;
    if (heldUpper && middleCount > 2u) middleIndex = 2;
    else middleIndex = owner->middleTier && middleCount > 1u ? 1u : 0u;
    unsigned baseIndex;
    if (heldUpper && baseCount > 2u) baseIndex = 2;
    else baseIndex = owner->middleTier && baseCount > 1u ? 1u : 0u;
    const EffectProfile* upper = SelectUpper(&Tables(surface)->upper, incoming);
    const EffectProfile* middle = Select(&Tables(surface)->middle, middleIndex);
    // 738E5A/6A repurposes the same original cell a second time. Its later
    // read follows the base-table and collection callbacks and both prior writes.
    incoming.surfaceOrUpperIndex = reinterpret_cast<unsigned>(middle);
    const EffectProfile* base = Select(&Tables(surface)->base, baseIndex);
    // Keep the chosen record pointers across collection assignment callbacks.
    asm volatile("" : "+r"(upper), "+r"(base) : : "memory");
    owner->boundSurface.SetCollection(surface->collection);
    ApplyLowerFirst(owner->upperEffect, *upper);
    ApplyLowerFirst(owner->baseEffect, *base);
    ApplyKeyFirst(owner->middleEffect, *reinterpret_cast<const EffectProfile*>(
        incoming.surfaceOrUpperIndex));
}

struct CarWheelEffects::SurfaceUpdate {
    CarWheelEffects* owner;
    attrib::CollectionHandle surface;
    volatile bool owned = false;
};
void CarWheelEffects::SelectSurface(void* payload) {
    auto& update = *static_cast<SurfaceUpdate*>(payload);
    auto* owner = update.owner;
    asm volatile("" : "+r"(owner) : : "memory");
    auto* const built = static_cast<attrib::CollectionHandle*>(
        attrib::CollectionHandle::BindSurfaceOrFallback(&update.surface, reinterpret_cast<attrib::Collection*>(owner->surfaceKey)));
    update.owned = true;
    RefreshCarWheelSurface(owner, built);
}
void CarWheelEffects::ReleaseSurface(void* payload) {
    auto& update = *static_cast<SurfaceUpdate*>(payload);
    if (!update.owned) return;
    update.owned = false;
    update.surface.Release();
}
void CarWheelEffects::ReleaseEffects() {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    owner->baseEffect.ReleaseEmitter();
    owner->upperEffect.ReleaseEmitter();
    owner->middleEffect.ReleaseEmitter();
}
void CarWheelEffects::UpdateEffects(volatile WheelEffectInput& incoming) {
    auto* owner = this;
    unsigned heldStep = incoming.stepBits;
    const void* heldMatrix = incoming.matrix;
    const float* heldPosition = reinterpret_cast<const float*>(owner->positionWords);
    asm volatile("" : "+r"(owner), "+r"(heldMatrix), "+r"(heldPosition), "+r"(heldStep) : : "memory");
    const float* velocity = incoming.velocity;
    unsigned slip = incoming.slipBits[0];
    UpdateTireEffect(&owner->upperEffect, slip, velocity, heldMatrix, heldStep, heldPosition);
    velocity = incoming.velocity;
    slip = incoming.slipBits[1];
    UpdateTireEffect(&owner->middleEffect, slip, velocity, heldMatrix, heldStep, heldPosition);
    velocity = incoming.velocity;
    slip = incoming.slipBits[2];
    UpdateTireEffect(&owner->baseEffect, slip, velocity, heldMatrix, heldStep, heldPosition);
}
void CarWheelEffects::UpdateIncoming(volatile WheelEffectInput& incoming) {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    if (InsideSlip(incoming.slipBits[0]) && InsideSlip(incoming.slipBits[1]) &&
        InsideSlip(incoming.slipBits[2])) {
        owner->ReleaseEffects();
        return;
    }
    if (!(owner->flags & 1u)) return;
    SurfaceUpdate update;
    update.owner = owner;
    platform::RunWithRuntimeCleanup(SelectSurface, ReleaseSurface, &update);
    owner->UpdateEffects(incoming);
}

__attribute__((naked, noipa)) void NFS_THISCALL RefreshCarWheelSurface(
    CarWheelEffects*, attrib::CollectionHandle*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[refresh]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $4\n\t"
        : : [refresh] "i"(&RefreshIncoming) : "eax", "ecx", "edx", "cc", "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarWheelEffects(
    CarWheelEffects*, float, float, float, const float*, const void*, float) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[update]\n\taddl $8,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $24\n\t"
        : : [update] "i"(&UpdateIncoming) : "eax", "ecx", "edx", "cc", "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00738d50, nfs::car::RefreshCarWheelSurface);
NFS_DIAGNOSTIC_CODE(0x00738d50, nfs::car::RefreshCarWheelSurface);
NFS_BIND_CODE(0x007457d0, nfs::car::UpdateCarWheelEffects);
NFS_DIAGNOSTIC_CODE(0x007457d0, nfs::car::UpdateCarWheelEffects);
