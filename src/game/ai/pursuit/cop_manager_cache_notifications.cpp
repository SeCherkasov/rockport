#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}

// Both virtual calls are thiscall/no stack arguments. The active predicate
// promises only AL, but the inactive native path returns its entire EAX.
using Active = unsigned NFS_THISCALL(void*);
using Key = const volatile Word* NFS_THISCALL(void*);
} // namespace

unsigned AICopManager::OnCacheVehicleRemoved(AICopManager* manager, void* vehicle) {
    const unsigned object = reinterpret_cast<unsigned>(vehicle);
    const unsigned activeTable = WordAt(object);
    auto* const active = reinterpret_cast<Active*>(WordAt(activeTable + 0x88u));
    const unsigned reply = active(vehicle);
    if (static_cast<unsigned char>(reply) == 0) return reply;

    // The predicate may change the object's table. Its key is queried through
    // the table freshly loaded after that callback.
    const unsigned keyTable = WordAt(object);
    auto* const key = reinterpret_cast<Key*>(WordAt(keyTable + 0x44u));
    const volatile Word* const record = key(vehicle);
    const unsigned value = *record;
    // Native 4062CD reads the record before the global kind discriminator.
    asm volatile("" : : "r"(value) : "memory");
    const unsigned helicopter = static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind());
    const unsigned counterOffset = value == helicopter
        ? offsetof(AICopManager, activeHelicopters)
        : offsetof(AICopManager, activeCars);
    volatile Word& counter = WordAt(reinterpret_cast<unsigned>(manager) + counterOffset);
    const unsigned count = counter;
    counter = count - 1u;
    return value;
}

unsigned NFS_THISCALL AICopManager::OnCacheVehicleRemovedEntry(void*, void*) {
    asm volatile(
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $92,%%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&OnCacheVehicleRemoved) : "memory");
}

unsigned NFS_STDCALL AICopManager::SetCopsEnabledMessage(const void* record) {
    const unsigned char flag = *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(record) + 0x10u);
    const unsigned disabled = flag == 0 ? 1u : 0u;
    WordAt(::nfs::ai::PursuitDisabledWordAddress()) = disabled;
    return disabled;
}
} // namespace nfs::ai

NFS_BIND_CODE(0x004062b0, nfs::ai::AICopManager::OnCacheVehicleRemovedEntry);
NFS_DIAGNOSTIC_CODE(0x004062b0, nfs::ai::AICopManager::OnCacheVehicleRemovedEntry);
NFS_BIND_CODE(0x00406300, nfs::ai::AICopManager::SetCopsEnabledMessage);
NFS_DIAGNOSTIC_CODE(0x00406300, nfs::ai::AICopManager::SetCopsEnabledMessage);
