#pragma once

#include <cstddef>
#include "game/net/sessions/sessionrecords.h"

namespace nfs::frontend {

// LobbyGameSessions, as its methods read it. Offsets are from the bodies at
// 0x0078BCC0, 0x00790970, 0x0079EB70, 0x0078BE70 and 0x00798800; `this` is
// the object itself in each (the object 0x0078BCC0 answers is passed on in
// ecx unchanged, e.g. `mov ecx,esi` before 0x0078BE70 at 0x0079093D). The
// word at +0x1C is compared with -1 as a signed word by 0x0078BDA0,
// 0x00790970, 0x0079EB70 and 0x00798800, which keep At<int> for it. The size
// is not known.
struct __attribute__((may_alias)) LobbyGameSessions {
    unsigned char pad_0[0xc];
    void* field_c;
    void* field_10;
    void* field_14;
    void* field_18;
    union {
        ::nfs::net::SessionRecordPrefix member_1c;
        struct {
            unsigned field_1c;
            unsigned char pad_20[0x8];
            unsigned field_28;
            unsigned char pad_2c[0x14];
            int field_40;
            unsigned char pad_44[0xac];
        };
    };
    unsigned char unk_f0[0x10];
    int field_100;
    int field_104;
    int field_108;
    unsigned char field_10c;
    unsigned char field_10d;

    // 79EB70: TC3/full request identifier, true late public argument cells.
    static int NFS_THISCALL SendRoomCreate(LobbyGameSessions*, const char*, void*, void*)
        __attribute__((naked, noipa));

    // Publish changed room metadata, then refresh its minimum-size key.
    unsigned PublishDetails(unsigned forceBits) __attribute__((noipa));
    static unsigned NFS_THISCALL PublishDetailsEntry(LobbyGameSessions*, unsigned)
        __attribute__((naked, noipa));

    // Sends the tagged request for the current identity and returns its full handle.
    static int NFS_THISCALL PostTaggedRequestEntry(LobbyGameSessions*, unsigned, unsigned)
        __attribute__((naked, noipa));

private:
    static int PostTaggedRequestIncoming(LobbyGameSessions*, char*, char*, const volatile unsigned*)
        __attribute__((noipa));
    static int SendRoomCreateIncoming(LobbyGameSessions*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void FormatGeneratedRoomName(char*, const volatile unsigned*, unsigned)
        __attribute__((naked, noipa));
    static void* TakeCreationChannel(LobbyGameSessions*) __attribute__((naked, noipa));
    static int SubmitRoomCreate(LobbyGameSessions*, char*, const volatile unsigned*)
        __attribute__((naked, noipa));
    struct DetailsPublication;
    void CollectPublication(DetailsPublication&, const volatile unsigned*, unsigned*);
    bool PublicationChanged(const DetailsPublication&, unsigned flags, unsigned forceByte);
    void QueuePublication(DetailsPublication&, unsigned flags);
    static unsigned PublishDetailsIncoming(LobbyGameSessions*, DetailsPublication*,
        const volatile unsigned*) __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(LobbyGameSessions, field_c) == 0xc);
static_assert(offsetof(LobbyGameSessions, field_10) == 0x10);
static_assert(offsetof(LobbyGameSessions, field_14) == 0x14);
static_assert(offsetof(LobbyGameSessions, field_18) == 0x18);
static_assert(offsetof(LobbyGameSessions, field_1c) == 0x1c);
static_assert(offsetof(LobbyGameSessions, field_28) == 0x28);
static_assert(offsetof(LobbyGameSessions, field_40) == 0x40);
static_assert(offsetof(LobbyGameSessions, field_100) == 0x100);
static_assert(offsetof(LobbyGameSessions, field_104) == 0x104);
static_assert(offsetof(LobbyGameSessions, field_108) == 0x108);
static_assert(offsetof(LobbyGameSessions, field_10c) == 0x10c);
static_assert(offsetof(LobbyGameSessions, field_10d) == 0x10d);

}  // namespace nfs::frontend

static_assert(offsetof(nfs::frontend::LobbyGameSessions, member_1c) == 0x1c);
