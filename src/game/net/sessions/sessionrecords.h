#pragma once
#include <cstddef>
#include "core/original.h"

namespace nfs::net {
// 0x0079BA30 clears 0x35 DWORDs at receiver+0x1C. These text start
// addresses do not prove NUL termination or a consumer's scan bound.
struct SessionRecordPrefix {
    unsigned field_00;
    unsigned char unk_04[8];
    unsigned field_0c;
    unsigned char unk_10[0x14];
    int field_24;
    char field_28;
    unsigned char unk_29[0x23];
    char field_4c;
    unsigned char unk_4d[0x43];
    char field_90;
    unsigned char unk_91[0x43];
};
// 0x0079CA30 clears exactly 0x19D DWORDs at singleton+8. Count loads
// are signed; the indexed records remain unchecked and have no proven limit.
struct RosterRecordPrefix {
    unsigned field_00;
    unsigned char unk_04[0x34];
    char field_38;
    unsigned char unk_39[0x12b];
    unsigned field_164;
    unsigned char unk_168[4];
    int field_16c;
    unsigned char unk_170[0x9c];
    int field_20c;
    unsigned char unk_210[8];
    char field_218;
    unsigned char unk_219[0x45b];
};
struct RosterOwnerPrefix {
    // The name is also used by the pending-argument PostRace wait bridge.
    static RosterOwnerPrefix* Instance() asm("nfs_roster_owner_instance");
    static int CleanupAtExit();
    static void NFS_THISCALL Listen(RosterOwnerPrefix*)
        __attribute__((noipa, force_align_arg_pointer));
    static int NFS_THISCALL Open(RosterOwnerPrefix*)
        __attribute__((noipa, force_align_arg_pointer));
    // Publishes NAME and the fresh selected-profile minimum-size byte.
    static int RequestMinimumSize(RosterOwnerPrefix*, unsigned, unsigned)
        __attribute__((noipa));
    static int NFS_THISCALL RequestMinimumSizeEntry(
        RosterOwnerPrefix*, unsigned, unsigned) __attribute__((naked, noipa));
    // 795EB0 publishes cleared progress bits; no local flags are changed.
    static int RequestClearRaceProgress(RosterOwnerPrefix*, unsigned, unsigned)
        __attribute__((noipa));
    static int NFS_THISCALL RequestClearRaceProgressEntry(
        RosterOwnerPrefix*, unsigned, unsigned) __attribute__((naked, noipa));
    // 795D50 publishes raised bits only when another member has the progress flag.
    static int NFS_THISCALL RequestRaiseRaceProgress(
        RosterOwnerPrefix*, unsigned, unsigned) __attribute__((naked, noipa));
    static int RequestRaceStatistics(RosterOwnerPrefix*, unsigned, unsigned)
        __attribute__((noipa));
    // Native third word is consumed by RET12 but never read.
    static int NFS_THISCALL RequestRaceStatisticsEntry(
        RosterOwnerPrefix*, unsigned, unsigned, unsigned) __attribute__((naked, noipa));

    // Publishes NAME and optionally FORCE; three native stack words, RET12.
    static int NFS_THISCALL PublishListingEntry(RosterOwnerPrefix*, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));

    // Join observes the original caller words after the registry/formatter callbacks.
    static int RequestJoinRoom(RosterOwnerPrefix*, const char*, const char*, unsigned, unsigned)
        __attribute__((noipa));
    static int NFS_THISCALL RequestJoinRoomEntry(RosterOwnerPrefix*, unsigned, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));

    // Room-join reply: first native stack word is unused, S8 is the result,
    // and S12 is this owner; native success may reload S8 after member sync.
    static void CompleteRoomJoin(RosterOwnerPrefix*, void* result);
    static void RoomJoinReplyEntry(void*, void*, RosterOwnerPrefix*)
        __attribute__((naked, noipa));

    unsigned unk_00;
    unsigned unk_04;
    RosterRecordPrefix member_08;

private:
    static bool CanPublishListing(RosterOwnerPrefix*) __attribute__((noipa));
    static int PublishListingIncoming(RosterOwnerPrefix*, char*, const volatile unsigned*, unsigned)
        __attribute__((noipa));
    static void ClearForOpen(RosterOwnerPrefix*);
    static void CompleteRoomJoinIncoming(const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* SynchronizeJoinedRoom(
        RosterRecordPrefix*, const volatile unsigned*, void* result);
    static void CompletePendingRoomJoin(void* result);
};
inline int SessionSignedWord(unsigned bits) {
    int value;
    __builtin_memcpy(&value, &bits, 4);
    return value;
}
static_assert(sizeof(SessionRecordPrefix) == 0xd4);
static_assert(offsetof(SessionRecordPrefix, field_0c) == 0xc);
static_assert(offsetof(SessionRecordPrefix, field_24) == 0x24);
static_assert(offsetof(SessionRecordPrefix, field_28) == 0x28);
static_assert(offsetof(SessionRecordPrefix, field_4c) == 0x4c);
static_assert(offsetof(SessionRecordPrefix, field_90) == 0x90);
static_assert(sizeof(RosterRecordPrefix) == 0x674);
static_assert(offsetof(RosterRecordPrefix, field_38) == 0x38);
static_assert(offsetof(RosterRecordPrefix, field_164) == 0x164);
static_assert(offsetof(RosterRecordPrefix, field_16c) == 0x16c);
static_assert(offsetof(RosterRecordPrefix, field_20c) == 0x20c);
static_assert(offsetof(RosterRecordPrefix, field_218) == 0x218);
static_assert(sizeof(RosterOwnerPrefix) == 0x67c);
static_assert(offsetof(RosterOwnerPrefix, unk_04) == 4);
static_assert(offsetof(RosterOwnerPrefix, member_08) == 8);
}  // namespace nfs::net
