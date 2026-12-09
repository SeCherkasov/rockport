#include "game/ai/actions/registered_activity_tables.h"
#include "game/array/destroy.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/ai/pursuit/pursuit_perf.h"

#include "game/ai/legacy/groundsupportrequest.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Plain = void NFS_THISCALL(void*);
using DeleteObject = void NFS_THISCALL(void*, int);
using RemoveEntry = void NFS_THISCALL(void*, void*);

struct __attribute__((may_alias)) LifetimeTables {
    unsigned activity;
    unsigned unk_04;
    unsigned task;
    unsigned char unk_0c[0x20];
    unsigned registry;
    unsigned char unk_30[8];
    unsigned attachment;
};
static_assert(offsetof(LifetimeTables, task) == 8);
static_assert(offsetof(LifetimeTables, registry) == 0x2c);
static_assert(offsetof(LifetimeTables, attachment) == 0x38);

struct OwnedObjectTable { DeleteObject* destroy; };
struct __attribute__((may_alias)) OwnedObject { OwnedObjectTable* table; };
void DeleteOwnedObject(void* object) {
    if (object != nullptr) static_cast<OwnedObject*>(object)->table->destroy(object, 1);
}

enum class PursuitCredit : int {
    None = -1,
    Activity = 0,
    Interface = 1,
    VehicleStorage = 2,
    ContingentStorage = 3,
    GroundSupport = 4,
};
}  // namespace

struct AIPursuit::Lifetime {
    AIPursuit* object;
    volatile PursuitCredit credit;
};

void AIPursuit::RestoreLifetimeTables() {
    auto* const tables = reinterpret_cast<volatile LifetimeTables*>(this);
    tables->activity = dispatch::PursuitAndRaceVehicles::At<0x6b0u>();
    tables->task = dispatch::PursuitAndRaceVehicles::At<0x6a8u>();
    tables->registry = dispatch::PursuitAndRaceVehicles::At<0x694u>();
    tables->attachment = dispatch::PursuitAndRaceVehicles::At<0x678u>();
    static_cast<volatile IPursuitPrefix*>(&field_48)->field_00 =
        dispatch::PursuitAndRaceVehicles::At<0x534u>();
}

void AIPursuit::RestoreInitializationTables() {
    static_cast<volatile IPursuitPrefix*>(&field_48)->field_00 =
        dispatch::PursuitAndRaceVehicles::At<0x534u>();
    auto* const tables = reinterpret_cast<volatile LifetimeTables*>(this);
    tables->activity = dispatch::PursuitAndRaceVehicles::At<0x6b0u>();
    tables->task = dispatch::PursuitAndRaceVehicles::At<0x6a8u>();
    tables->registry = dispatch::PursuitAndRaceVehicles::At<0x694u>();
    tables->attachment = dispatch::PursuitAndRaceVehicles::At<0x678u>();
}

// Constructor FuncInfo8CB70C uses the same five owned-part credits as Destroy.
void AIPursuit::InitializeParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AIPursuit* const self = lifetime.object;
    sim::SimActivity::Initialize(self, 1u);
    lifetime.credit = PursuitCredit::Activity;
    self->InitializePursuitPrefix();
    lifetime.credit = PursuitCredit::ContingentStorage;
    self->InitializeSupportDefaults();
    lifetime.credit = PursuitCredit::GroundSupport;
    self->InitializeTaskStorage();
    self->InitializeHeatRange();
    self->InitializePursuitGoal();
    lifetime.credit = PursuitCredit::None;
}

AIPursuit* AIPursuit::Initialize() {
    Lifetime lifetime{this, PursuitCredit::None};
    platform::RunWithRuntimeCleanup(InitializeParts, UnwindLifetimeParts, &lifetime);
    return this;
}

void AIPursuit::DetachLifetimeWork() {
    pursuit_perf::End(this);
    CodeAt<Plain>(0x006e9c40u)(this);
    auto* const object = reinterpret_cast<sim::SimObject*>(this);
    object->RemoveTask(reinterpret_cast<void*>(pursuitTask));
    object->RemoveTask(reinterpret_cast<void*>(cooldownTask));
    DeleteOwnedObject(formationDefinition);
    DeleteOwnedObject(target);
}

void AIPursuit::ReleaseContingentStorage() {
    const unsigned first = reinterpret_cast<unsigned>(contingent.first);
    if (first != 0u) {
        // Native uses +DC, not +D8: wrapping SUB, SAR 3, then unsigned *8.
        // The resulting byte word is the wrapping difference with low bits clear.
        const unsigned limit = reinterpret_cast<unsigned>(contingent.capacity);
        const unsigned bytes = (limit - first) & ~7u;
        memory::PoolFree(reinterpret_cast<void*>(first), bytes, nullptr);
    }
    contingent.first = nullptr;
    contingent.last = nullptr;
    contingent.capacity = nullptr;
}

void AIPursuit::DestroyPursuitInterface() {
    auto* const entry = static_cast<volatile IPursuitPrefix*>(&field_48);
    entry->field_00 = NFS_AT(pursuitInterfaceTable);
    CodeAt<Plain>(0x004257d0u)(reinterpret_cast<unsigned char*>(&field_48) + 8u);
    entry->field_00 = NFS_AT(sharedUnitAndBaseInterface,
        __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    void* const registry = entry->field_04;
    CodeAt<RemoveEntry>(0x005d5a50u)(registry, &field_48);
}

// Own FuncInfo 8C9C28 and actions 868810/818/83F/84A/858.
void AIPursuit::ReleaseLifetimePart(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const PursuitCredit credit = lifetime.credit;
    lifetime.credit = static_cast<PursuitCredit>(static_cast<int>(credit) - 1);
    AIPursuit* const self = lifetime.object;
    switch (credit) {
    case PursuitCredit::GroundSupport:
        reinterpret_cast<GroundSupportRequest*>(&self->field_1dc)->Destroy();
        break;
    case PursuitCredit::ContingentStorage:
        CodeAt<Plain>(0x004326b0u)(&self->contingent);
        break;
    case PursuitCredit::VehicleStorage:
        ::nfs::array::Destroy<nfs::array::Vtables_42c990>(self->pad_5c);
        break;
    case PursuitCredit::Interface:
        CodeAt<Plain>(0x0042e1b0u)(&self->field_48);
        break;
    case PursuitCredit::Activity:
        reinterpret_cast<sim::SimActivity*>(self)->Destroy();
        break;
    case PursuitCredit::None:
        break;
    }
}

void AIPursuit::UnwindLifetimeParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (static_cast<int>(lifetime.credit) >= 0)
        platform::RunWithRuntimeCleanup(ReleaseLifetimePart, UnwindLifetimeParts, payload);
}

void AIPursuit::DestroyParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    AIPursuit* const self = lifetime.object;
    self->RestoreLifetimeTables();
    lifetime.credit = PursuitCredit::GroundSupport;
    self->DetachLifetimeWork();
    lifetime.credit = PursuitCredit::ContingentStorage;
    reinterpret_cast<GroundSupportRequest*>(&self->field_1dc)->Destroy();
    lifetime.credit = PursuitCredit::VehicleStorage;
    self->ReleaseContingentStorage();
    lifetime.credit = PursuitCredit::Interface;
    CodeAt<Plain>(0x0042c990u)(self->pad_5c);
    lifetime.credit = PursuitCredit::Activity;
    self->DestroyPursuitInterface();
    lifetime.credit = PursuitCredit::None;
    reinterpret_cast<sim::SimActivity*>(self)->Destroy();
}

void AIPursuit::Destroy() {
    Lifetime lifetime{this, PursuitCredit::None};
    platform::RunWithRuntimeCleanup(DestroyParts, UnwindLifetimeParts, &lifetime);
}

void NFS_THISCALL AIPursuit_Destroy(void* self) {
    static_cast<AIPursuit*>(self)->Destroy();
}

AIPursuit* NFS_THISCALL AIPursuit::Delete(AIPursuit* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x28c, nullptr);
    }
    return self;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00433760, nfs::ai::AIPursuit_Destroy);
NFS_DIAGNOSTIC_CODE(0x00433760, nfs::ai::AIPursuit_Destroy);

NFS_BIND_CODE(0x004354d0, nfs::ai::AIPursuit::Delete);
NFS_DIAGNOSTIC_CODE(0x004354d0, nfs::ai::AIPursuit::Delete);
