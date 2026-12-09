#include "game/car/physics/articulation_binding.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/suspension/suspensiontrailer.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/suspension_wheel_forces.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void NFS_THISCALL SpendCounter(void*, float);
}

namespace nfs::car {
unsigned char NFS_THISCALL InitPosition_671730(void*, void*, unsigned);
union __attribute__((may_alias)) TrailerPlacementScalar {
    volatile unsigned bits;
    volatile float value;
    ChassisState* volatile state;
};
struct __attribute__((may_alias)) TrailerRideArguments {
    TrailerPlacementScalar first;
    TrailerPlacementScalar second;
};
struct TrailerPlacementContext { void* body; unsigned grounded = 0; };
static_assert(sizeof(TrailerRideArguments) == 8);
namespace {
struct __attribute__((may_alias)) PlacementWheel {
    unsigned char unk_00[0x48];
    TrailerPlacementScalar centerHeight;
    unsigned char unk_4c[0x2c];
    TrailerPlacementScalar support;
    unsigned char unk_7c[0x48];
    volatile unsigned tag;
};
struct __attribute__((may_alias)) RideAttributes {
    unsigned char unk_00[0x50];
    volatile float limit;
};
using BodyFn = void* NFS_THISCALL(void*);
using CountFn = unsigned NFS_THISCALL(void*);
using HeightFn = long double NFS_THISCALL(void*, unsigned);
using CorrectionFn = void NFS_THISCALL(void*, const void*);
using WheelContactFn = int NFS_THISCALL(void*);
struct OwnerTable { unsigned char unk_00[0x54]; BodyFn* body; };
struct CountTable { unsigned char unk_00[8]; CountFn* count; };
struct HeightTable { unsigned char unk_00[0x64]; HeightFn* height; };
struct CorrectionTable { unsigned char unk_00[0x38]; CorrectionFn* apply; };
struct WheelContactTable { unsigned char unk_00[0x4c]; WheelContactFn* hasContact; };
static_assert(offsetof(PlacementWheel, centerHeight) == 0x48);
static_assert(offsetof(PlacementWheel, support) == 0x78);
static_assert(offsetof(PlacementWheel, tag) == 0xc4);
template<class T> T& TableOf(void* object) { return **reinterpret_cast<T* volatile*>(object); }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
unsigned Word(unsigned address) { return *reinterpret_cast<const volatile unsigned*>(address); }
PlacementWheel& WheelAt(SuspensionTrailer* self, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(self) + 0xf4u + index * 4u;
    return **reinterpret_cast<PlacementWheel* volatile*>(address);
}
}  // namespace

void SuspensionTrailer::PlaceSupportWheel(TrailerPlacementContext& context, unsigned index) {
    auto& wheel = WheelAt(this, index);
    const unsigned tag = wheel.tag;
    if (InitPosition_671730(&wheel, context.body, tag) == 0) return;
    void* const part = &field_4c;
    long double support = TableOf<HeightTable>(part).height(part, index);
    support += wheel.centerHeight.value;
    if (!(support > Constant(NFS_AT_INT(sharedFloatZero)))) {
        support = Constant(NFS_AT_INT(sharedFloatZero));
    }
    // Native690BB9 narrows support before counting the retained wide value.
    asm volatile("fsts %0" : "=m"(wheel.support.value), "+t"(support) :: "memory");
    if (support > Constant(NFS_AT_INT(sharedFloatZero))) ++context.grounded;
}

void SuspensionTrailer::PlaceWheelSupports() {
    TrailerPlacementContext context;
    void* const holder = owner;
    context.body = TableOf<OwnerTable>(holder).body(holder);
    void* const part = &field_4c;
    for (unsigned index = 0; index < TableOf<CountTable>(part).count(part); ++index) {
        PlaceSupportWheel(context, index);
    }
    placementMarkerEC = 0;
    placementMarkerE4 = 0;
    groundedWheelCount = context.grounded;
}

void SuspensionTrailer::ComputeRideCorrection(TrailerRideArguments& actual) {
    // Both initial incoming words are held before GatherState. Native reuses
    // the first as the limit and the second as the rounded rear height.
    const unsigned step = actual.first.bits;
    ChassisState* const state = actual.second.state;
    Chassis::GatherStateEntry(this, __builtin_bit_cast(float, step), state);
    void* const articulation = unkInterface_d0;
    if (articulation != nullptr && !ArticulationRegistry::IsJoined(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(articulation) + 8u))) {
        state->stopInput.bits = 0;
        state->brake.bits = 0;
        state->throttle.bits = 0;
        state->driveVector.bits[0] = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
        state->driveVector.bits[1] = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
        state->driveVector.bits[2] = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    } else {
        auto* const attributes = static_cast<RideAttributes*>(rideHeightAttributes);
        long double limit = attributes->limit;
        void* const part = &field_4c;
        auto* heightTable = &TableOf<HeightTable>(part);
        asm volatile("" : "+t"(limit), "+r"(heightTable) :: "memory");
        limit *= Constant(NFS_AT_INT(rdata_008A9388));
        actual.first.value = limit;
        actual.second.value = heightTable->height(part, 2u);
        long double high = TableOf<HeightTable>(part).height(part, 0u);
        if (!(high > actual.second.value)) high = actual.second.value;
        high += state->bodyVector.value[1];
        asm volatile("" : "+t"(high) :: "memory");
        long double correction = static_cast<long double>(actual.first.value) - high;
        asm volatile("" : "+t"(correction) :: "memory");
        state->driveVector.bits[0] = 0;
        TrailerPlacementScalar rounded;
        rounded.value = correction;
        state->driveVector.bits[1] = rounded.bits;
        state->driveVector.bits[2] = 0;
    }
    void* const receiver = unkInterface_d4;
    TableOf<CorrectionTable>(receiver).apply(receiver, &state->driveVector);
}

void TrailerRideBorrowed(SuspensionTrailer* self, TrailerRideArguments* actual) {
    self->ComputeRideCorrection(*actual);
}
void NFS_THISCALL SuspensionTrailer::PlaceWheelSupportsEntry(void* self) {
    static_cast<SuspensionTrailer*>(self)->PlaceWheelSupports();
}
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionTrailer::ComputeRideCorrectionEntry(void*, float, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&TrailerRideBorrowed) : "memory");
}

// 0x006B2F30: wheel state is cleared between gathering the chassis state and
// publishing the ride correction. The last slot decides whether to reset the timer.
void NFS_THISCALL SuspensionTrailer::UpdateWheelStateEntry(SuspensionTrailer* self,
                                                            unsigned stepBits) {
    if (self->boundInterfaceCC == nullptr || self->boundInterfaceD4 == nullptr) return;

    alignas(8) ChassisState state;
    const float step = __builtin_bit_cast(float, stepBits);
    ComputeRideCorrectionEntry(self, step, &state);

    const unsigned zeroX = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    const unsigned zeroY = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    const unsigned zeroZ = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    for (void* wheel : self->wheels) {
        StoreWord(wheel, 0xe0, 0u);
        StoreWord(wheel, 0x5c, zeroX);
        StoreWord(wheel, 0x60, zeroY);
        StoreWord(wheel, 0x64, zeroZ);
        StoreWord(wheel, 0xd8, 0u);
        StoreWord(wheel, 0xdc, 0u);
    }

    PublishRideCorrectionEntry(self, &state);
    DirectWheelSuspension::SolveWheelForcesEntry(self, &state);
    for (void* wheel : self->wheels) math::SpendCounter(wheel, step);

    void* const wheelInterface = &self->field_4c;
    if (TableOf<WheelContactTable>(wheelInterface).hasContact(wheelInterface) != 0) {
        self->placementMarkerEC = 0;
    } else {
        self->elapsedWithoutWheelContact = step + self->elapsedWithoutWheelContact;
    }
}
}  // namespace nfs::car
NFS_BIND_CODE(0x00690b30, nfs::car::SuspensionTrailer::PlaceWheelSupportsEntry);
NFS_DIAGNOSTIC_CODE(0x00690b30, nfs::car::SuspensionTrailer::PlaceWheelSupportsEntry);
NFS_BIND_CODE(0x0069fee0, nfs::car::SuspensionTrailer::ComputeRideCorrectionEntry);
NFS_DIAGNOSTIC_CODE(0x0069fee0, nfs::car::SuspensionTrailer::ComputeRideCorrectionEntry);
NFS_BIND_CODE(0x006b2f30, nfs::car::SuspensionTrailer::UpdateWheelStateEntry);
NFS_DIAGNOSTIC_CODE(0x006b2f30, nfs::car::SuspensionTrailer::UpdateWheelStateEntry);
