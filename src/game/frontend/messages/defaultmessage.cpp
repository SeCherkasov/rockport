#include "game/net/sessions/online_manager_storage.h"
#include "game/runtime/flow/manager.h"
#include "game/net/sessions/onlinesessionprefix.h"
#include "game/net/sessions/session_ring_owner.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void* self);;
using Pending_735620Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
}  // namespace nfs::net
namespace nfs::race {
}  // namespace nfs::race



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00512520. Cdecl, no arguments: the message hash the in-game dialog of
// 0x00549460 stands for when it was given none. Mode 3 of the service at
// 0x009B42A4 has its own; mode 1, or a service that is not up (0x0078B010),
// and a session at 0x009B0FA0 that is neither pending (0x00735620) nor in
// mode 6 at 0x00925E90, choose by bit 6 of the flags at +0x12C of the object
// behind 0x0091CF90. Otherwise the session's answer from 0x00735640 decides,
// and when its first word is set the flag bit chooses the fallback too. Each
// pair is written in the original as `neg al; sbb; and; add`.
using ServiceModeFn = int NFS_THISCALL(void* self);
// 0x00735620 answers with the body's type; the other seats keep theirs.
using ServiceFlag735620Fn = unsigned NFS_THISCALL (void* self);
using ServiceFlagFn = bool NFS_THISCALL(void* self);

unsigned DefaultMessage_512520() {
    void* const service = reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress());
    void* const session = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    const int mode = ::nfs::Named<ServiceModeFn>(&::nfs::net::Availability_78b260)(service);
    if (mode == 3) {
        return 0x64953698u;
    }
    // Read on the paths that need it only, as the original does.
    const auto flagged = [] {
        return ((At<unsigned>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) >> 6) &
                1u) != 0u;
    };
    if (mode == 1 || !net::RetailOnlineReady(static_cast<net::OnlineSessionRuntimePrefix*>(service))) {
        return flagged() ? 0xa2717c2au : 0xef6e7cdbu;
    }
    if (!::nfs::Named<::nfs::race::Pending_735620Fn>(&::nfs::race::Pending_735620)(session) &&
        Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
        return flagged() ? 0xa2717c2au : 0x2177c024u;
    }
    if (NFS_OBJ(onlineManagerStorage, .field_00) == 0u) {
        return CodeAt<ServiceFlagFn>(0x00735640u)(session) ? 0xde126e0bu
                                                           : 0xf68289c6u;
    }
    const bool flag = flagged();
    if (CodeAt<ServiceFlagFn>(0x00735640u)(session)) {
        return 0x17aaef8bu;
    }
    return flag ? 0xef7cee30u : 0x1754f68au;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00512520, nfs::frontend::DefaultMessage_512520);
NFS_DIAGNOSTIC_CODE(0x00512520, nfs::frontend::DefaultMessage_512520);
