#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/physics/vehicle_grip_query.h"
#include "game/ai/racing/potential_numeric_leaves.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/location.h"
#include "game/attrib/collections/collection_handle.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
struct Bind_407490;
struct Bind_407510;
struct Attrib_Gen_rigidbodyspecs_rigidbodyspecs;
template<class T> CollectionHandle* NFS_THISCALL HandleBind(
    CollectionHandle*, void*, unsigned, void*);
}
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::math {
template <unsigned Pointer, unsigned Offset, auto Scale>
float ScaleByIndirectField(void*, float);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
using ReadAttributes = const attrib::CollectionHandle* NFS_THISCALL(void*);
using ReadPartLoad = float NFS_THISCALL(void*);

struct __attribute__((may_alias)) GripVehicleTable {
    void* unknown00[18];
    ReadAttributes* volatile attributes;
};
struct __attribute__((may_alias)) GripVehicle {
    GripVehicleTable* volatile table;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) GripPartTable {
    void* unknown00[29];
    ReadPartLoad* volatile load;
};
struct __attribute__((may_alias)) GripPart { GripPartTable* volatile table; };
struct __attribute__((may_alias)) TireGripRecord {
    unsigned char unknown00[0x38];
    volatile float first;
    volatile float second;
};
struct __attribute__((may_alias)) BodyGripRecord {
    unsigned char unknown00[0xf0];
    volatile Word scale;
};
static_assert(offsetof(GripVehicleTable, attributes) == 0x48);
static_assert(offsetof(GripVehicle, interfaces) == 4);
static_assert(offsetof(GripPartTable, load) == 0x74);
static_assert(offsetof(TireGripRecord, first) == 0x38);
static_assert(offsetof(TireGripRecord, second) == 0x3c);
static_assert(offsetof(BodyGripRecord, scale) == 0xf0);

const volatile float& Value(const volatile unsigned& word) {
    return *reinterpret_cast<const volatile Float*>(&word);
}
inline __attribute__((always_inline)) void Ordered(long double& value) {
    asm volatile("" : "+t"(value) : : "memory");
}
inline __attribute__((always_inline)) void Round(volatile float& home,
                                                long double value) {
    asm volatile("fstps %0" : "=m"(home) : "t"(value) : "st", "memory");
}

void* Reference(attrib::CollectionHandle& vehicle, unsigned key) {
    void* const reference = attrib::GetValuePtr(&vehicle, key, 0);
    return reference != nullptr ? reference : attrib::DefaultValuePtr(12);
}

struct GripMeasurement {
    VehicleGripResult* result;
    volatile unsigned* vehicleScale;
    attrib::CollectionHandle vehicle;
    attrib::CollectionHandle chassis;
    attrib::CollectionHandle tires;
    attrib::CollectionHandle body;
    int state;
    unsigned providerEDX;

    static void Sample(void*);
    static void ReleaseNext(void*);
    static void Unwind(void*);
};

// Preserve the physical incidental EDX on the no-part exit, rather than
// inventing an unsigned return type for the existing map provider.
void* FindPart(void* map, unsigned& providerEDX) {
    void* part;
    asm volatile("pushl %[key]; call %P[find]; movl %%edx,%[reply]"
        : "=&a"(part), "+&c"(map), [reply] "=m"(providerEDX)
        : [key] "r"(CodeAddress<unsigned>(0x00403700u)),
          [find] "i"(&stl::SortedFindValue8)
        : "edx", "cc", "memory");
    return part;
}

// 413FF8..414009: the part's physical ST0 is rounded directly into the
// pending float argument. The scaler's physical ST0 stays wide for division.
long double ScalePart(attrib::CollectionHandle* chassis, float value) {
    return ai::PotentialScaledPartLoad(reinterpret_cast<const void*>(chassis->base), value);
}
long double ScaledPartLoad(GripPart* part, attrib::CollectionHandle& chassis) {
    ReadPartLoad* const read = part->table->load;
    long double scaled;
    asm volatile("call *%[read]; pushl %%ecx; fstps (%%esp); "
                 "pushl %[chassis]; call %P[scale]; addl $8,%%esp"
        : "=t"(scaled), "+&c"(part)
        : [read] "r"(read), [chassis] "r"(&chassis),
          [scale] "i"(&ScalePart)
        : "eax", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return scaled;
}

// Only the final normal release supplies the native incidental EDX. The
// handler/unwind map uses the same HandleRelease entry for all four handles.
void ReleaseLast(attrib::CollectionHandle& handle, unsigned& providerEDX) {
    auto* pointer = &handle;
    asm volatile("call %P[release]; movl %%edx,%[reply]"
        : "+&c"(pointer), [reply] "=m"(providerEDX)
        : [release] "i"(&attrib::HandleRelease)
        : "eax", "edx", "cc", "memory");
}

void GripMeasurement::ReleaseNext(void* payload) {
    auto& sample = *static_cast<GripMeasurement*>(payload);
    const int active = sample.state;
    sample.state = active - 1;
    switch (active) {
    case 3: sample.body.Release(); break;
    case 2: sample.tires.Release(); break;
    case 1: sample.chassis.Release(); break;
    case 0: sample.vehicle.Release(); break;
    }
}

void GripMeasurement::Unwind(void* payload) {
    auto& sample = *static_cast<GripMeasurement*>(payload);
    while (sample.state >= 0) {
        // Native map3->2->1->0->-1 also protects the remaining handles if
        // one release itself throws. Disarm each current handle first.
        platform::RunWithRuntimeCleanup(ReleaseNext, Unwind, payload);
    }
}

void GripMeasurement::Sample(void* payload) {
    auto& sample = *static_cast<GripMeasurement*>(payload);
    auto* const subject = reinterpret_cast<GripVehicle*>(*sample.vehicleScale);
    auto* const output = sample.result;
    auto* const outputWords = reinterpret_cast<volatile Word*>(output);
    outputWords[0] = 0;
    outputWords[1] = 0;
    *static_cast<volatile unsigned char*>(&output->valid) = 0;
    auto* const part = static_cast<GripPart*>(
        FindPart(subject->interfaces, sample.providerEDX));
    if (part == nullptr) return;

    ReadAttributes* const attributes = subject->table->attributes;
    attrib::CollectionHandle::CopyPhysicsVehicle(&sample.vehicle, attributes(subject));
    sample.state = 0;
    attrib::HandleBind<attrib::Bind_407490>(
        &sample.chassis, Reference(sample.vehicle, 0xafa210f0u), 0, nullptr);
    sample.state = 1;
    attrib::HandleBind<attrib::Bind_407510>(
        &sample.tires, Reference(sample.vehicle, 0xbd38d1cau), 0, nullptr);
    sample.state = 2;
    attrib::HandleBind<attrib::Attrib_Gen_rigidbodyspecs_rigidbodyspecs>(
        &sample.body, Reference(sample.vehicle, 0x7c90bb38u), 0, nullptr);

    const auto* const tires = reinterpret_cast<const TireGripRecord*>(sample.tires.base);
    long double second = tires->second;
    Ordered(second);
    const auto* const body = reinterpret_cast<const BodyGripRecord*>(sample.body.base);
    long double first = tires->first;
    Ordered(first);
    const unsigned scale = body->scale;
    volatile float roundedFirst;
    asm volatile("fsts %0" : "=m"(roundedFirst) : "t"(first) : "memory");
    sample.state = 3;
    unsigned short status;
    // Native413FDA compares/pops the first value, then overwrites actualS4,
    // then captures AX. Keep the second live at x87 width across publication.
    asm volatile("fcomp %%st(1); movl %[scale],%[home]; fnstsw %%ax"
        : "=a"(status), [home] "=m"(*sample.vehicleScale)
        : "t"(first), "u"(second), [scale] "r"(scale)
        : "st", "memory");
    if ((status & 0x0500u) == 0x0100u) second = roundedFirst;
    Ordered(second);
    const unsigned vehicleBase = *static_cast<const volatile unsigned*>(&sample.vehicle.base);
    Round(*static_cast<volatile float*>(&output->tireGrip), second);

    long double load = ScaledPartLoad(part, sample.chassis);
    load /= *reinterpret_cast<const volatile float*>(vehicleBase + 0x38u);
    Ordered(load);
    *static_cast<volatile unsigned char*>(&output->valid) = 1;
    // 414017 disarms body before the final arithmetic and its normal release.
    sample.state = 2;
    asm volatile("fchs" : "+t"(load) : : "memory");
    load += Value(*sample.vehicleScale);
    Ordered(load);
    load /= Value(*sample.vehicleScale);
    Ordered(load);
    load *= *static_cast<const volatile float*>(&output->tireGrip);
    Round(*static_cast<volatile float*>(&output->loadedGrip), load);

    sample.body.Release();
    sample.state = 1;
    sample.tires.Release();
    sample.state = 0;
    sample.chassis.Release();
    sample.state = -1;
    ReleaseLast(sample.vehicle, sample.providerEDX);
}
}  // namespace

unsigned long long VehicleGripQuery::MeasureBorrowed(void* storage,
                                                     volatile unsigned* vehicleScale) {
    GripMeasurement sample;
    sample.result = static_cast<VehicleGripResult*>(storage);
    sample.vehicleScale = vehicleScale;
    sample.state = -1;
    sample.providerEDX = 0;
    platform::RunWithRuntimeCleanup(GripMeasurement::Sample,
                                   GripMeasurement::Unwind, &sample);
    return (static_cast<unsigned long long>(sample.providerEDX) << 32) |
        reinterpret_cast<unsigned>(storage);
}

VehicleGripResult* VehicleGripQuery::Measure(void* storage, void* vehicle) {
    volatile unsigned vehicleScale = reinterpret_cast<unsigned>(vehicle);
    MeasureBorrowed(storage, &vehicleScale);
    return static_cast<VehicleGripResult*>(storage);
}

void* NFS_THISCALL VehicleGripQuery::ConstructEntry(void*, void*) {
    asm volatile("subl $4,%%esp; movl %%fs:0,%%eax; movl %%eax,(%%esp); "
                 "leal 8(%%esp),%%eax; pushl %%eax; pushl %%ecx; "
                 "call %P[body]; addl $8,%%esp; movl (%%esp),%%ecx; "
                 "addl $4,%%esp; ret $4"
        : : [body] "i"(&MeasureBorrowed) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00413ee0, nfs::car::VehicleGripQuery::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00413ee0, nfs::car::VehicleGripQuery::ConstructEntry);
