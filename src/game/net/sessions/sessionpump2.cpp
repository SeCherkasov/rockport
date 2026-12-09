#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/state_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void SendRound_793be0();
}  // namespace nfs::net



// More entry points that pick the browser half or the session half of the
// network library by the counts at 0x009B41FC and 0x009B4220, next to
// net/sessionpump.cpp. Every callee here is cdecl with a plain `ret`.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Step794160Fn = void();
using Payload7a1090Fn = void(const void* payload);

}  // namespace

// 0x00794160, 15 bytes. A tail jump to 0x00793BE0 (net/sendround.cpp, no
// arguments) when the count at 0x009B41FC is above zero. cdecl, no
// arguments, `ret`.
void SendRound_794160() {
    if (Global<int>(NFS_AT(bss_009B41FC)) > 0) {
        ::nfs::Named<Step794160Fn>(&::nfs::net::SendRound_793be0)();
    }
}

// 0x007A1010, 25 bytes. With the count at 0x009B4220 above zero,
// 0x007A0060 (net/publishcount.cpp) with 4; otherwise a tail jump to
// 0x00793E40 (net/telemetry.cpp, no arguments). cdecl, no arguments,
// `ret`.
void Publish_7a1010() {
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        PublishSessionCount(4);
        return;
    }
    ::nfs::CodeAt<Step794160Fn>(0x00793e40u)();
}

// 0x007A1030, 29 bytes. With the count at 0x009B4220 above zero,
// 0x007A0060 with 5; otherwise 0x00792230 (net/sendstate.cpp) with 6.
// cdecl, no arguments, `ret`.
void Publish_7a1030() {
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        PublishSessionCount(5);
        return;
    }
    PublishBrowserState(6);
}

// 0x007A1090, 19 bytes (0x007A0A80 or 0x00793F50, net/streamfragments.cpp),
// and 0x007A10C0, 19 bytes (0x007A0B50, net/publishpayload.cpp, or
// 0x00794020, net/sendround.cpp). A tail jump to the session poster when
// the count at 0x009B4220 is above zero, else to the browser poster; the
// one stack word goes on untouched. cdecl, one word, `ret`.
template <unsigned SessionAt, unsigned BrowserAt>
void Post_7a1090(const void* payload) {
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        ::nfs::CodeAt<Payload7a1090Fn>(SessionAt)(payload);
        return;
    }
    ::nfs::CodeAt<Payload7a1090Fn>(BrowserAt)(payload);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00794160, nfs::net::SendRound_794160);
NFS_DIAGNOSTIC_CODE(0x00794160, nfs::net::SendRound_794160);
NFS_BIND_CODE(0x007a1010, nfs::net::Publish_7a1010);
NFS_DIAGNOSTIC_CODE(0x007a1010, nfs::net::Publish_7a1010);
NFS_BIND_CODE(0x007a1030, nfs::net::Publish_7a1030);
NFS_DIAGNOSTIC_CODE(0x007a1030, nfs::net::Publish_7a1030);
NFS_BIND_CODE(0x007a1090,
            nfs::net::Post_7a1090<0x007a0a80u, 0x00793f50u>);
NFS_DIAGNOSTIC_CODE(0x007a1090,
            nfs::net::Post_7a1090<0x007a0a80u, 0x00793f50u>);
NFS_BIND_CODE(0x007a10c0,
            nfs::net::Post_7a1090<0x007a0b50u, 0x00794020u>);
NFS_DIAGNOSTIC_CODE(0x007a10c0,
            nfs::net::Post_7a1090<0x007a0b50u, 0x00794020u>);
