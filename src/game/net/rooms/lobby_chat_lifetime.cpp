#include "game/net/rooms/lobbychat.h"

#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::net {
void NFS_THISCALL DrainNodeList_7983d0(void*);
template<unsigned Destructor> void NFS_THISCALL ClearAndFree(void*);
}

namespace nfs::net {
namespace {
// The singleton constructor and the two native funclets prove these sentinels;
// this view makes no claim about the complete LobbyChat allocation.
struct __attribute__((may_alias)) LifetimePrefix {
    unsigned char unk_00[8];
    LobbyChat::Ring ring08;
    LobbyChat::Ring ring10;
};
static_assert(offsetof(LifetimePrefix, ring08) == 8);
static_assert(offsetof(LifetimePrefix, ring10) == 0x10);

__attribute__((naked, noipa))
unsigned NFS_THISCALL DrainNodesReply(LobbyChat*) {
    // The existing void provider's entire physical reply crosses this boundary.
    asm volatile("jmp %P0" : : "i"(&DrainNodeList_7983d0) : "memory");
}

__attribute__((naked, noipa))
unsigned DrainRingReply(LobbyChat::Ring*, unsigned) {
    // An empty native ring leaves EAX alone. Reload the preceding provider's
    // reply only after setting ECX, so address preparation cannot replace it.
    asm volatile("movl 4(%%esp),%%ecx\n\tmovl 8(%%esp),%%eax\n\tjmp %P0"
        : : "i"(&ClearAndFree<0x00790750u>) : "memory");
}

struct ChatLifetime {
    LobbyChat* self;
    volatile int stage = -1;
    unsigned reply;
};

void UnwindChat(void*);

void ReleaseNextRing(void* payload) {
    auto& lifetime = *static_cast<ChatLifetime*>(payload);
    auto& storage = *reinterpret_cast<LifetimePrefix*>(lifetime.self);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) {
        ClearAndFree<0x00790750u>(&storage.ring10);
    } else if (stage == 0) {
        ClearAndFree<0x00790750u>(&storage.ring08);
    }
}

void UnwindChat(void* payload) {
    auto& lifetime = *static_cast<ChatLifetime*>(payload);
    while (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseNextRing, UnwindChat, payload);
    }
}

void DestroyChat(void* payload) {
    auto& lifetime = *static_cast<ChatLifetime*>(payload);
    auto& storage = *reinterpret_cast<LifetimePrefix*>(lifetime.self);
    // Native799E7D keeps state1 through all three normal calls; no member
    // state is retired between the normal ring drains.
    lifetime.stage = 1;
    unsigned reply = DrainNodesReply(lifetime.self);
    reply = DrainRingReply(&storage.ring10, reply);
    lifetime.reply = DrainRingReply(&storage.ring08, reply);
    lifetime.stage = -1;
}
}  // namespace

unsigned LobbyChat::Destroy() {
    ChatLifetime lifetime{this};
    platform::RunWithRuntimeCleanup(DestroyChat, UnwindChat, &lifetime);
    return lifetime.reply;
}

unsigned NFS_THISCALL LobbyChat::DestroyEntry(LobbyChat* self) {
    return self->Destroy();
}

unsigned LobbyChat::DestroyGlobal() {
    // Exit uses static storage directly; it never invokes the guarded getter.
    return reinterpret_cast<LobbyChat*>(NFS_AT(bss_009B9418))->Destroy();
}
}  // namespace nfs::net

NFS_BIND_CODE(0x00799e60, nfs::net::LobbyChat::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00799e60, nfs::net::LobbyChat::DestroyEntry);
NFS_BIND_CODE(0x0088f0c0, nfs::net::LobbyChat::DestroyGlobal);
NFS_DIAGNOSTIC_CODE(0x0088f0c0, nfs::net::LobbyChat::DestroyGlobal);
