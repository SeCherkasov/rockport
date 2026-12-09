#include "game/net/sessions/runtime_storage.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/accounts/persona_record_cache.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void InvertRigidTransformInPlace(void* matrix);
}  // namespace nfs::math
namespace nfs::net {
void* NFS_THISCALL Entry_78c380(void* self, int index);
void* Refresh_83f560(void* link);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13
namespace nfs::dead {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0078B2C0: ticks since the epoch; ecx is set to 0x009B42A4 at both
// sites and never read.
using Ticks7358b0Fn = unsigned NFS_THISCALL(void* clock);
// 0x0079BAC0 and 0x0079F090: singleton getters, cdecl, no arguments.
using Singleton7358b0Fn = void*();
// 0x0078C380: thiscall, `ret 0x4`, the player by index.
using Player7358b0Fn = void* NFS_THISCALL(void* core, int index);
// 0x0083F560: cdecl, one word.
using Status7358b0Fn = void*(void* link);

}  // namespace

// 0x007358B0, 175 bytes. Once a frame from the main loop: when more than
// 100 ticks have passed since +0x1C (unsigned) the flag byte +0x1A is set
// (the clock read a second time for nothing when it was clear), otherwise
// cleared. Then the latency: 0 when 0x009B416C is set, the link status's
// +0x0C when player 0 exists and its +0x88 is 3 (each question asked of a
// fresh fetch, 0x00735922), else -1; the singleton 0x0079BAC0 is fetched
// and 0x0079A150 takes it. The original pushes the latency before the
// singleton call. thiscall, bare `ret`.
void NFS_THISCALL UpdateLatency_7358b0(void* self) {
    auto* const obj = static_cast<::nfs::net::OnlineManager*>(self);
    void* const clock = reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress());
    if (::nfs::CodeAt<Ticks7358b0Fn>(0x0078b2c0u)(clock) -
            At<unsigned>(self, 0x1cu) >
        0x64u) {
        if (obj->field_1a == 0) {
            ::nfs::CodeAt<Ticks7358b0Fn>(0x0078b2c0u)(clock);
        }
        obj->field_1a = 1;
    } else {
        obj->field_1a = 0;
    }
    int latency = -1;
    if (Global<int>(NFS_AT(networkServerMode)) != 0) {
        latency = 0;
    } else if (::nfs::Named<Player7358b0Fn>(&::nfs::net::Entry_78c380)(
                   ::nfs::net::ReportingRuntime::Global(), 0) !=
                   nullptr &&
               At<int>(::nfs::Named<Player7358b0Fn>(&::nfs::net::Entry_78c380)(
                           ::nfs::net::ReportingRuntime::Global(),
                           0),
                       0x88u) == 3) {
        void* const player = ::nfs::Named<Player7358b0Fn>(&::nfs::net::Entry_78c380)(
            ::nfs::net::ReportingRuntime::Global(), 0);
        latency = At<int>(::nfs::Named<Status7358b0Fn>(&::nfs::net::Refresh_83f560)(
                              At<void*>(player, 0x9cu)),
                          0xcu);
    }
    ::nfs::Named<Singleton7358b0Fn>(&::nfs::sweep13::GetSingleton_79bac0)();
    ::nfs::net::PersonaRecordCache::PublishLatencyLocked(latency);
}

// 0x005C8CC0 OrthoInverse: cdecl, inverts the matrix in place.
using OrthoInverse7631a0Fn = void(void* matrix);

}  // namespace nfs::dead

NFS_BIND_CODE(0x007358b0, nfs::dead::UpdateLatency_7358b0);
NFS_DIAGNOSTIC_CODE(0x007358b0, nfs::dead::UpdateLatency_7358b0);
