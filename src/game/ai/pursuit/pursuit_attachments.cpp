#include "game/ai/ai_asset_names.h"
#include "game/frontend/race/pursuit_data.h"
#include "game/sim/interface_index_storage.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/hash.h"
#include "game/ai/legacy/groundsupportrequest.h"
#include "game/ai/pursuit/aipursuit.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/targets/target.h"
#include "game/race/infractions/infraction_tracker.h"
#include "game/sim/interface_registry.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
// Borrowed prefixes for the interfaces used by the two attachment callbacks.
// These are slot contracts, not allocation-size or C++ virtual-class claims.
using Query = void* NFS_THISCALL(void*);
using Name = const char* NFS_THISCALL(void*);
using Flag = unsigned char NFS_THISCALL(void*);
using Take = void NFS_THISCALL(void*, void*);
using Accept = unsigned char NFS_THISCALL(void*, void*);
using Plain = void NFS_THISCALL(void*);
using Speed = long double NFS_THISCALL(void*);
using SetSpeed = void NFS_THISCALL(void*, unsigned bits);
using SetTarget = void NFS_THISCALL(void*, void*, unsigned);
using RawWord = unsigned __attribute__((may_alias));

constexpr char kTotalCopsInPursuitMetric[] = "total_cops_in_pursuit";

struct PursuitRosterTable {
    void* unknown00[2];
    Query* state;
    void* unknown0c[16];
    Accept* accepts;
    void* unknown50[15];
    Flag* playerPursuit;
    void* unknown90[3];
    Take* releaseVehicle;
    void* unknowna0[17];
    Take* attachVehicle;
    void* unknowne8[22];
    Query* seat;
};
struct __attribute__((may_alias)) PursuitRoster {
    PursuitRosterTable* volatile table;
};
struct __attribute__((may_alias)) RegistryOwner {
    unsigned unknown00;
    sim::InterfaceRegistry* volatile registry;
};
struct VehicleTable {
    void* unknown00;
    Query* owner;
    void* unknown08[15];
    Query* attributes;
    void* unknown48;
    Name* name;
    void* unknown50[11];
    Flag* released;
    void* unknown80[11];
    Query* body;
};
struct __attribute__((may_alias)) Vehicle {
    VehicleTable* volatile table;
    sim::InterfaceRegistry* volatile registry;
};
struct SpeedControlTable {
    void* unknown00;
    Speed* speed;
    SetSpeed* setSpeed;
    void* unknown0c[15];
    Plain* activate;
};
struct __attribute__((may_alias)) SpeedControl {
    SpeedControlTable* volatile table;
};
struct MindTable {
    void* unknown00[6];
    SetTarget* setTarget;
    void* unknown1c;
    Plain* release;
    void* unknown24;
    Plain* participate;
    void* unknown2c[24];
    Flag* withdrawn;
};
struct __attribute__((may_alias)) Mind {
    MindTable* volatile table;
    unsigned unknown04;
    void* volatile settings;
};
struct __attribute__((may_alias)) PursuitState {
    unsigned char unknown00[0x1c];
    RegistryOwner* volatile tracked;
    unsigned char unknown20[0xc];
    volatile unsigned char handover;
};
struct __attribute__((may_alias)) Seat {
    unsigned char unknown00[8];
    unsigned char* volatile settings;
};
struct ChiefTable {
    void* unknown00;
    Query* owner;
};
struct __attribute__((may_alias)) Chief {
    ChiefTable* volatile table;
};
struct __attribute__((may_alias)) RawAttributes {
    volatile unsigned key;
};
static_assert(offsetof(PursuitRosterTable, state) == 8);
static_assert(offsetof(PursuitRosterTable, accepts) == 0x4c);
static_assert(offsetof(PursuitRosterTable, playerPursuit) == 0x8c);
static_assert(offsetof(PursuitRosterTable, releaseVehicle) == 0x9c);
static_assert(offsetof(PursuitRosterTable, attachVehicle) == 0xe4);
static_assert(offsetof(PursuitRosterTable, seat) == 0x140);
static_assert(offsetof(RegistryOwner, registry) == 4);
static_assert(offsetof(VehicleTable, owner) == 4);
static_assert(offsetof(VehicleTable, attributes) == 0x44);
static_assert(offsetof(VehicleTable, name) == 0x4c);
static_assert(offsetof(VehicleTable, released) == 0x7c);
static_assert(offsetof(VehicleTable, body) == 0xac);
static_assert(offsetof(Vehicle, registry) == 4);
static_assert(offsetof(SpeedControlTable, speed) == 4);
static_assert(offsetof(SpeedControlTable, setSpeed) == 8);
static_assert(offsetof(SpeedControlTable, activate) == 0x48);
static_assert(offsetof(MindTable, setTarget) == 0x18);
static_assert(offsetof(MindTable, release) == 0x20);
static_assert(offsetof(MindTable, participate) == 0x28);
static_assert(offsetof(MindTable, withdrawn) == 0x8c);
static_assert(offsetof(Mind, settings) == 8);
static_assert(offsetof(PursuitState, tracked) == 0x1c);
static_assert(offsetof(PursuitState, handover) == 0x2c);
static_assert(offsetof(Seat, settings) == 8);
static_assert(offsetof(ChiefTable, owner) == 4);

PursuitRoster* Roster(AIPursuit* pursuit) {
    return reinterpret_cast<PursuitRoster*>(&pursuit->field_48);
}

template<class T> T volatile& Word(void* object, unsigned offset) {
    return *reinterpret_cast<T volatile*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> T volatile& Global(unsigned address) {
    return *reinterpret_cast<T volatile*>(address);
}
unsigned HashName(const char* name) {
    // The physical 5cc240 hash is distinct from HashString at 4519d0.
    return ::nfs::HashString_5cc240(name);
}
Vehicle* FindVehicle(void* object) {
    return static_cast<Vehicle*>(static_cast<RegistryOwner*>(object)->registry->Find(CodeAddress(0x004040e0u)));
}
void* VehicleList(AIPursuit* pursuit) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(pursuit) + 0x5c);
}
void** VehicleEnd(void** first, unsigned count) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(first) + count * 4u);
}

// The speed result is stored to the actual incoming cell without popping it,
// then compared at x87 width. A C++ float temporary would change that compare.
__attribute__((noinline)) void StoreAttachmentSpeed(
    SpeedControl* control, volatile RawWord* actualWord, const volatile float* limit) {
    asm volatile(
        "movl (%%esi),%%eax\n\tmovl %%esi,%%ecx\n\tcall *4(%%eax)\n\t"
        "fsts (%%edi)\n\tfcomps (%%ebx)\n\tfnstsw %%ax\n\t"
        "testb $5,%%ah\n\tjp 1f\n\tmovl (%%ebx),%%eax\n\t"
        "movl %%eax,(%%edi)\n\t1:"
        :: "S"(control), "D"(actualWord), "b"(limit)
        : "eax", "ecx", "edx", "cc", "memory", "st");
}

// Native 42b66c pushes this owner word before the no-argument target slot.
// Acquire consumes that same word; retain its physical cell rather than copy it.
__attribute__((naked)) void NFS_THISCALL TransferTarget(void*, void*) {
    asm volatile("pushl %esi\n\tmovl 8(%esp),%esi\n\t"
                 "movl (%ecx),%edx\n\tpushl %esi\n\tcall *100(%edx)\n\t"
                 "movl %eax,%ecx\n\tcall " NFS_ASM_CODE(4339808) "\n\t"
                 "popl %esi\n\tret $4");
}
}  // namespace

void AIPursuit::RefreshVehicleCounts() {
    TrackVehicleCounts();
}

void AIPursuit::Attach(void* attachment) {
    void* volatile argument = attachment;
    AttachArgument(argument);
}

void AIPursuit::AttachArgument(void* volatile& attachment) {
    void* const incoming = attachment;
    Vehicle* const vehicle = FindVehicle(incoming);
    attachment = vehicle;
    if (vehicle != nullptr) {
        auto* const speedControl = static_cast<SpeedControl*>(vehicle->registry->Find(CodeAddress(0x004037e0u)));
        if (speedControl != nullptr) {
            AttachTargetVehicle(vehicle, speedControl, attachment);
            RefreshVehicleCounts();
            return;
        }
        void* const mind = vehicle->registry->Find(CodeAddress(0x004038e0u));
        if (mind != nullptr) AttachGroundVehicle(vehicle, mind, attachment);
    }
    RefreshVehicleCounts();
}

void AIPursuit::AttachTargetVehicle(void* object, void* speedObject,
                                    void* volatile& attachment) {
    auto* const vehicle = static_cast<Vehicle*>(object);
    auto* const speedControl = static_cast<SpeedControl*>(speedObject);
    void* const owner = vehicle->table->owner(vehicle);
    static_cast<AITarget*>(target)->AcquireVehicle(owner);
    auto* const currentTarget = static_cast<AITarget*>(target);
    targetPositionX = currentTarget->position.words[0];
    targetPositionY = currentTarget->position.words[1];
    const unsigned z = currentTarget->position.words[2];
    auto* const roster = Roster(this);
    auto* const table = roster->table;
    targetPositionZ = z;
    if (table->playerPursuit(roster) != 0) {
        CodeAt<void(void*)>(0x00471bf0)(vehicle);
        CodeAt<Plain>(0x0056a540)(&::nfs::frontend::CurrentPursuitData());
        race::InfractionTracker::Current()->Clear();
        CodeAt<Plain>(0x005edd10)(static_cast<void*>(::nfs::attrib::GameplayManager::Current()));
    }
    auto* const actualWord = reinterpret_cast<volatile RawWord*>(&attachment);
    StoreAttachmentSpeed(speedControl, actualWord, &field_e4);
    const unsigned speedBits = *actualWord;
    speedControl->table->setSpeed(speedControl, speedBits);
    speedControl->table->activate(speedControl);
}

void AIPursuit::SetAttachmentDelay(void* object) {
    auto* const seat = static_cast<Seat*>(object);
    if (seat == nullptr) {
        attachmentSettings[0] = 0;
    } else if (static_cast<int>(attachedVehicleCount) < 3 && Word<int>(this, 0x260) != 2) {
        using FirstValue = const volatile RawWord* NFS_THISCALL(void*);
        const auto* const value = CodeAt<FirstValue>(0x00403370)(seat);
        attachmentSettings[0] = *value;
    } else {
        attachmentSettings[0] = Word<RawWord>(seat->settings, 0x80);
        if (alternatingDelayThreshold > 2) {
            if (alternateAttachmentDelay != 0) {
                attachmentSettings[0] = 0x3e4ccccd;
                alternateAttachmentDelay = 0;
            } else {
                alternateAttachmentDelay = 1;
            }
        }
    }
}

void AIPursuit::AttachGroundVehicle(void* object, void* mindObject,
                                    void* volatile& attachment) {
    auto* const vehicle = static_cast<Vehicle*>(object);
    auto* const mind = static_cast<Mind*>(mindObject);
    using Append = void NFS_THISCALL(void*, void* volatile*);
    CodeAt<Append>(0x0041ae50)(VehicleList(this), &attachment);
    auto* const roster = Roster(this);
    auto* const seat = static_cast<Seat*>(roster->table->seat(roster));
    SetAttachmentDelay(seat);

    // The third hash replaces the original incoming word before later callbacks.
    attachedVehicleCount = attachedVehicleCount + 1u;
    const unsigned cross = HashName(reinterpret_cast<const char*>(NFS_AT(copCrossName, 0)));
    const unsigned type1 = HashName(reinterpret_cast<const char*>(NFS_AT(copSuvName, 0)));
    const unsigned type2 = HashName(reinterpret_cast<const char*>(NFS_AT(copSuvLightName, 0)));
    *reinterpret_cast<volatile RawWord*>(&attachment) = type2;
    const unsigned type3 = HashName(reinterpret_cast<const char*>(NFS_AT(copSportHenchName, 0)));
    const unsigned name = HashName(vehicle->table->name(vehicle));
    if (name == type1 || name == *reinterpret_cast<volatile RawWord*>(&attachment) ||
        name == cross || name == type3) {
        specialVehicleCount = specialVehicleCount + 1u;
        if (name == cross) crossVehicleState = 1;
    } else {
        auto* const attributes = static_cast<RawAttributes*>(vehicle->table->attributes(vehicle));
        const unsigned key = attributes->key;
        if (key == static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind())) {
            localVehicleCount = localVehicleCount + 1u;
            firstVehiclePending = 0;
        } else {
            otherVehicleCount = otherVehicleCount + 1u;
        }
    }

    const int count = static_cast<int>(attachedVehicleCount);
    unsigned countBits;
    void* manager;
    // Keep FILD before the manager read and its FST32 after it, as at 424036.
    asm volatile("fildl %2\n\tmovl %[managerSlot],%0\n\tfstps %1"
                 : "=r"(manager), "=m"(countBits) : "m"(count), [managerSlot] "m"(::nfs::attrib::detail::currentGameplayManager) : "memory", "st");
    using Publish = void NFS_THISCALL(void*, const char*, unsigned);
    CodeAt<Publish>(0x005eda20)(manager, kTotalCopsInPursuitMetric, countBits);

    using QueryTarget = unsigned char NFS_THISCALL(void*, void* volatile*);
    if (CodeAt<QueryTarget>(0x0040e200)(target, &attachment) != 0 && attachmentLimit == 0) {
        auto* const speedControl = static_cast<SpeedControl*>(attachment);
        (void)speedControl->table->speed(speedControl);
        if (seat != nullptr) attachmentLimit = Word<RawWord>(seat->settings, 0x88);
    }
    void* const currentTarget = target;
    mind->table->setTarget(mind, currentTarget, 0);
    if (roster->table->accepts(roster, vehicle) != 0) {
        mind->table->participate(mind);
        participatingVehicleCount = participatingVehicleCount + 1u;
    }
    roster->table->attachVehicle(roster, vehicle);
}

bool AIPursuit::MatchesHandoverTarget(void* attachment) {
    auto* const roster = Roster(this);
    auto* const state = static_cast<PursuitState*>(roster->table->state(roster));
    if (state->handover == 0) return false;
    auto* const again = static_cast<PursuitState*>(roster->table->state(roster));
    RegistryOwner* const tracked = again->tracked;
    if (tracked == nullptr) return attachment == nullptr;
    if (attachment == nullptr) return false;
    sim::InterfaceRegistry* const trackedRegistry = tracked->registry;
    // Native42b5b5: read the tracked registry before the incoming registry.
    asm volatile("" ::: "memory");
    return trackedRegistry == static_cast<RegistryOwner*>(attachment)->registry;
}

void AIPursuit::TransferVehicleTargets() {
    void* chief = nullptr;
    if (Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        void** const chiefSlot = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        chief = *reinterpret_cast<void* volatile*>(chiefSlot);
    }
    // The native zero path still dereferences the resulting null chief.
    chief = Opaque(chief);
    auto* const chiefObject = static_cast<Chief*>(chief);
    void* const carrier = chiefObject->table->owner(chiefObject);
    void** item = vehicles;
    const unsigned initialCount = vehicleCount;
    if (item != VehicleEnd(item, initialCount)) {
        unsigned count;
        void** first;
        do {
            auto* const vehicle = static_cast<Vehicle*>(*reinterpret_cast<void* volatile*>(item));
            void* const body = vehicle->table->body(vehicle);
            TransferTarget(body, carrier);
            count = vehicleCount;
            first = vehicles;
            item = reinterpret_cast<void**>(reinterpret_cast<unsigned>(item) + 4u);
        } while (item != VehicleEnd(first, count));
    }
    static_cast<AITarget*>(target)->Clear();
}

void AIPursuit::Detach(void* attachment) {
    void* volatile argument = attachment;
    DetachArgument(argument);
}

void AIPursuit::DetachArgument(void* volatile& attachment) {
    void* const incoming = attachment;
    void* const pending = pendingAttachment;
    bool same = incoming == nullptr && pending == nullptr;
    if (incoming != nullptr && pending != nullptr) {
        auto* const pendingRegistry = static_cast<RegistryOwner*>(pending)->registry;
        // Native42b566: read the pending registry before the incoming registry.
        asm volatile("" ::: "memory");
        auto* const incomingRegistry = static_cast<RegistryOwner*>(incoming)->registry;
        same = incomingRegistry == pendingRegistry;
    }
    if (same) {
        pendingAttachment = nullptr;
    } else if (MatchesHandoverTarget(incoming)) {
        TransferVehicleTargets();
    } else {
        auto* const vehicle = FindVehicle(Opaque(incoming));
        if (vehicle != nullptr) RemoveGroundVehicle(vehicle, attachment);
    }
    RefreshVehicleCounts();
}

void AIPursuit::RemoveGroundVehicle(void* object, void* volatile& attachment) {
    auto* const vehicle = static_cast<Vehicle*>(object);
    auto* const roster = Roster(this);
    const unsigned cross = HashName(reinterpret_cast<const char*>(NFS_AT(copCrossName, 0)));
    const unsigned nameKey = HashName(vehicle->table->name(vehicle));
    auto* const releasedTable = vehicle->table;
    // 42b616 publishes the result in the LOW BYTE of the original E+4 cell.
    // Both branches reread it only after the corresponding callbacks.
    auto& namedCross = *reinterpret_cast<volatile unsigned char*>(&attachment);
    namedCross = nameKey == cross;
    if (releasedTable->released(vehicle) != 0) {
        roster->table->releaseVehicle(roster, vehicle);
        if (namedCross) crossVehicleState = 2;
    } else if (namedCross) {
        crossVehicleState = 0;
    }
    if (vehicle->registry->Find(CodeAddress(0x00404060u)) != nullptr) {
        auto* const seat = static_cast<Seat*>(roster->table->seat(roster));
        if (seat != nullptr) attachmentSettings[1] = Word<RawWord>(seat->settings, 0x74);
    }

    void** found = vehicles;
    const unsigned count = vehicleCount;
    void** const stop = VehicleEnd(found, count);
    while (found != stop && *reinterpret_cast<void* volatile*>(found) != vehicle) {
        found = reinterpret_cast<void**>(reinterpret_cast<unsigned>(found) + 4u);
    }
    const unsigned freshCount = vehicleCount;
    void** const freshFirst = vehicles;
    if (found == VehicleEnd(freshFirst, freshCount)) return;
    const bool counted = roster->table->accepts(roster, vehicle) != 0;
    if (counted) {
        const unsigned remaining = participatingVehicleCount - 1u;
        participatingVehicleCount = remaining;
        if (remaining == 0) reinterpret_cast<GroundSupportRequest*>(&field_1dc)->Reset();
    }
    using Erase = void NFS_THISCALL(void*, void**, void**);
    CodeAt<Erase>(0x0041b7b0)(VehicleList(this), found,
        reinterpret_cast<void**>(reinterpret_cast<unsigned>(found) + 4u));
    auto* const mind = static_cast<Mind*>(vehicle->registry->Find(CodeAddress(0x004038e0u)));
    if (mind != nullptr) {
        if (mind->table->withdrawn(mind) != 0 && !counted &&
            *reinterpret_cast<volatile unsigned char*>(&field_f0) != 0) {
            withdrawnVehicleCount = withdrawnVehicleCount + 1u;
        }
        mind->table->release(mind);
    }
    const unsigned name = HashName(vehicle->table->name(vehicle));
    auto* pair = contingent.first;
    while (*reinterpret_cast<volatile unsigned*>(&pair->key) != name) ++pair;
    auto& weight = *reinterpret_cast<volatile unsigned*>(&pair->weight);
    weight = weight - 1u;
}
}  // namespace nfs::ai
