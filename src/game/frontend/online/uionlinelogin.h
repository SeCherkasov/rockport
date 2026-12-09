#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// UIOnlineLogin, as its methods read it. Offsets are from the bodies at
// 0x00553980; the size is not known (no allocation site read).
struct __attribute__((may_alias)) UIOnlineLogin {
    unsigned char pad_0[0x10];
    void* packageName;
    unsigned char pad_14[0x18];
    unsigned field_2c;
    void* field_30;
    unsigned char pad_34[0x8];
    unsigned char field_3c;

    // Native callbacks borrow their original argument homes across providers.
    static unsigned __attribute__((naked, noipa)) ConnectionReply(unsigned code, UIOnlineLogin*);
    static unsigned __attribute__((naked, noipa)) CancelConnection(unsigned mode);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) FinishConnection();

    // One native no-stack-word thiscall step; its physical EAX is retained.
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        ProcessLobbyLogin(UIOnlineLogin*);

private:
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        NegotiateLobby(UIOnlineLogin*, void* chat, unsigned phase, void* flow);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        CompleteLobbyNegotiation(UIOnlineLogin*, void* chat);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        HandleLobbyAnswer(UIOnlineLogin*, void* chat);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ResolveNameConflict(UIOnlineLogin*, void* flow);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ShowLobbyFailure(UIOnlineLogin*, void* record, unsigned index);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) ProcessConnectionReply(volatile unsigned* incoming);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) ProcessCancellation(const volatile unsigned* mode);
    static unsigned __attribute__((noipa, force_align_arg_pointer)) PublishStoppedConnection(unsigned reason);
};

static_assert(offsetof(UIOnlineLogin, packageName) == 0x10);
static_assert(offsetof(UIOnlineLogin, field_2c) == 0x2c);
static_assert(offsetof(UIOnlineLogin, field_30) == 0x30);
static_assert(offsetof(UIOnlineLogin, field_3c) == 0x3c);

}  // namespace nfs::frontend
