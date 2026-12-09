#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/net/sessions/sessionrecords.h"

namespace nfs::net {
// Fixed receiver fields of 0x0079BA30/0x0079B890 and singleton 0x0079BAC0.
// The 0xD4-byte record shares its first DWORD with the existing scalar view.
struct __attribute__((may_alias)) RegistryRuntimePrefix {
    // Open the room-search channel and clear the preceding answer tree.
    static int NFS_THISCALL OpenRoomSearch(RegistryRuntimePrefix*)
        __attribute__((noipa, force_align_arg_pointer));
    static int NFS_THISCALL PollRaceClock(RegistryRuntimePrefix*)
        __attribute__((noipa, force_align_arg_pointer));
    // Clears an active clock and returns the full reset-message reply.
    static int NFS_THISCALL ResetRaceClock(RegistryRuntimePrefix*)
        __attribute__((naked, noipa));

    // 79C470: TC3/full request identifier, true late public argument cells.
    static int NFS_THISCALL SendRoomSearch(RegistryRuntimePrefix*, void*, void*, void*)
        __attribute__((naked, noipa));

    unsigned char unk_00[4];
    void* field_04;
    unsigned field_08;
    void* field_0c;
    unsigned field_10;
    void* field_14;
    void* field_18;
    union {
        SessionRecordPrefix member_1c;
        struct {
            unsigned field_1c;
            unsigned char unk_20[0xd0];
        };
    };
    unsigned field_f0;
    unsigned field_f4;
    unsigned field_f8;
    unsigned field_fc;
    union { unsigned field_100; unsigned lastChanceDeadline; };
    union { unsigned field_104; unsigned graceDeadline; };
    union { unsigned field_108; unsigned raceClock; };
    union { unsigned char field_10c; unsigned char clockPaused; };
    union { unsigned char field_10d; unsigned char clockDirty; };
    unsigned char unk_10e[2];

private:
    static int SendRoomSearchIncoming(RegistryRuntimePrefix*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static int SubmitRoomSearch(RegistryRuntimePrefix*, char*, const volatile unsigned*)
        __attribute__((naked, noipa));
};
static_assert(offsetof(RegistryRuntimePrefix, field_04) == 4);
static_assert(offsetof(RegistryRuntimePrefix, field_08) == 8);
static_assert(offsetof(RegistryRuntimePrefix, field_0c) == 0xc);
static_assert(offsetof(RegistryRuntimePrefix, field_10) == 0x10);
static_assert(offsetof(RegistryRuntimePrefix, field_14) == 0x14);
static_assert(offsetof(RegistryRuntimePrefix, field_18) == 0x18);
static_assert(offsetof(RegistryRuntimePrefix, field_1c) == 0x1c);
static_assert(offsetof(RegistryRuntimePrefix, field_f0) == 0xf0);
static_assert(offsetof(RegistryRuntimePrefix, field_f4) == 0xf4);
static_assert(offsetof(RegistryRuntimePrefix, field_f8) == 0xf8);
static_assert(offsetof(RegistryRuntimePrefix, field_fc) == 0xfc);
static_assert(offsetof(RegistryRuntimePrefix, field_100) == 0x100);
static_assert(offsetof(RegistryRuntimePrefix, field_104) == 0x104);
static_assert(offsetof(RegistryRuntimePrefix, field_108) == 0x108);
static_assert(offsetof(RegistryRuntimePrefix, field_10c) == 0x10c);
static_assert(offsetof(RegistryRuntimePrefix, field_10d) == 0x10d);
static_assert(sizeof(RegistryRuntimePrefix) == 0x110);
}  // namespace nfs::net

static_assert(offsetof(nfs::net::RegistryRuntimePrefix, member_1c) == 0x1c);
