#include "core/hash.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/ai/racing/aivehicleracecar.h"
#include "game/sim/interface_registry.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
void NFS_THISCALL Destroy_4331f0(void*);
namespace {
using Word = unsigned __attribute__((may_alias));
struct OwnerPrefix { unsigned unk_00; void* volatile interfaces; };
static_assert(offsetof(OwnerPrefix, interfaces) == 4);
void Credit(volatile int& credit, int value) {
    credit = value;
    asm volatile("" : : : "memory");
}
} // namespace

struct AIVehicleRacecar::Lifetime {
    AIVehicleRacecar* self;
    void* owner;
    volatile unsigned* ownerWord;
    volatile int credit;
};

AIVehicleRacecar* AIVehicleRacecar::Initialize(volatile unsigned& ownerWord) {
    void* const owner = reinterpret_cast<void*>(ownerWord);
    Lifetime lifetime{this, owner, &ownerWord, -1};
    platform::RunWithRuntimeCleanup(BuildRacecar, UnwindRacecar, &lifetime);
    return this;
}
void AIVehicleRacecar::BuildRacecar(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& self = *lifetime.self;
    AIPerpVehicle::Construct(&self.base, lifetime.owner);
    self.RegisterRacer(lifetime, lifetime.owner);
    Credit(lifetime.credit, 1);
    self.InstallRacecarTables();
    self.AssignInitialGoal(*lifetime.ownerWord);
    Credit(lifetime.credit, -1);
}
void AIVehicleRacecar::RegisterRacer(Lifetime& lifetime, void* owner) {
    void* holder = static_cast<OwnerPrefix*>(owner)->interfaces;
    asm volatile("" : "+r"(holder) : : "memory");
    Credit(lifetime.credit, 0);
    auto* const registry = holder == nullptr ? nullptr :
        reinterpret_cast<sim::InterfaceRegistry*>(reinterpret_cast<unsigned>(holder) + 0x10u);
    racerInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4);
    racerInterface.registry = registry;
    registry->Insert(CodeAddress(0x00403850u), &racerInterface);
    racerInterface.table = NFS_AT(rdata_0089098C, 0x164);
}
void AIVehicleRacecar::InstallRacecarTables() {
    // The inherited ABI views share this object's head; gameplay state stays
    // in the accepted base layout rather than additional offset accessors.
    auto* const words = reinterpret_cast<volatile Word*>(this);
    words[0x000 / 4] = dispatch::PursuitAndRaceVehicles::At<0x4e4u>();
    words[0x008 / 4] = dispatch::PursuitAndRaceVehicles::At<0x4dcu>();
    words[0x04c / 4] = dispatch::PursuitAndRaceVehicles::At<0x404u>();
    words[0x054 / 4] = dispatch::PursuitAndRaceVehicles::At<0x3fcu>();
    words[0x758 / 4] = dispatch::PursuitAndRaceVehicles::At<0x39cu>();
    words[0x760 / 4] = dispatch::PursuitAndRaceVehicles::At<0x390u>();
    words[0x76c / 4] = dispatch::PursuitAndRaceVehicles::At<0x388u>();
    racerInterface.table = dispatch::PursuitAndRaceVehicles::At<0x378u>();
}
void AIVehicleRacecar::AssignInitialGoal(volatile unsigned& ownerWord) {
    // Reuse the independent hash entry, whose implementation has internal
    // linkage. The original overwrites its actual owner formal with this key
    // and gives SetGoal that very cell; no temporary key substitutes for it.
    using SetGoal = void NFS_THISCALL(void*, const void*);
    ownerWord = ::nfs::HashString_5cc240(reinterpret_cast<const char*>(NFS_AT(rdata_00891524)));
    CodeAt<SetGoal>(0x00422480u)(this, const_cast<const unsigned*>(&ownerWord));
}
void AIVehicleRacecar::ReleaseRacer(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    Credit(lifetime.credit, 0);
    sim::RegisteredInterface::ReleaseStorage(&lifetime.self->racerInterface);
}
void AIVehicleRacecar::UnwindRacecar(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.credit == 1) {
        platform::RunWithRuntimeCleanup(ReleaseRacer, UnwindRacecar, &lifetime);
    }
    if (lifetime.credit == 0) {
        Credit(lifetime.credit, -1);
        Destroy_4331f0(&lifetime.self->base);
    }
}
void AIVehicleRacecar::DestroyRacecar(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& self = *lifetime.self;
    self.InstallRacecarTables();
    // Native4335D2 holds the registry while the racecar table is installed;
    // the base table is published only after that capture and credit0.
    void* registry = self.racerInterface.registry;
    asm volatile("" : "+r"(registry) : : "memory");
    Credit(lifetime.credit, 0);
    self.racerInterface.table = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(registry)->Remove(&self.racerInterface);
    Credit(lifetime.credit, -1);
    Destroy_4331f0(&self.base);
}
void AIVehicleRacecar::Destroy() {
    Lifetime lifetime{this, nullptr, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyRacecar, UnwindRacecar, &lifetime);
}

namespace {
static void NFS_THISCALL DestroyRacecarStorage(void* self) {
    static_cast<ai::AIVehicleRacecar*>(self)->Destroy();
}

}  // namespace

void* NFS_THISCALL AIVehicleRacecar::Delete(void* self, unsigned flags) {
    using FlagsByte = unsigned char __attribute__((may_alias));
    const volatile FlagsByte* const incomingFlags =
        reinterpret_cast<const volatile FlagsByte*>(&flags);
    DestroyRacecarStorage(self);
    // Native reads the original low flags byte after destruction callbacks.
    const unsigned char freeStorage = *incomingFlags;
    if ((freeStorage & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x7cc, nullptr);
    }
    return self;
}

} // namespace nfs::ai

NFS_BIND_CODE(0x004352c0, nfs::ai::AIVehicleRacecar::Delete);
NFS_DIAGNOSTIC_CODE(0x004352c0, nfs::ai::AIVehicleRacecar::Delete);
