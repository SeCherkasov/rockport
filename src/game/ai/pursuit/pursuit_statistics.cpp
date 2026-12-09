#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/hash.h"
#include "game/attrib/vaults/gameplay_manager_asm.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/aipursuit.h"

#include "core/original.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/attrib/instances/default_value.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/sim/interface_registry.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Query = void* NFS_THISCALL(void*);
using Name = const char* NFS_THISCALL(void*);
using Apply = void NFS_THISCALL(void*, unsigned);
using Offer = void* NFS_THISCALL(void*, void*);
using Notify = void NFS_THISCALL(void*);

// Borrowed virtual prefixes; their size does not describe an allocation.
struct VehicleTable {
    void* unknown00;
    Query* owner;
    void* unknown08[15];
    Query* kind;
    void* unknown48;
    Name* name;
    void* unknown50[23];
    Query* destroyedRecord;
};
struct __attribute__((may_alias)) Vehicle { VehicleTable* volatile table; };
struct __attribute__((may_alias)) KindRecord { unsigned volatile kind; };
struct RecordTable { void* unknown00[37]; Query* attributes; };
struct __attribute__((may_alias)) DestroyedRecord { RecordTable* volatile table; };
struct RosterTable { void* unknown00[80]; Query* attributes; };
struct __attribute__((may_alias)) Roster { RosterTable* volatile table; };
struct __attribute__((may_alias)) RegistryOwner {
    unsigned unknown00;
    sim::InterfaceRegistry* volatile registry;
};
struct __attribute__((may_alias)) TrackedTarget {
    unsigned char unknown00[0x1c];
    RegistryOwner* volatile tracked;
};
struct MultiplierTable { void* unknown00[14]; Apply* apply; };
struct __attribute__((may_alias)) Multiplier { MultiplierTable* volatile table; };
struct ValueTable { void* unknown00[13]; Query* value; };
struct __attribute__((may_alias)) ValueOwner { ValueTable* volatile table; };
struct NotificationTable {
    void* unknown00[13];
    Notify* changed;
    void* unknown38[8];
    Offer* offer;
};
struct __attribute__((may_alias)) NotificationTarget { NotificationTable* volatile table; };
static_assert(offsetof(VehicleTable, owner) == 4);
static_assert(offsetof(VehicleTable, kind) == 0x44);
static_assert(offsetof(VehicleTable, name) == 0x4c);
static_assert(offsetof(VehicleTable, destroyedRecord) == 0xac);
static_assert(offsetof(RecordTable, attributes) == 0x94);
static_assert(offsetof(RosterTable, attributes) == 0x140);
static_assert(offsetof(RegistryOwner, registry) == 4);
static_assert(offsetof(TrackedTarget, tracked) == 0x1c);
static_assert(offsetof(MultiplierTable, apply) == 0x38);
static_assert(offsetof(ValueTable, value) == 0x34);
static_assert(offsetof(NotificationTable, changed) == 0x34);
static_assert(offsetof(NotificationTable, offer) == 0x58);

attrib::GameplayManager* CurrentManager() {
    return ::nfs::attrib::GameplayManager::Current();
}

unsigned AttributeWord(void* handle, unsigned key, int index) {
    void* value = attrib::GetValuePtr(handle, key, index);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    return *static_cast<const volatile unsigned*>(value);
}

unsigned HashVehicleName(const char* name) {
    // This distinct original hash entry has no exported C++ symbol.
    return ::nfs::HashString_5cc240(name);
}

bool PositiveResetDelay(const volatile float& value) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(value) : "memory", "st");
    return (status & 0x4100u) == 0;
}

unsigned SignedCountBits(unsigned count) {
    unsigned bits;
    asm volatile("fildl %1\n\tfstps %0" : "=m"(bits) : "m"(count) : "memory", "st");
    return bits;
}

unsigned SignedCountAndManager(unsigned count, attrib::GameplayManager*& manager) {
    unsigned bits;
    // Native419137/13c/142: convert at x87 width, reload manager, then round.
    asm volatile("fildl %2\n\tmovl %[managerSlot],%0\n\tfstps %1"
                 : "=r"(manager), "=m"(bits) : "m"(count), [managerSlot] "m"(::nfs::attrib::detail::currentGameplayManager)
                 : "memory", "st");
    return bits;
}

void** VehicleEnd(void** first, unsigned count) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(first) + count * 4u);
}
}  // namespace

void AIPursuit::TrackVehicleCounts() {
    unsigned cars = 0;
    unsigned helicopters = 0;
    const unsigned initialCount = vehicleCount;
    asm volatile("" ::: "memory");
    void** entry = vehicles;
    if (entry != VehicleEnd(entry, initialCount)) {
        unsigned count;
        void** first;
        do {
            auto* const vehicle = static_cast<Vehicle*>(*reinterpret_cast<void* volatile*>(entry));
            auto* const record = static_cast<KindRecord*>(vehicle->table->kind(vehicle));
            const unsigned kind = record->kind;
            asm volatile("" ::: "memory");
            const unsigned helicopterKind = static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind());
            if (kind == helicopterKind) ++helicopters;
            else ++cars;
            count = vehicleCount;
            asm volatile("" ::: "memory");
            first = vehicles;
            entry = reinterpret_cast<void**>(reinterpret_cast<unsigned>(entry) + 4u);
        } while (entry != VehicleEnd(first, count));
    }
    attrib::GameplayManager* manager = CurrentManager();
    if (manager == nullptr) return;
    if (statisticsEnabled == 0) return;
    manager->TrackValueEncoded(reinterpret_cast<const char*>(NFS_AT(rdata_00891150)), SignedCountBits(cars));
    const unsigned helicopterBits = SignedCountAndManager(helicopters, manager);
    manager->TrackValueEncoded(reinterpret_cast<const char*>(NFS_AT(rdata_0089113C)), helicopterBits);
}

void AIPursuit::NotifyCopDestroyed(void* source) {
    void* const volatile argument = source;
    NotifyCopDestroyedArgument(argument);
}

void AIPursuit::NotifyCopDestroyedArgument(void* const volatile& argument) {
    if (statisticsEnabled == 0) return;
    auto* const source = static_cast<Vehicle*>(argument);
    void* const record = source->table->destroyedRecord(source);
    if (record != nullptr) ApplyDestroyedVehicleScore(source, record);
    NotifyDestroyedVehicleTarget(source);
    PublishDestroyedVehicleCount();
}

void AIPursuit::ApplyDestroyedVehicleScore(void* object, void* recordObject) {
    auto* const source = static_cast<Vehicle*>(object);
    auto* const record = static_cast<DestroyedRecord*>(recordObject);
    auto* const recordTable = record->table;
    // Native418f59 reads the table before capturing the attribute index.
    asm volatile("" ::: "memory");
    const int index = damageAttributeIndex;
    void* const handle = recordTable->attributes(record);
    destructionMultiplier = AttributeWord(handle, 0xc07c8040u, index);
    destroyedVehicleNameKey = HashVehicleName(source->table->name(source));

    unsigned streak;
    if (PositiveResetDelay(destructionResetDelay)) {
        const unsigned previous = destructionStreak;
        if (__builtin_bit_cast(int, previous) < 3) destructionStreak = previous + 1u;
        streak = destructionStreak;
    } else {
        destructionResetDelayBits = 0;
        destructionStreak = 1;
        streak = 1;
    }
    const unsigned multiplier = destructionMultiplier * streak;
    auto* const roster = reinterpret_cast<Roster*>(&field_48);
    void* const settings = roster->table->attributes(roster);
    if (settings != nullptr) destructionResetDelayBits = AttributeWord(settings, 0xbef78612u, 0);
    auto* const currentTarget = static_cast<TrackedTarget*>(target);
    RegistryOwner* const owner = currentTarget->tracked;
    if (owner != nullptr) {
        auto* const consumer = static_cast<Multiplier*>(owner->registry->Find(CodeAddress(0x004037e0u)));
        if (consumer != nullptr) consumer->table->apply(consumer, multiplier);
    }
}

void AIPursuit::NotifyDestroyedVehicleTarget(void* object) {
    if (pendingAttachment == nullptr) return;
    auto* const source = static_cast<Vehicle*>(object);
    auto* const produced = static_cast<ValueOwner*>(source->table->owner(source));
    auto* const holder = static_cast<NotificationTarget*>(pendingAttachment);
    auto* const heldTable = holder->table;
    asm volatile("" ::: "memory");
    void* const value = produced->table->value(produced);
    auto* const current = static_cast<NotificationTarget*>(pendingAttachment);
    if (heldTable->offer(current, value) != nullptr) {
        auto* const again = static_cast<NotificationTarget*>(pendingAttachment);
        again->table->changed(again);
    }
}

void AIPursuit::PublishDestroyedVehicleCount() {
    const unsigned total = destroyedVehicleCount + 1u;
    unsigned bits;
    attrib::GameplayManager* manager;
    // Native41908d..09e: conversion starts before the counter publication.
    asm volatile("fildl %3\n\tmovl %4,%2\n\tmovl %[managerSlot],%0\n\tfstps %1"
                 : "=&r"(manager), "=m"(bits), "=m"(destroyedVehicleCount)
                 : "m"(total), "r"(total), [managerSlot] "m"(::nfs::attrib::detail::currentGameplayManager)
                 : "memory", "st");
    manager->TrackValueEncoded(attrib::pursuit_stat_names::PoliceDestroyedInPursuit(), bits);
}

unsigned long long AIPursuit::AddPropertyDamage(unsigned amount) {
    const unsigned total = propertyDamageTotal + amount;
    asm volatile("" ::: "memory");
    const unsigned count = propertyDamageCount + 1u;
    asm volatile("" ::: "memory");
    propertyDamageTotal = total;
    asm volatile("" ::: "memory");
    propertyDamageCount = count;
    return (static_cast<unsigned long long>(total) << 32) | count;
}

void AIPursuit::NotifyPropertyDamage(unsigned amount) {
    (void)AddPropertyDamage(amount);
}

int AIPursuit::CanShowBusted() const {
    if (bustedMeterDelayed == 0) return 1;
    unsigned short status;
    asm volatile("flds %1\n\tfcomps " NFS_ASM_AT(earlySharedFloat2p5, +0x0, 0x00890d34) "\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(bustedMeterDelay) : "memory", "st");
    return (status & 0x4100u) == 0 ? 1 : 0;
}
}  // namespace nfs::ai
