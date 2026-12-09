#include "core/original_data/shared/text_tokens.h"
#include "game/sim/interface_index_storage.h"
#include "game/lua/bindings/script_engagement_control.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) EngagementState {
    unsigned char unk00[0x108];
    volatile unsigned selectedCollection;
    volatile unsigned safehouseCollection;
    unsigned char unk110[0x1be];
    volatile unsigned char allowEvents;
    volatile unsigned char allowSafehouse;
    volatile unsigned char allowMenuGates;
};
struct __attribute__((may_alias)) MenuGate {
    unsigned char unk00[0x18];
    volatile unsigned short flags;
    unsigned char unk1a[0xa6];
    void* volatile icon;
};
struct Player;
struct ActivityOwner;
using ActivityQuery = ActivityOwner* NFS_THISCALL(Player*);
struct PlayerTable {
    unsigned unk00[8];
    ActivityQuery* volatile activity;
};
struct __attribute__((may_alias)) Player {
    PlayerTable* volatile table;
};
struct __attribute__((may_alias)) LocalPlayers {
    unsigned unk00[13];
    Player* volatile* volatile first;
    unsigned unk38;
    volatile unsigned count;
};
struct __attribute__((may_alias)) ActivityOwner {
    unsigned unk00;
    void* volatile interfaces;
};
struct ZoneActivity;
using IsNamed = unsigned char NFS_THISCALL(ZoneActivity*, const char*);
using Activate = void NFS_THISCALL(ZoneActivity*);
struct ZoneActivityTable {
    unsigned unk00[3];
    IsNamed* volatile isNamed;
    unsigned unk10[6];
    Activate* volatile activate;
};
struct __attribute__((may_alias)) ZoneActivity {
    ZoneActivityTable* volatile table;
};
static_assert(offsetof(EngagementState, selectedCollection) == 0x108);
static_assert(offsetof(EngagementState, safehouseCollection) == 0x10c);
static_assert(offsetof(EngagementState, allowEvents) == 0x2ce);
static_assert(offsetof(EngagementState, allowSafehouse) == 0x2cf);
static_assert(offsetof(EngagementState, allowMenuGates) == 0x2d0);
static_assert(offsetof(MenuGate, flags) == 0x18);
static_assert(offsetof(MenuGate, icon) == 0xc0);
static_assert(offsetof(LocalPlayers, first) == 0x34);
static_assert(offsetof(LocalPlayers, count) == 0x3c);
static_assert(offsetof(PlayerTable, activity) == 0x20);
static_assert(offsetof(ActivityOwner, interfaces) == 4);
static_assert(offsetof(ZoneActivityTable, isNamed) == 0xc);
static_assert(offsetof(ZoneActivityTable, activate) == 0x28);

EngagementState* CurrentState() {
    return reinterpret_cast<EngagementState*>(::nfs::attrib::GameplayManager::Current());
}
Player* CurrentPlayer() {
    auto* const players = reinterpret_cast<LocalPlayers*>(::nfs::sim::RegisteredInterfaceIndices::Address());
    if (players->count == 0) return nullptr;
    // The slot address itself is required even when its first player is null.
    return *players->first;
}
unsigned PublishSelection(void* activity) {
    void* const collection = reinterpret_cast<void*>(
        reinterpret_cast<unsigned>(activity) + 4u);
    void* value = attrib::GetValuePtr(collection, 0x2241f4cdu, 0);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    EngagementState* const state = CurrentState();
    const unsigned selected = *static_cast<const volatile unsigned*>(value);
    state->selectedCollection = selected;
    return selected;
}
ZoneActivity* FindZoneActivity(Player* player) {
    ActivityOwner* const owner = player->table->activity(player);
    if (owner == nullptr) return nullptr;
    // This address-valued token is the accepted identity of the activity interface.
    return static_cast<ZoneActivity*>(stl::SortedFindValue8(
        owner->interfaces, CodeAddress(0x005659c0u)));
}
} // namespace

bool ScriptEngagementControl::IsActiveMenuGate(void* record) {
    if (record == nullptr) return false;
    auto* const gate = static_cast<MenuGate*>(record);
    const unsigned flags = gate->flags;
    if ((flags & 0xe000u) == 0) return false;
    void* const icon = gate->icon;
    if (icon == nullptr) return false;
    return attrib::GameplayManager::Current()->IsIconVisible(
        reinterpret_cast<unsigned>(icon));
}
unsigned char ScriptEngagementControl::AllowEvents() {
    return CurrentState()->allowEvents;
}
unsigned char ScriptEngagementControl::AllowMenuGates() {
    return CurrentState()->allowMenuGates;
}
unsigned char ScriptEngagementControl::AllowSafehouse() {
    return CurrentState()->allowSafehouse;
}
void ScriptEngagementControl::PerformZoneMenuAction(void* activity) {
    Player* const player = CurrentPlayer();
    if (player == nullptr) return;
    const unsigned selected = PublishSelection(activity);
    ZoneActivity* const target = FindZoneActivity(player);
    if (target == nullptr) return;
    if (target->table->isNamed(target,
            reinterpret_cast<const char*>(NFS_AT(safehouseLocationToken))) != 0) {
        // Name dispatch may replace the current state; keep only the selected word.
        CurrentState()->safehouseCollection = selected;
    }
    // Name dispatch may also replace the target's table.
    target->table->activate(target);
}

} // namespace nfs::lua
