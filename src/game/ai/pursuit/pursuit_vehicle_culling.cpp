#include "game/ai/ai_asset_names.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
namespace stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
}

namespace nfs::ai {
namespace {
// Borrowed address points, not complete allocations of these interfaces.
struct Vector3 { float x, y, z; };
using ReadWord = const unsigned* NFS_THISCALL(void*);
using ReadPosition = const Vector3* NFS_THISCALL(void*);
using ReadName = const char* NFS_THISCALL(void*);
using TestVehicle = unsigned char NFS_THISCALL(void*);
using ReadSpeed = long double NFS_THISCALL(void*);
using Dismiss = void NFS_THISCALL(void*);
using FindInterface = void* NFS_THISCALL(void*, unsigned);
struct VehicleTable {
    void* unknown00[3];
    ReadPosition* position;
    void* unknown10[13];
    ReadWord* key;
    void* unknown48;
    ReadName* name;
    void* unknown50[11];
    TestVehicle* excluded;
};
struct PursuitTable {
    void* unknown00[3];
    Dismiss* dismiss;
    void* unknown10[25];
    ReadSpeed* speed;
    void* unknown78[2];
    ReadWord* protectedState;
};
struct TargetTable { void* unknown00[48]; ReadWord* goal; };
struct __attribute__((may_alias)) Vehicle {
    VehicleTable* volatile table;
    void* volatile registry;
};
struct __attribute__((may_alias)) PursuitFace { PursuitTable* volatile table; };
struct __attribute__((may_alias)) TargetFace { TargetTable* volatile table; };
struct __attribute__((may_alias)) Word { unsigned bits; };
static_assert(offsetof(VehicleTable, position) == 0x0c);
static_assert(offsetof(VehicleTable, key) == 0x44);
static_assert(offsetof(VehicleTable, name) == 0x4c);
static_assert(offsetof(VehicleTable, excluded) == 0x7c);
static_assert(offsetof(PursuitTable, dismiss) == 0x0c);
static_assert(offsetof(PursuitTable, speed) == 0x74);
static_assert(offsetof(PursuitTable, protectedState) == 0x80);
static_assert(offsetof(TargetTable, goal) == 0xc0);
static_assert(offsetof(Vehicle, registry) == 4);

template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
PursuitFace* FindPursuit(void* vehicle) {
    void* const registry = static_cast<Vehicle*>(vehicle)->registry;
    return static_cast<PursuitFace*>(Named<FindInterface>(&stl::SortedFindValue8)(
        registry, CodeAddress(0x004038e0u)));
}

// FCOMP, not FUCOM: the native ordered <= test rejects unordered values.
__attribute__((always_inline)) inline bool IsResting(long double speed) {
    unsigned short status;
    const volatile float& zero = NFS_OBJ(sharedFloatZero);
    asm volatile("fcomps %[zero]\n\tfnstsw %%ax"
        : "=&a"(status) : "t"(speed), [zero] "m"(zero) : "st", "cc", "memory");
    const unsigned relation = status & 0x4100u;
    return relation == 0x0100u || relation == 0x4000u;
}

// Ranking keeps the root wide across both non-popping comparisons.
__attribute__((always_inline)) inline bool IsFarther(
    long double distance, const volatile float& boundary) {
    unsigned short status;
    asm volatile("fcoms %[boundary]\n\tfnstsw %%ax"
        : "=&a"(status) : "t"(distance), [boundary] "m"(boundary) : "cc", "memory");
    return (status & 0x4100u) == 0;
}
}  // namespace

struct AIPursuit::VehicleCullArguments {
    volatile unsigned name;
    volatile int limit;
};
struct AIPursuit::VehicleCull {
    unsigned idle = 0;
    unsigned fleeing = 0;
    void* farthest = nullptr;
    void* second = nullptr;
    volatile float farthestDistance = 0.0f;
    volatile float secondDistance = 0.0f;
    unsigned fleeGoal;
};

long double AIPursuit::MeasureCullVehicle(void* value) {
    // Hold the target position address before the vehicle position callback.
    const unsigned originAddress = reinterpret_cast<unsigned>(target) + 0x10u;
    const auto* const origin = reinterpret_cast<const volatile Vector3*>(originAddress);
    auto* const vehicle = static_cast<Vehicle*>(value);
    const volatile Vector3* const position = vehicle->table->position(vehicle);
    const long double dx = static_cast<long double>(position->x) - origin->x;
    const long double dy = static_cast<long double>(position->y) - origin->y;
    const long double dz = static_cast<long double>(position->z) - origin->z;
    // This is the single native DWORD rounding before the root call.
    volatile float squared = static_cast<float>(dz * dz + dx * dx + dy * dy);
    return Named<math::SquareRootRawFn>(&math::SquareRootRaw)(squared);
}

void AIPursuit::ConsiderCullVehicle(VehicleCull& cull, void* value,
                                   const volatile VehicleCullArguments& arguments) {
    auto* const vehicle = static_cast<Vehicle*>(value);
    const unsigned key = *vehicle->table->key(vehicle);
    if (key == static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind())) return;
    PursuitFace* pursuit = FindPursuit(vehicle);
    if (pursuit != nullptr && *pursuit->table->protectedState(pursuit) != 0) return;
    if (vehicle->table->excluded(vehicle) != 0) return;
    void* const registry = vehicle->registry;
    auto* const mind = static_cast<TargetFace*>(Named<FindInterface>(
        &stl::SortedFindValue8)(registry, CodeAddress(0x00403700u)));
    if (mind != nullptr && *mind->table->goal(mind) == cull.fleeGoal) {
        cull.fleeing += 1u;
        return;
    }
    // The original requires this interface here even when the earlier query
    // returned null. Do not introduce a new null gate or optimizer assumption.
    pursuit = Opaque(pursuit);
    const bool resting = IsResting(pursuit->table->speed(pursuit));
    if (resting) cull.idle += 1u;
    const char* const text = vehicle->table->name(vehicle);
    const unsigned name = Named<unsigned(const char*)>(&HashString)(text);
    if (name != arguments.name) return;  // Original S4 is borrowed, read after hash.
    long double distance = MeasureCullVehicle(vehicle);
    if (!resting) distance += NFS_OBJ(rdata_00891184, .field_00);
    if (IsFarther(distance, cull.farthestDistance) || cull.farthest == nullptr) {
        const unsigned previousDistance =
            reinterpret_cast<const volatile Word*>(&cull.farthestDistance)->bits;
        cull.farthestDistance = static_cast<float>(distance);
        reinterpret_cast<volatile Word*>(&cull.secondDistance)->bits = previousDistance;
        cull.second = cull.farthest;
        cull.farthest = vehicle;
    } else if (IsFarther(distance, cull.secondDistance)) {
        cull.secondDistance = static_cast<float>(distance);
        cull.second = vehicle;
    }
}

void AIPursuit::ReleaseCullVehicles(VehicleCull& cull, int heldLimit) {
    if (cull.farthest != nullptr) {
        PursuitFace* const pursuit = FindPursuit(cull.farthest);
        if (pursuit != nullptr && heldLimit > static_cast<int>(cull.fleeing)) {
            bool release = true;
            if (IsResting(pursuit->table->speed(pursuit))) {
                if (static_cast<int>(cull.idle) > 2) cull.idle -= 1u;
                else release = false;
            }
            if (release) pursuit->table->dismiss(pursuit);
        }
    }
    if (cull.second != nullptr) {
        PursuitFace* const pursuit = FindPursuit(cull.second);
        if (pursuit != nullptr && heldLimit > static_cast<int>(cull.fleeing + 1u)) {
            if (!IsResting(pursuit->table->speed(pursuit)) ||
                static_cast<int>(cull.idle) > 2)
                pursuit->table->dismiss(pursuit);
        }
    }
}

void AIPursuit::CullVehiclesArgument(const volatile VehicleCullArguments& arguments) {
    VehicleCull cull;
    cull.fleeGoal = Named<unsigned(const char*)>(&HashString)(
        reinterpret_cast<const char*>(NFS_AT(fleePursuitGoalName)));
    const unsigned count = vehicleCount;
    unsigned cursor = reinterpret_cast<unsigned>(vehicles);
    if (cursor == cursor + count * 4u) return;
    do {
        void* const vehicle = *reinterpret_cast<void* volatile*>(cursor);
        ConsiderCullVehicle(cull, vehicle, arguments);
        // Callbacks may replace the collection. Re-read count, then base.
        const unsigned freshCount = vehicleCount;
        const unsigned freshBase = reinterpret_cast<unsigned>(vehicles);
        cursor += 4u;
        if (cursor == freshBase + freshCount * 4u) break;
    } while (true);
    const int heldLimit = arguments.limit;
    ReleaseCullVehicles(cull, heldLimit);
}

void AIPursuit::CullVehicles(unsigned name, int limit) {
    VehicleCullArguments arguments{name, limit};
    CullVehiclesArgument(arguments);
}

__attribute__((force_align_arg_pointer, noipa))
void AIPursuit::RunVehicleCull(AIPursuit* owner,
                              const volatile VehicleCullArguments* arguments) {
    owner->CullVehiclesArgument(*arguments);
}

__attribute__((naked, noipa))
void NFS_THISCALL AIPursuit::CullVehiclesEntry(AIPursuit*, unsigned, int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $8\n\t"
        : : [run] "i"(&AIPursuit::RunVehicleCull));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00419240, nfs::ai::AIPursuit::CullVehiclesEntry);
NFS_DIAGNOSTIC_CODE(0x00419240, nfs::ai::AIPursuit::CullVehiclesEntry);
