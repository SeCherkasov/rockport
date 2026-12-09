#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/car/suspension/suspensiontraffic.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
unsigned char NFS_THISCALL InitPosition_671730(void*, void*, unsigned);
struct TrafficPlacementContext {
    void* body;
    unsigned supported = 0;
};
namespace {
struct __attribute__((may_alias)) PlacementWheel {
    unsigned char unk_00[0x48];
    volatile float centerHeight;
    unsigned char unk_4c[0x2c];
    volatile float support;
    unsigned char unk_7c[0x48];
    volatile unsigned tag;
};
using BodyFn = void* NFS_THISCALL(void*);
using CountFn = unsigned NFS_THISCALL(void*);
using HeightFn = long double NFS_THISCALL(void*, unsigned);
struct OwnerTable { unsigned char unk_00[0x54]; BodyFn* body; };
struct CountTable { unsigned char unk_00[8]; CountFn* count; };
struct HeightTable { unsigned char unk_00[0x64]; HeightFn* height; };
static_assert(offsetof(PlacementWheel, centerHeight) == 0x48);
static_assert(offsetof(PlacementWheel, support) == 0x78);
static_assert(offsetof(PlacementWheel, tag) == 0xc4);
template<class T> T& TableOf(void* object) {
    return **reinterpret_cast<T* volatile*>(object);
}
float GroundHeight() {
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedFloatZero));
}
PlacementWheel& WheelAt(SuspensionTraffic* self, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(self) + 0xfcu + index * 4u;
    return **reinterpret_cast<PlacementWheel* volatile*>(address);
}
}  // namespace

void SuspensionTraffic::PlaceSupportWheel(TrafficPlacementContext& context, unsigned index) {
    auto& wheel = WheelAt(this, index);
    const unsigned tag = wheel.tag;
    if (InitPosition_671730(&wheel, context.body, tag) == 0) return;
    void* const part = &field_4c;
    long double height = TableOf<HeightTable>(part).height(part, index);
    height += wheel.centerHeight;
    // Native68FC69 replaces only an ordered negative height. Its NaN stays
    // wide for the later count, while the published support becomes ground.
    long double publication;
    if (height < GroundHeight()) {
        height = GroundHeight();
        asm volatile("" : "+t"(height) :: "memory");
        publication = GroundHeight();
    } else {
        publication = height;
        if (!(height > GroundHeight())) publication = GroundHeight();
    }
    asm volatile("fsts %0" : "=m"(wheel.support), "+t"(publication) :: "memory");
    if (height > GroundHeight()) ++context.supported;
}

void SuspensionTraffic::PlaceWheelSupports() {
    TrafficPlacementContext context;
    void* const holder = owner;
    context.body = TableOf<OwnerTable>(holder).body(holder);
    void* const part = &field_4c;
    for (unsigned index = 0; index < TableOf<CountTable>(part).count(part); ++index) {
        PlaceSupportWheel(context, index);
    }
    supportedWheelCount = context.supported;
}

void NFS_THISCALL SuspensionTraffic::PlaceWheelSupportsEntry(void* self) {
    static_cast<SuspensionTraffic*>(self)->PlaceWheelSupports();
}
long double NFS_THISCALL SuspensionTraffic::ReadAngleTurns(void*, unsigned) {
    // Keep the original single-precision load/multiply and wide ST0 result.
    asm volatile("flds %c[angle](%%ecx)\n\tfmuls " NFS_ASM_AT(sharedTurnsPerDegree, +0x0, 0x0089095c) "\n\tret $4"
        :: [angle] "i"(offsetof(SuspensionTraffic, field_f0) -
                       offsetof(SuspensionTraffic, suspensionTable)) : "memory");
}

long double NFS_THISCALL SuspensionTraffic::ReadConfiguredAngleTurns(void*) {
    asm volatile("flds %c[angle](%%ecx)\n\tfmuls " NFS_ASM_AT(sharedTurnsPerDegree, +0x0, 0x0089095c) "\n\tret"
        :: [angle] "i"(offsetof(SuspensionTraffic, field_f8) -
                       offsetof(SuspensionTraffic, suspensionTable)) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0068fbf0, nfs::car::SuspensionTraffic::PlaceWheelSupportsEntry);
NFS_DIAGNOSTIC_CODE(0x0068fbf0, nfs::car::SuspensionTraffic::PlaceWheelSupportsEntry);
NFS_BIND_CODE(0x006ab250, nfs::car::SuspensionTraffic::ReadAngleTurns);
NFS_DIAGNOSTIC_CODE(0x006ab250, nfs::car::SuspensionTraffic::ReadAngleTurns);
NFS_BIND_CODE(0x006ab260, nfs::car::SuspensionTraffic::ReadConfiguredAngleTurns);
NFS_DIAGNOSTIC_CODE(0x006ab260, nfs::car::SuspensionTraffic::ReadConfiguredAngleTurns);
