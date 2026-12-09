#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/ai/vehicles/human_vehicle_lifecycle_internal.h"
#include "game/sim/interface_registry.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
void Credit(volatile int& credit, int value) {
    credit = value;
    asm volatile("" : : : "memory");
}
struct OwnerRegistry { unsigned unk_00; void* volatile holder; };
static_assert(offsetof(OwnerRegistry, holder) == 4);
}  // namespace


AIVehicleHuman* AIVehicleHuman::Initialize(void* owner) {
    Lifetime lifetime{this, owner, -1};
    platform::RunWithRuntimeCleanup(BuildHuman, UnwindHuman, &lifetime);
    return this;
}
void AIVehicleHuman::BuildHuman(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& self = *lifetime.self;
    AIVehicleRacecar::Construct(&self.base, lifetime.owner);
    self.RegisterHumanInterface(lifetime, lifetime.owner);
    self.field_7d4 = 0;
    self.worldMomentRadius = 0;
    self.field_7e8 = 0;
    self.InstallHumanTables();
    // The original constructor only credits its racecar base, including
    // failures after interface insertion; it has no separate interface credit.
    Credit(lifetime.credit, -1);
}
void AIVehicleHuman::RegisterHumanInterface(Lifetime& lifetime, void* owner) {
    void* holder = static_cast<OwnerRegistry*>(owner)->holder;
    asm volatile("" : "+r"(holder) : : "memory");
    Credit(lifetime.credit, 0);
    auto* registry = holder == nullptr ? nullptr : reinterpret_cast<sim::InterfaceRegistry*>(
        reinterpret_cast<unsigned>(holder) + 0x10u);
    humanInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4);
    humanInterface.registry = registry;
    registry->Insert(CodeAddress(0x00403770u), &humanInterface);
    humanInterface.table = NFS_AT(rdata_0089098C, 0xdcu);
    humanInterface.table = NFS_AT(rdata_0089293C);
}
void AIVehicleHuman::InstallHumanTables() {
    // ABI-only vptr publications for the inherited interface parts. Gameplay
    // state is accessed through the owning base layouts and named members.
    auto* const words = reinterpret_cast<volatile Word*>(this);
    words[0x000 / 4] = NFS_AT(rdata_0089293C, 0x194);
    words[0x008 / 4] = NFS_AT(rdata_0089293C, 0x18c);
    words[0x04c / 4] = NFS_AT(rdata_0089293C, 0x0b4);
    words[0x054 / 4] = NFS_AT(rdata_0089293C, 0x0ac);
    words[0x758 / 4] = NFS_AT(rdata_0089293C, 0x04c);
    words[0x760 / 4] = NFS_AT(rdata_0089293C, 0x040);
    words[0x76c / 4] = NFS_AT(rdata_0089293C, 0x038);
    words[0x7c4 / 4] = NFS_AT(rdata_0089293C, 0x028);
}
void AIVehicleHuman::ReleaseHumanInterface(void* payload) {
    auto& self = *static_cast<Lifetime*>(payload)->self;
    self.humanInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* registry = self.humanInterface.registry;
    asm volatile("" : "+r"(registry) : : "memory");
    Credit(static_cast<Lifetime*>(payload)->credit, 0);
    stl::SortedRemoveValue8(registry, &self.humanInterface);
}
void AIVehicleHuman::UnwindHuman(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.credit == 1) {
        platform::RunWithRuntimeCleanup(ReleaseHumanInterface, UnwindHuman, &lifetime);
    }
    if (lifetime.credit == 0) {
        Credit(lifetime.credit, -1);
        lifetime.self->base.Destroy();
    }
}
void AIVehicleHuman::DestroyHuman(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& self = *lifetime.self;
    self.InstallHumanTables();
    self.humanInterface.table = NFS_AT(rdata_0089293C);
    self.SaveCareerDrivingValue(lifetime);
    ReleaseHumanInterface(&lifetime);
    Credit(lifetime.credit, -1);
    self.base.Destroy();
}
void AIVehicleHuman::Destroy() {
    Lifetime lifetime{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyHuman, UnwindHuman, &lifetime);
}
void NFS_THISCALL AIVehicleHuman::ClearWorldMomentRadius(sim::RegisteredInterface* face) {
    static_assert(offsetof(AIVehicleHuman, worldMomentRadius) -
                  offsetof(AIVehicleHuman, humanInterface) == 0x18);
    auto* const owner = reinterpret_cast<AIVehicleHuman*>(
        reinterpret_cast<unsigned char*>(face) - offsetof(AIVehicleHuman, humanInterface));
    owner->worldMomentRadius = 0;
}

void AIVehicleHuman::SetWorldMoment(const void* point, const volatile unsigned& radiusWord) {
    const auto* const words = static_cast<const volatile Word*>(point);
    worldMomentX = words[0];
    worldMomentY = words[1];
    worldMomentZ = words[2];
    worldMomentRadius = radiusWord;
}

namespace {
static void NFS_THISCALL DestroyHumanVehicleStorage(void* self) {
    static_cast<ai::AIVehicleHuman*>(self)->Destroy();
}

}  // namespace

void* NFS_THISCALL AIVehicleHuman::Delete(void* self, unsigned flags) {
    using FlagsByte = unsigned char __attribute__((may_alias));
    const volatile FlagsByte* const incomingFlags =
        reinterpret_cast<const volatile FlagsByte*>(&flags);
    DestroyHumanVehicleStorage(self);
    // Native reads the original low flags byte after destruction callbacks.
    const unsigned char freeStorage = *incomingFlags;
    if ((freeStorage & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x7ec, nullptr);
    }
    return self;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004380c0, nfs::ai::AIVehicleHuman::Delete);
NFS_DIAGNOSTIC_CODE(0x004380c0, nfs::ai::AIVehicleHuman::Delete);

NFS_BIND_CODE(0x00435180, nfs::ai::AIVehicleHuman::ClearWorldMomentRadius);
NFS_DIAGNOSTIC_CODE(0x00435180, nfs::ai::AIVehicleHuman::ClearWorldMomentRadius);
