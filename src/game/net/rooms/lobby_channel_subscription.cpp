#include "game/net/rooms/lobby_channel_subscription.h"
#include "game/runtime/exit_registry.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/session_channel_slots.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"

namespace nfs::sweep49 {
void* Take_844a50(void* session, int index, void* callback, void* context);
}

namespace nfs::net {
namespace {

LobbyChannelSubscription* Storage() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<LobbyChannelSubscription*>(0x009B93E4u);
#else
    return &lobbyChannelSubscriptionStorage.subscription;
#endif
}
void* ChannelTable(LobbyCore* owner) {
    return *reinterpret_cast<void* volatile*>(&owner->field_38);
}

// The getter runs with the two pending drain words already on the stack.
// DrainNative receives these same cells, preceded by the fresh table word.
unsigned DrainSubscription(void* channel) {
    unsigned reply;
    asm volatile(
        "push %[channel]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[global]\n\t"
        "mov 0x38(%%eax),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[drain]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12"
        : "=a"(reply)
        : [channel] "r"(channel), [global] "i"(&LobbyCore::Global),
          [drain] "i"(&SessionChannelSlots::DrainNative)
        : "ecx", "edx", "memory", "cc");
    return reply;
}

// The callback/context/index words precede the getter just as in 798EC0.
void* TakeSubscription(LobbyChannelSubscription* self) {
    void* channel;
    asm volatile(
        "push %[self]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %[notify]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[global]\n\t"
        "mov 0x38(%%eax),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[take]\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16"
        : "=a"(channel)
        : [self] "r"(self),
          [notify] "i"(&LobbyChannelSubscription::NotifyEntry),
          [global] "i"(&LobbyCore::Global),
          [take] "i"(&::nfs::sweep49::Take_844a50)
        : "ecx", "edx", "memory", "cc");
    return channel;
}

}  // namespace

LobbyChannelSubscription* LobbyChannelSubscription::Global() {
    auto* const guard = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009B9414));
    if ((*reinterpret_cast<volatile unsigned char*>(guard) & 1u) == 0) {
        *guard = *guard | 1u;
        LobbyChannelSubscription* const self = Storage();
        self->channel = nullptr;
        self->callback = nullptr;
        self->context = nullptr;
        self->unk_0c = 0;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            reinterpret_cast<void (*)()>(&DestroyGlobal));
    }
    return Storage();
}

unsigned NFS_THISCALL LobbyChannelSubscription::Close(LobbyChannelSubscription* self) {
    LobbyCore* const owner = LobbyCore::Global();
    unsigned reply = reinterpret_cast<unsigned>(owner);
    if (ChannelTable(owner) != nullptr) {
        void* const channel = self->channel;
        reply = reinterpret_cast<unsigned>(channel);
        if (channel != nullptr) {
            reply = DrainSubscription(channel);
            self->channel = nullptr;
        }
    }
    self->callback = nullptr;
    self->context = nullptr;
    self->unk_0c = 0;
    return reply;
}

unsigned LobbyChannelSubscription::DestroyGlobal() {
    // Exit must not invoke the guarded singleton initializer again.
    return Close(Storage());
}

int NFS_THISCALL LobbyChannelSubscription::Open(LobbyChannelSubscription* self) {
    if (self->channel != nullptr) return 0;
    if (ChannelTable(LobbyCore::Global()) == nullptr) return -1;
    void* const channel = TakeSubscription(self);
    self->channel = channel;
    if (channel != nullptr) return 0;
    Close(self);
    return -1;
}

unsigned LobbyChannelSubscription::NotifyEntry(void*, void*, LobbyChannelSubscription*) {
    asm volatile(
        "mov 12(%esp),%ecx\n\t"
        "mov 4(%ecx),%eax\n\t"
        "test %eax,%eax\n\t"
        "jz 1f\n\t"
        "mov 8(%ecx),%ecx\n\t"
        "push %ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *%eax\n\t"
        "pop %ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
        "1: ret");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079a6d0, nfs::net::LobbyChannelSubscription::Global);
NFS_DIAGNOSTIC_CODE(0x0079a6d0, nfs::net::LobbyChannelSubscription::Global);
NFS_BIND_CODE(0x0088f070, nfs::net::LobbyChannelSubscription::DestroyGlobal);
NFS_DIAGNOSTIC_CODE(0x0088f070, nfs::net::LobbyChannelSubscription::DestroyGlobal);
NFS_BIND_CODE(0x00796590, nfs::net::LobbyChannelSubscription::Close);
NFS_DIAGNOSTIC_CODE(0x00796590, nfs::net::LobbyChannelSubscription::Close);
NFS_BIND_CODE(0x00798ec0, nfs::net::LobbyChannelSubscription::Open);
NFS_DIAGNOSTIC_CODE(0x00798ec0, nfs::net::LobbyChannelSubscription::Open);
NFS_BIND_CODE(0x0078e570, nfs::net::LobbyChannelSubscription::NotifyEntry);
NFS_DIAGNOSTIC_CODE(0x0078e570, nfs::net::LobbyChannelSubscription::NotifyEntry);
