#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::message {

// Borrowed 20-byte MNotifyOnlineRaceOver record. No allocator is implied.
struct __attribute__((may_alias)) OnlineRaceOverMessage {
    volatile unsigned identifier;
    volatile unsigned unk_04;
    volatile unsigned bytes;
    volatile unsigned unk_0c;
    volatile unsigned char kind;
    unsigned char unk_11[3];

    OnlineRaceOverMessage* Initialize(unsigned char kind);
    static OnlineRaceOverMessage* NFS_THISCALL ConstructEntry(
        OnlineRaceOverMessage*, unsigned) __attribute__((naked, noipa));

private:
    static OnlineRaceOverMessage* ConstructBorrowed(OnlineRaceOverMessage*,
        volatile unsigned*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(OnlineRaceOverMessage, bytes) == 8);
static_assert(offsetof(OnlineRaceOverMessage, kind) == 0x10);
static_assert(sizeof(OnlineRaceOverMessage) == 0x14);

} // namespace nfs::message
