#include "game/sim/interface_index_storage.h"
#include "game/lua/bindings/script_player_context.h"
#include "game/race/objects/gameplay_object.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::frontend { void Latch_51fa10(void* target); }
namespace nfs::ai {
unsigned char Engage_42c830(const unsigned* position, unsigned range);
}

namespace nfs::lua {
namespace {
struct Player;
using ReadElement = void* NFS_THISCALL(Player*);
struct PlayerTable {
    unsigned unk_00;
    ReadElement* volatile element;
};
struct __attribute__((may_alias)) Player { PlayerTable* volatile table; };
struct __attribute__((may_alias)) PlayerSlots {
    unsigned char unk_00[0x34];
    Player* volatile* volatile first;
    unsigned unk_38;
    unsigned volatile count;
};
struct __attribute__((may_alias)) NavigationMarker {
    unsigned char unk_00[0xc0];
    void* volatile target;
};
static_assert(offsetof(PlayerTable, element) == 4);
static_assert(offsetof(PlayerSlots, first) == 0x34);
static_assert(offsetof(PlayerSlots, count) == 0x3c);
static_assert(offsetof(NavigationMarker, target) == 0xc0);

Player* SelectPlayer(int which) {
    auto& slots = *reinterpret_cast<PlayerSlots*>(::nfs::sim::RegisteredInterfaceIndices::Address());
    const unsigned count = slots.count;
    if (count == 0) return nullptr;
    Player* volatile* const first = slots.first;
    if (which == 0) return *first;
    // Any nonzero selector means the last slot; the selector is not an index.
    // Preserve the native scaled 32-bit address, including count wrap.
    const unsigned last = reinterpret_cast<unsigned>(first) + count * 4u - 4u;
    return *reinterpret_cast<Player* volatile*>(last);
}
} // namespace

void* ScriptPlayerContext::Element(int which) {
    Player* const player = SelectPlayer(which);
    if (player == nullptr) return nullptr;
    return player->table->element(player);
}

bool ScriptPlayerContext::IsLocalElement(void* element) {
    auto& slots = *reinterpret_cast<PlayerSlots*>(::nfs::sim::RegisteredInterfaceIndices::Address());
    // Native60A760 samples count before first, then holds the cursor itself.
    const unsigned initialCount = slots.count;
    unsigned cursor = reinterpret_cast<unsigned>(slots.first);
    unsigned end = cursor + initialCount * 4u;
    while (cursor != end) {
        Player* const player = *reinterpret_cast<Player* volatile*>(cursor);
        if (player->table->element(player) == element) return true;
        // The callback may replace the list or change its extent. Do not
        // replace the held cursor with first when rebuilding the boundary.
        Player* volatile* const first = slots.first;
        const unsigned count = slots.count;
        cursor += 4u;
        end = reinterpret_cast<unsigned>(first) + count * 4u;
    }
    return false;
}

void ScriptPlayerContext::NavigateIncoming(volatile unsigned* arguments) {
    auto* const instance = reinterpret_cast<race::GameplayObject*>(arguments[0]);
    if (instance == nullptr) return;
    auto* const position = reinterpret_cast<unsigned*>(NFS_AT(bss_0091E0BC));
    instance->ReadPosition(position);
    // Original S+8 is read only after ReadPosition has completed.
    auto* const marker = reinterpret_cast<NavigationMarker*>(arguments[1]);
    if (marker != nullptr) frontend::Latch_51fa10(marker->target);
    // Latch may change the original argument cells. The byte flag is late;
    // the raw range word is read only in the engaged branch.
    const unsigned char engage =
        *reinterpret_cast<const volatile unsigned char*>(arguments + 3);
    if (engage != 0) {
        const unsigned range = arguments[2];
        ai::Engage_42c830(position, range);
    }
}
} // namespace nfs::lua
