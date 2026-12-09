#include "game/ai/actions/registered_activity_tables.h"
#include "game/sim/interface_index_storage.h"
#include "game/lua/bindings/script_pursuit_control.h"
#include "game/lua/bindings/binding_event_messages.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs { unsigned HashString(const char*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::message {
void* NFS_THISCALL MForcePursuitStart_MForcePursuitStart(void*, unsigned);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}
namespace nfs::lua {
namespace {
struct Player;
struct ServiceOwner;
struct PursuitContext;
using OwnerQuery = ServiceOwner* NFS_THISCALL(Player*);
struct PlayerTable {
    unsigned unk_00;
    OwnerQuery* volatile vehicle;
    unsigned unk_08[6];
    OwnerQuery* volatile activity;
};
struct __attribute__((may_alias)) Player {
    PlayerTable* volatile table;
};
struct __attribute__((may_alias)) WorldBindings {
    unsigned unk_00[13];
    Player* volatile* volatile playerSlot;
    unsigned unk_38;
    volatile unsigned active;
};
struct __attribute__((may_alias)) ServiceOwner {
    unsigned unk_00;
    void* volatile interfaces;
};
using ContextWord = void NFS_THISCALL(PursuitContext*, unsigned);
using ContextProcedure = void NFS_THISCALL(PursuitContext*);
struct ContextTable {
    unsigned unk_00[2];
    ContextWord* volatile setHeat;
    unsigned unk_0c;
    ContextWord* volatile enterGate;
    unsigned unk_14;
    ContextProcedure* volatile exitGate;
};
struct __attribute__((may_alias)) PursuitContext {
    ContextTable* volatile table;
};
struct CopManager;
using ResetPursuit = void NFS_THISCALL(CopManager*, unsigned);
using ManagerProcedure = void NFS_THISCALL(CopManager*);
struct CopManagerTable {
    unsigned unk_00[2];
    ResetPursuit* volatile restart;
    ManagerProcedure* volatile preventBusting;
    unsigned unk_10[7];
    ResetPursuit* volatile reset;
    ManagerProcedure* volatile suppressNewPursuits;
};
struct __attribute__((may_alias)) CopManager {
    CopManagerTable* volatile table;
};
static_assert(offsetof(WorldBindings, playerSlot) == 0x34);
static_assert(offsetof(WorldBindings, active) == 0x3c);
static_assert(offsetof(PlayerTable, vehicle) == 4);
static_assert(offsetof(PlayerTable, activity) == 0x20);
static_assert(offsetof(ServiceOwner, interfaces) == 4);
static_assert(offsetof(ContextTable, setHeat) == 8);
static_assert(offsetof(ContextTable, enterGate) == 0x10);
static_assert(offsetof(ContextTable, exitGate) == 0x18);
static_assert(offsetof(CopManagerTable, restart) == 8);
static_assert(offsetof(CopManagerTable, preventBusting) == 0x0c);
static_assert(offsetof(CopManagerTable, reset) == 0x2c);
static_assert(offsetof(CopManagerTable, suppressNewPursuits) == 0x30);

Player* CurrentPlayer() {
    auto* const world = reinterpret_cast<WorldBindings*>(::nfs::sim::RegisteredInterfaceIndices::Address());
    if (world->active == 0) return nullptr;
    // The global slot address itself is not nullable in the native contract.
    return *world->playerSlot;
}
PursuitContext* FindContext(ServiceOwner* owner, unsigned key) {
    if (owner == nullptr) return nullptr;
    return static_cast<PursuitContext*>(stl::SortedFindValue8(owner->interfaces, key));
}
PursuitContext* GateContext() {
    Player* const player = CurrentPlayer();
    return player == nullptr ? nullptr :
        FindContext(player->table->activity(player), CodeAddress(0x005659c0u));
}
PursuitContext* HeatContext() {
    Player* const player = CurrentPlayer();
    return player == nullptr ? nullptr :
        FindContext(player->table->vehicle(player), CodeAddress(0x004037e0u));
}
CopManager* CurrentCopManager() {
    return *reinterpret_cast<CopManager* volatile*>(NFS_AT(bss_0092C67C));
}
unsigned CopManagerChannel() {
    return HashString(reinterpret_cast<const char*>(NFS_AT(copManagerActivityLabel,
        offsetof(::nfs::copy::CopManagerActivityLabel, name))));
}
} // namespace

void ScriptPursuitControl::SetCopsEnabledIncoming(const volatile unsigned* enabled) {
    const unsigned channel = CopManagerChannel();
    unsigned storage[5];
    void* const built = BindingEventMessages::CopsEnabled(storage, *enabled);
    message::Post_654af0(built, channel);
}
void ScriptPursuitControl::ForceStartIncoming(const volatile unsigned* target) {
    auto* const manager = *reinterpret_cast<CopManager* volatile*>(NFS_AT(bss_0092C67C));
    manager->table->reset(manager, 0);
    const unsigned channel = CopManagerChannel();
    unsigned storage[5];
    void* const built = message::MForcePursuitStart_MForcePursuitStart(storage, *target);
    message::Post_654af0(built, channel);
}
void ScriptPursuitControl::EnterGateIncoming(const volatile unsigned* zone) {
    PursuitContext* const context = GateContext();
    if (context != nullptr) {
        const unsigned value = *zone;
        context->table->enterGate(context, value);
    }
}
void ScriptPursuitControl::ExitGate(void*, const char*) {
    PursuitContext* const context = GateContext();
    if (context != nullptr) context->table->exitGate(context);
}
void ScriptPursuitControl::SetHeatIncoming(const volatile unsigned* heatBits) {
    PursuitContext* const context = HeatContext();
    if (context != nullptr) {
        const unsigned value = *heatBits;
        context->table->setHeat(context, value);
    }
}
void ScriptPursuitControl::NoNewPursuitsOrCops() {
    CopManager* const manager = CurrentCopManager();
    if (manager != nullptr) manager->table->suppressNewPursuits(manager);
}
void ScriptPursuitControl::ResetCopsForRestart() {
    CopManager* const manager = CurrentCopManager();
    if (manager != nullptr) manager->table->restart(manager, 1);
}
void ScriptPursuitControl::PreventPlayerBeingBusted() {
    CopManager* const manager = CurrentCopManager();
    if (manager != nullptr) manager->table->preventBusting(manager);
}
} // namespace nfs::lua
