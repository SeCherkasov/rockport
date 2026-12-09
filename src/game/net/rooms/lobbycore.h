#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/stl/lists/listlink.h"

namespace nfs::net {

struct RoomRequestDescription;
class SessionRequestQueue;

// LobbyCore, as its methods read it. Offsets are from the bodies at
// 0x00793460, 0x007948A0; the size is not known.
struct LobbyCore {
    ::nfs::stl::ListLinkPrefix links_00[6];
    ::nfs::stl::ListLinkPrefix links_30;
    void* field_38;
    void* field_3c;
    void* field_40;
    using LoginCancel = unsigned(unsigned);
    LoginCancel* loginCancel;
    void* loginCancelContext;
    unsigned char field_4c;
    unsigned char field_4d;
    unsigned char field_4e;
    unsigned char pad_4f[0x21];
    unsigned char field_70;
    unsigned char field_71;

    static LobbyCore* __attribute__((noipa, force_align_arg_pointer)) Global();
    // Native cdecl2 callback: S4 is unused, S8 is read after Global/context.
    static void CompletePendingRequest(void* unused, void* result)
        __attribute__((noipa, force_align_arg_pointer));
    static LobbyCore* NFS_THISCALL Construct(LobbyCore* self);
    static LoginCancel* NFS_THISCALL SetLoginCancellation(
        LobbyCore* self, LoginCancel* callback, void* context)
        __attribute__((naked, noipa));
    static SessionRequestQueue* NFS_THISCALL RequestQueue(const LobbyCore* self)
        __attribute__((noipa));
    // Build protocol fields, start the query and publish its three handlers.
    static int NFS_THISCALL StartQueryService(LobbyCore* self)
        __attribute__((noipa, force_align_arg_pointer));
    // Builds and queues a player report; native ECX is an unused service word.
    static int PostPlayerReport(void*, const char*, unsigned, void*, void*)
        __attribute__((noipa));
    static int NFS_THISCALL PostPlayerReportEntry(void*, const char*, unsigned, void*, void*)
        __attribute__((naked, noipa));
    static int NFS_THISCALL PostRoomRequest(void* replyContext,
        const RoomRequestDescription*, unsigned first, unsigned second)
        __attribute__((naked, noipa));
    static int ReportRaceRank(LobbyCore*, unsigned, unsigned) __attribute__((noipa));
    // Native ECX is unused; the request is queued on Global().
    static int RequestPersona(void* unusedReceiver, const char*, const char*, unsigned, unsigned)
        __attribute__((noipa));
    static int NFS_THISCALL RequestPersonaEntry(void*, unsigned, unsigned, unsigned, unsigned)
        __attribute__((naked, noipa));
    static int NFS_THISCALL ReportRaceRankEntry(LobbyCore*, unsigned, unsigned)
        __attribute__((naked, noipa));
    static void NFS_THISCALL Destroy(LobbyCore* self);
    static void __attribute__((force_align_arg_pointer)) DestroyGlobal();

    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        ServiceRequests(LobbyCore* self);
    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        ClearRequests(LobbyCore* self);

    static void NFS_THISCALL __attribute__((force_align_arg_pointer))
        CancelRequest(LobbyCore* self, int id);

    // Native ECX is unused; two stack words, full formatter reply, RET8.
    static int NFS_THISCALL __attribute__((force_align_arg_pointer))
        FormatPresence(void* unusedReceiver, char* text, int capacity);

private:
    static int PostRoomRequestIncoming(void* replyContext, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void DisposeRequest(void* node);
    static void SubmitQueuedRequest(LobbyCore* self);
    static void ReleaseCurrentRequest(LobbyCore* self);
    static void DrainQueuedRequests(LobbyCore* self);
};
static_assert(offsetof(LobbyCore, field_38) == 0x38);
static_assert(offsetof(LobbyCore, field_3c) == 0x3c);
static_assert(offsetof(LobbyCore, field_40) == 0x40);
static_assert(offsetof(LobbyCore, loginCancel) == 0x44);
static_assert(offsetof(LobbyCore, loginCancelContext) == 0x48);
static_assert(offsetof(LobbyCore, field_4c) == 0x4c);
static_assert(offsetof(LobbyCore, field_4d) == 0x4d);
static_assert(offsetof(LobbyCore, field_70) == 0x70);
static_assert(offsetof(LobbyCore, field_71) == 0x71);
static_assert(sizeof(LobbyCore) == 0x74);

}  // namespace nfs::net

static_assert(offsetof(nfs::net::LobbyCore, links_30) == 0x30);
static_assert(offsetof(nfs::net::LobbyCore, field_4e) == 0x4e);
