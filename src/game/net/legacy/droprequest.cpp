#include "game/net/sessions/pending_request.h"
#include "game/memory/runtime_memory.h"
#include "game/net/rooms/lobbycore.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// DropRequest, EA library unit 01.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007964D0, 70 bytes. Drops the pending request +0x40 of the session
// singleton (0x00794F80): its callback +0x18, when set, is told `result`
// with its context +0x1C (cdecl); the request (re-read) is released
// (0x0078FBC0, thiscall) and freed (0x00652B00, cdecl) and the slot
// cleared. The first word is not read. Cdecl, `ret`.
using Callback7964d0Fn = void(unsigned result, void* context);

void DropRequest_7964d0(unsigned /*unused*/, unsigned result) {
    void* const session = ::nfs::net::LobbyCore::Global();
    void* const pending = At<void*>(session, 0x40);
    if (pending == nullptr) {
        return;
    }
    Callback7964d0Fn* const callback = At<Callback7964d0Fn*>(pending, 0x18);
    if (callback != nullptr) {
        callback(result, At<void*>(pending, 0x1c));
    }
    void* const request = At<void*>(session, 0x40);
    if (request != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(request);
        ::nfs::memory::runtime::Release(request);
    }
    At<void*>(session, 0x40) = nullptr;
}

}  // namespace nfs::net


NFS_BIND_CODE(0x007964d0, nfs::net::DropRequest_7964d0);
NFS_DIAGNOSTIC_CODE(0x007964d0, nfs::net::DropRequest_7964d0);
