#include "game/sim/interface_index_storage.h"
#include "game/message/events/event_record_storage.h"
#include "game/lua/bindings/script_hud_messages.h"
#include "core/original.h"
#include "game/string/string.h"
#include "core/opaque.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <cstddef>

namespace nfs::frontend { unsigned FindOrFallback(unsigned); void Release_51fa30(); }
namespace nfs::ai { void* ClearField74_41ace0(); }

namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::lua {
namespace {
struct Activity;
struct Player;
struct MessageTarget;
using ActivityQuery = Activity* NFS_THISCALL(Player*);
struct PlayerTable {
    unsigned unk_00[8];
    ActivityQuery* volatile activity;
};
struct __attribute__((may_alias)) Player { PlayerTable* volatile table; };
struct __attribute__((may_alias)) Activity {
    unsigned unk_00;
    void* volatile interfaces;
};
struct __attribute__((may_alias)) WorldBindings {
    unsigned unk_00[13];
    volatile unsigned* volatile playerSlot;
    unsigned unk_38;
    volatile unsigned playerCount;
};
using ShowMessage = void NFS_THISCALL(MessageTarget*, const char*, unsigned,
                                     unsigned, unsigned, unsigned, unsigned);
struct MessageTable {
    unsigned unk_00;
    ShowMessage* volatile show;
};
struct __attribute__((may_alias)) MessageTarget { MessageTable* volatile table; };
static_assert(offsetof(PlayerTable, activity) == 0x20);
static_assert(offsetof(Activity, interfaces) == 4);
static_assert(offsetof(WorldBindings, playerSlot) == 0x34);
static_assert(offsetof(WorldBindings, playerCount) == 0x3c);
static_assert(offsetof(MessageTable, show) == 4);

WorldBindings& World() {
    return *reinterpret_cast<WorldBindings*>(::nfs::sim::RegisteredInterfaceIndices::Address());
}
unsigned FirstPlayerWord() {
    WorldBindings& world = World();
    if (world.playerCount == 0) return 0;
    return *world.playerSlot;
}
// Localized messages reselect the current player after the first activity query.
MessageTarget* CurrentLocalizedTarget() {
    auto* player = reinterpret_cast<Player*>(FirstPlayerWord());
    if (player->table->activity(player) == nullptr) return nullptr;
    player = reinterpret_cast<Player*>(FirstPlayerWord());
    Activity* const activity = player->table->activity(player);
    return static_cast<MessageTarget*>(stl::SortedFindValue8(
        activity->interfaces, CodeAddress(0x005650b0u)));
}

unsigned LocalizedMessageKey(const char* name) {
    // Native holds the incoming name across the string callbacks.
    __asm__ volatile("" : "+r"(name) : : "memory");
    const char* const prefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A42E0));
    const unsigned length = str::Length(prefix);
    if (str::CompareN(name, prefix, static_cast<int>(length)) == 0)
        name += str::Length(prefix);
    return str::Hash(name);
}
} // namespace

void ScriptHudMessages::ShowGPS(char flag) {
    if (flag != 0) return;
    ai::ClearField74_41ace0();
    frontend::Release_51fa30();
}

void ScriptHudMessages::ShowTimeExtensionIncoming(const volatile unsigned* seconds) {
    void* const event = memory::BumpAllocate(0x10);
    if (event == nullptr) return;
    const unsigned player = FirstPlayerWord();
    const unsigned duration = *seconds;
    // The existing initializer accepts two opaque words and returns self.
    // This wrapper arms no owning cleanup, matching its native EH scope.
    ::nfs::message::EventRecordStorage::InitializeTwo(
        event,
        NFS_AT_INT(rdata_008A7554, __builtin_offsetof(::nfs::copy::Rdata_008A7554, field_0C)),
        reinterpret_cast<void*>(player),
        reinterpret_cast<void*>(duration));
}

void ScriptHudMessages::ShowScreenMessage() {
    auto* const player = reinterpret_cast<Player*>(FirstPlayerWord());
    if (player == nullptr) return;
    if (player->table->activity(player) == nullptr) return;
    // Native queries again, and consumes the second reply without another
    // null test. Keep the held player but reload its table for the callback.
    Activity* const activity = ::nfs::Opaque(player->table->activity(player));
    auto* const target = static_cast<MessageTarget*>(stl::SortedFindValue8(
        activity->interfaces, CodeAddress(0x005650b0u)));
    if (target == nullptr) return;
    target->table->show(target, reinterpret_cast<const char*>(NFS_AT(rdata_008A42F4)),
                        0, 0x8ab83edbu, 0, 0, 5);
}

void ScriptHudMessages::ShowLocalizedMessage(const char* name) {
    if (name == nullptr || *name == '\0') return;
    const unsigned key = LocalizedMessageKey(name);
    MessageTarget* const target = CurrentLocalizedTarget();
    if (target == nullptr) return;
    // Hold the table before localization, but read its show slot afterwards.
    MessageTable* const table = target->table;
    const char* const text = reinterpret_cast<const char*>(frontend::FindOrFallback(key));
    table->show(target, text, 0, 0x8ab83edbu, 0, 0, 5);
}
} // namespace nfs::lua
