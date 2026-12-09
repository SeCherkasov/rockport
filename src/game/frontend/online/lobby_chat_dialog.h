#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// Online chat dialog published by 0x557DC0 with table 0x0089E2B8.
// The factory allocates 0x1370 bytes; this view retains the proven fields and
// gaps without assigning meanings to the remaining storage.
struct LobbyChatDialog {
    static LobbyChatDialog* Create(void* owner)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static LobbyChatDialog* NFS_THISCALL Construct(LobbyChatDialog* self, void* owner)
        __attribute__((force_align_arg_pointer));

    unsigned field_0;
    unsigned char pad_4[0x28];
    unsigned field_2c;
    unsigned char field_30;
    unsigned char field_31;
    unsigned char pad_32[0xe];
    unsigned char field_40;
    unsigned char pad_41[0x10f];
    int field_150;
    unsigned char pad_154[0x1000];
    void* field_1154;
    void* field_1158;
    unsigned char pad_115c[0x4];
    unsigned field_1160;
    unsigned char pad_1164[0x208];
    unsigned char field_136c;

    static void NFS_THISCALL HandleMessage(LobbyChatDialog* self, unsigned key,
        unsigned first, unsigned second, unsigned third)
        __attribute__((force_align_arg_pointer));

    static int NFS_THISCALL FitMessageCharacters(LobbyChatDialog* self, const char* text)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL AppendWrappedMessage(LobbyChatDialog* self, char* text)
        __attribute__((force_align_arg_pointer));

    static void NFS_THISCALL AppendMessageLine(LobbyChatDialog* self,
        const char* text, int count) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL BuildMessageOptionList(LobbyChatDialog* self)
        __attribute__((force_align_arg_pointer));

private:
    struct Creation;
    static LobbyChatDialog* CreateBorrowed(void* const volatile* owner)
        __attribute__((noipa, force_align_arg_pointer));
    void CancelPendingSelection();
    void SettleNavigation();
    void EnterNamedRecord();
};
static_assert(offsetof(LobbyChatDialog, field_0) == 0x0);
static_assert(offsetof(LobbyChatDialog, field_2c) == 0x2c);
static_assert(offsetof(LobbyChatDialog, field_30) == 0x30);
static_assert(offsetof(LobbyChatDialog, field_31) == 0x31);
static_assert(offsetof(LobbyChatDialog, field_40) == 0x40);
static_assert(offsetof(LobbyChatDialog, field_150) == 0x150);
static_assert(offsetof(LobbyChatDialog, field_1154) == 0x1154);
static_assert(offsetof(LobbyChatDialog, field_1158) == 0x1158);
static_assert(offsetof(LobbyChatDialog, field_1160) == 0x1160);
static_assert(offsetof(LobbyChatDialog, field_136c) == 0x136c);

}  // namespace nfs::frontend
