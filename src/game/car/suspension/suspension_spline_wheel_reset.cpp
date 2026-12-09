#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/wheel.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
unsigned char NFS_THISCALL InitPosition_671730(void*, void*, unsigned);

union __attribute__((may_alias)) SplineResetScalar {
    volatile float value;
    volatile unsigned bits;
};
union __attribute__((may_alias)) SplineResetVector {
    float output[3];
    volatile float value[3];
};
struct SplineWheelResetContext {
    void* body;
    SplineResetVector up;
    unsigned grounded = 0;
};
namespace {
struct __attribute__((may_alias)) ResetWheel {
    unsigned char unk_00[0x3c];
    SplineResetVector axis;
    SplineResetScalar centerHeight;
    unsigned char unk_4c[0x2c];
    SplineResetScalar support;
    unsigned char unk_7c[0x50];
    volatile unsigned tag;
};
using BodyFn = void* NFS_THISCALL(void*);
using UpFn = void NFS_THISCALL(void*, float*);
using CountFn = unsigned NFS_THISCALL(void*);
using HeightFn = long double NFS_THISCALL(void*, unsigned);
struct OwnerTable { unsigned char unk_00[0x54]; BodyFn* body; };
struct BodyTable { unsigned char unk_00[0x3c]; UpFn* up; };
struct CountTable { unsigned char unk_00[8]; CountFn* count; };
struct HeightTable { unsigned char unk_00[0x64]; HeightFn* height; };
static_assert(offsetof(ResetWheel, axis) == 0x3c);
static_assert(offsetof(ResetWheel, centerHeight) == 0x48);
static_assert(offsetof(ResetWheel, support) == 0x78);
static_assert(offsetof(ResetWheel, tag) == 0xcc);
template<class T> T& TableOf(void* object) { return **reinterpret_cast<T* volatile*>(object); }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
ResetWheel& WheelAt(SuspensionSpline* self, unsigned index) {
    // Count is callback-owned. Preserve the original unsigned scaled address,
    // including values beyond the four declared construction slots.
    const unsigned address = reinterpret_cast<unsigned>(self) + 0x180u + index * 4u;
    return **reinterpret_cast<ResetWheel* volatile*>(address);
}
SplineResetScalar SupportFactor(const SplineResetVector& up, const ResetWheel& wheel) {
    long double dot = static_cast<long double>(up.value[2]) * wheel.axis.value[2];
    asm volatile("" : "+t"(dot) :: "memory");
    dot += static_cast<long double>(up.value[1]) * wheel.axis.value[1];
    asm volatile("" : "+t"(dot) :: "memory");
    dot += static_cast<long double>(up.value[0]) * wheel.axis.value[0];
    SplineResetScalar rounded;
    // Native69177D publishes F32 while the wide dot controls the first gate.
    asm volatile("fsts %0" : "=m"(rounded.value), "+t"(dot) :: "memory");
    SplineResetScalar factor;
    if (dot < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        if (Constant(NFS_AT_INT(sharedFloatZero)) > rounded.value) factor.bits = 0;
        else factor.bits = rounded.bits;
    } else {
        factor.value = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    }
    return factor;
}
}  // namespace

void SuspensionSpline::ResetPlacedWheel(SplineWheelResetContext& context, unsigned index) {
    auto& wheel = WheelAt(this, index);
    reinterpret_cast<Wheel*>(&wheel)->ResetContactState();
    const unsigned tag = wheel.tag;
    if (InitPosition_671730(&wheel, context.body, tag) == 0) return;
    const SplineResetScalar factor = SupportFactor(context.up, wheel);
    void* const part = &field_4c;
    long double support = TableOf<HeightTable>(part).height(part, index);
    support *= factor.value;
    asm volatile("" : "+t"(support) :: "memory");
    support += wheel.centerHeight.value;
    if (!(support > Constant(NFS_AT_INT(sharedFloatZero)))) {
        support = Constant(NFS_AT_INT(sharedFloatZero));
    }
    // Count uses the retained wide support, even if its F32 publication is zero.
    asm volatile("fsts %0" : "=m"(wheel.support.value), "+t"(support) :: "memory");
    if (support > Constant(NFS_AT_INT(sharedFloatZero))) ++context.grounded;
}

void SuspensionSpline::ResetWheelPlacement() {
    SplineWheelResetContext context;
    void* const holder = resetOwner;
    context.body = TableOf<OwnerTable>(holder).body(holder);
    TableOf<BodyTable>(context.body).up(context.body, context.up.output);
    void* const part = &field_4c;
    for (unsigned index = 0; index < TableOf<CountTable>(part).count(part); ++index) {
        ResetPlacedWheel(context, index);
    }
    groundedWheelCount = context.grounded;
    resetMarker = 0;
}
void NFS_THISCALL SuspensionSpline::ResetWheelPlacementEntry(void* self) {
    static_cast<SuspensionSpline*>(self)->ResetWheelPlacement();
}
}  // namespace nfs::car
NFS_BIND_CODE(0x006916f0, nfs::car::SuspensionSpline::ResetWheelPlacementEntry);
NFS_DIAGNOSTIC_CODE(0x006916f0, nfs::car::SuspensionSpline::ResetWheelPlacementEntry);

namespace nfs::car {
unsigned NFS_THISCALL SuspensionSpline::WheelCount(void*) {
    return 4u;
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006ae2f0, nfs::car::SuspensionSpline::WheelCount);
NFS_DIAGNOSTIC_CODE(0x006ae2f0, nfs::car::SuspensionSpline::WheelCount);
