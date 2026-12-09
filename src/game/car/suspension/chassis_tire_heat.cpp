#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/suspension/chassis_state.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::car {
namespace {

// This operation proves only the blend word, not the full Chassis size.
struct __attribute__((may_alias)) TireHeatStorage {
    unsigned char unk_00[0x8c];
    volatile float tireHeatBlend;
};
struct TireHeatWheelList;
struct TireHeatWheelTable {
    void* unk_00[2];
    unsigned NFS_THISCALL (*count)(TireHeatWheelList*);
    void* unk_0c[9];
    long double NFS_THISCALL (*sample)(TireHeatWheelList*, unsigned index);
};
struct __attribute__((may_alias)) TireHeatWheelList {
    TireHeatWheelTable* volatile table;
};
static_assert(offsetof(TireHeatStorage, tireHeatBlend) == 0x8c);
static_assert(offsetof(Chassis, field_4c) == 0x4c);
static_assert(offsetof(TireHeatWheelTable, count) == 8);
static_assert(offsetof(TireHeatWheelTable, sample) == 0x30);
static_assert(offsetof(ChassisState, step) == 0xc0);
static_assert(offsetof(ChassisState, controlFlags) == 0xc4);

TireHeatStorage& Storage(Chassis& self) {
    return reinterpret_cast<TireHeatStorage&>(self);
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
unsigned char HeatSwitch(const ChassisState& state) {
    return *reinterpret_cast<const volatile unsigned char*>(&state.controlFlags);
}

bool StrictlyAbove(long double value, const volatile float& mark) {
    unsigned short status;
    asm volatile("fcoms %2\n\tfnstsw %%ax"
                 : "=a"(status) : "t"(value), "m"(mark) : "memory");
    return (status & 0x4100u) == 0;
}
unsigned short CompareThenPublish(long double value, volatile float& blend,
                                  const volatile float& limit) {
    unsigned short status;
    // Native68D4BE/C4/CA and68D50B/511/517 compare wide, publish F32,
    // then observe that comparison. The later clamp makes a second store.
    asm volatile("fcoms %3\n\tfsts %0\n\tfnstsw %%ax"
                 : "=m"(blend), "=a"(status)
                 : "t"(value), "m"(limit) : "memory");
    return status;
}
long double HeatStep(const ChassisState& state, unsigned rateAddress) {
    long double step = static_cast<long double>(state.step.value) *
                       Constant(rateAddress);
    // Native completes the product before reading the current blend.
    asm volatile("" : "+t"(step) : : "memory");
    return step;
}
}  // namespace

bool Chassis::HasLoadedHeatWheel() {
    auto& wheels = *reinterpret_cast<TireHeatWheelList*>(&field_4c);
    unsigned index = 0;
    if (wheels.table->count(&wheels) == 0) return false;
    for (;;) {
        const long double reading = wheels.table->sample(&wheels, index);
        if (StrictlyAbove(reading, Constant(NFS_AT(sharedGeneralHalf)))) return true;
        ++index;
        // Both the table and the count are fresh after each sample callback.
        if (index >= wheels.table->count(&wheels)) return false;
    }
}

void Chassis::WarmTireHeat(const ChassisState& state) {
    auto& blend = Storage(*this).tireHeatBlend;
    long double sum = HeatStep(state, NFS_AT(sharedFloatOneThird)) + blend;
    const unsigned short status = CompareThenPublish(
        sum, blend, Constant(NFS_AT(sharedUnitAndBaseInterface)));
    const bool below = (status & 0x0100u) != 0;
    const bool unordered = (status & 0x0400u) != 0;
    // Native TEST AH,5/JNP retains wide only when C0 and C2 differ.
    if (below == unordered) sum = Constant(NFS_AT(sharedUnitAndBaseInterface));
    // Keep the original wide ST0 through the final native F32 store.
    asm volatile("fstps %0" : "=m"(blend) : "t"(sum) : "st", "memory");
}

void Chassis::CoolTireHeat(const ChassisState& state) {
    auto& blend = Storage(*this).tireHeatBlend;
    if (!StrictlyAbove(blend, Constant(NFS_AT(sharedFloatZero)))) return;
    const long double step = HeatStep(state, NFS_AT(sharedFloatOneSixth));
    long double left = static_cast<long double>(blend) - step;
    const unsigned short status = CompareThenPublish(
        left, blend, Constant(NFS_AT(sharedFloatZero)));
    if ((status & 0x4100u) != 0) left = Constant(NFS_AT(sharedFloatZero));
    // Keep the original wide ST0 through the final native F32 store.
    asm volatile("fstps %0" : "=m"(blend) : "t"(left) : "st", "memory");
}

void Chassis::UpdateTireHeat(const ChassisState& state) {
    Chassis* heldOwner = this;
    const ChassisState* heldState = &state;
    // Native holds both the original ECX and the source from S+4 across
    // callbacks. Do not recover either from a potentially aliased formal.
    asm volatile("" : "+r"(heldOwner), "+r"(heldState) : : "memory");
    if ((HeatSwitch(*heldState) & 1u) == 0) {
        heldOwner->CoolTireHeat(*heldState);
        return;
    }
    if (heldOwner->HasLoadedHeatWheel()) heldOwner->WarmTireHeat(*heldState);
}

void NFS_THISCALL Chassis::UpdateTireHeatEntry(void* self, const ChassisState* state) {
    static_cast<Chassis*>(self)->UpdateTireHeat(*state);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068D460, nfs::car::Chassis::UpdateTireHeatEntry);
NFS_DIAGNOSTIC_CODE(0x0068D460, nfs::car::Chassis::UpdateTireHeatEntry);
