#pragma once
#include "core/original.h"

namespace nfs::message { struct ActionQueue; }

namespace nfs::frontend {

// Borrowed channel-pointer prefix. Only slot zero is part of the observed
// prefix; indexed operations retain the original unchecked addressing.
struct __attribute__((may_alias)) ActionQueueChannels {
    message::ActionQueue* first;

    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Drain(ActionQueueChannels* self);
    // The flag is a physical word whose low byte is read after SetEnabled.
    static void NFS_THISCALL __attribute__((naked, noipa))
        Reset(ActionQueueChannels* self, unsigned index, unsigned resetWord);
    static unsigned char NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer))
        ActiveDevice(ActionQueueChannels* self, unsigned index);
    static bool NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        IsEnabled(ActionQueueChannels* self, unsigned index);

private:
    message::ActionQueue* QueueAt(unsigned index) const;
    static void __attribute__((noipa, force_align_arg_pointer))
        ResetFromCells(ActionQueueChannels* self, unsigned heldIndex,
                       const volatile unsigned char* originalFlag);
};
static_assert(__builtin_offsetof(ActionQueueChannels, first) == 0);
static_assert(sizeof(ActionQueueChannels) == 4);  // Prefix only, not table size.

}  // namespace nfs::frontend
