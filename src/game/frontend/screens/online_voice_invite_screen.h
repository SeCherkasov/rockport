#pragma once

#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {
// Native debug-name uiOnlineVoiceInvite. Observed prefix, not a full-size claim.
struct __attribute__((may_alias)) OnlineVoiceInviteScreen {
    BaseScreen base;
    unsigned unk_2c;
    unsigned char unk_30;
    unsigned char unk_31;
    unsigned char unk_32[2];
    void* recipientSlot;
    unsigned char unk_38;
    unsigned char unk_39;
    unsigned char unk_3a[2];
    unsigned unk_3c;
    unsigned unk_40;

    static OnlineVoiceInviteScreen* __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Create(void* setup);
    OnlineVoiceInviteScreen* __attribute__((force_align_arg_pointer)) Initialize(void* setup);
    static OnlineVoiceInviteScreen* NFS_THISCALL InitializeStorage(
        OnlineVoiceInviteScreen* self, void* setup) __attribute__((noipa,
            force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    unsigned __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Destroy();
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) DestroyStorage(OnlineVoiceInviteScreen* self);
    static OnlineVoiceInviteScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) DeleteStorage(OnlineVoiceInviteScreen* self, unsigned flags);
private:
    static OnlineVoiceInviteScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteBorrowed(OnlineVoiceInviteScreen* self, const volatile unsigned char* flags);
    struct Creation;
    struct Construction;
    static void __attribute__((noipa, force_align_arg_pointer)) InitializeOperation(void*);
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseConstruction(void*);
    static OnlineVoiceInviteScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) ConstructAllocation(void*);
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseAllocation(void*);
};
static_assert(offsetof(OnlineVoiceInviteScreen, unk_2c) == 0x2c);
static_assert(offsetof(OnlineVoiceInviteScreen, unk_30) == 0x30);
static_assert(offsetof(OnlineVoiceInviteScreen, unk_31) == 0x31);
static_assert(offsetof(OnlineVoiceInviteScreen, recipientSlot) == 0x34);
static_assert(offsetof(OnlineVoiceInviteScreen, unk_38) == 0x38);
static_assert(offsetof(OnlineVoiceInviteScreen, unk_39) == 0x39);
static_assert(offsetof(OnlineVoiceInviteScreen, unk_3c) == 0x3c);
static_assert(offsetof(OnlineVoiceInviteScreen, unk_40) == 0x40);
}  // namespace nfs::frontend
