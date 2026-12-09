#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/state_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void SendAll_7a09e0(void* source);
}  // namespace nfs::net



// Online or offline by the word at 0x009B4220; called from
// frontend/hubstate.cpp and frontend/emitstateblock.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00793ED0 (net/telemetry.cpp): cdecl, nothing on the stack.
using Publish7a1050Fn = void();
// 0x007A09E0 (net/sendall.cpp) and 0x00794CF0 (net/drain.cpp):
// cdecl, one word each.
using Stream7a1070Fn = void(void* stream);

}  // namespace

// 0x007A1050, 25 bytes. With the word at 0x009B4220 above zero publishes
// the count 3 (0x007A0060), otherwise tail-jumps to 0x00793ED0. Cdecl,
// nothing on the stack, bare `ret`.
void Publish_7a1050() {
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        ::nfs::net::PublishSessionCount(3);
        return;
    }
    ::nfs::CodeAt<Publish7a1050Fn>(0x00793ed0u)();
}

// 0x007A1070, 19 bytes. With the word at 0x009B4220 above zero tail-jumps
// to 0x007A09E0, otherwise to 0x00794CF0, the stream word passing through.
// Cdecl, one word.
void Send_7a1070(void* stream) {
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        ::nfs::Named<Stream7a1070Fn>(&::nfs::net::SendAll_7a09e0)(stream);
        return;
    }
    ::nfs::CodeAt<Stream7a1070Fn>(0x00794cf0u)(stream);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a1050, nfs::frontend::Publish_7a1050);
NFS_DIAGNOSTIC_CODE(0x007a1050, nfs::frontend::Publish_7a1050);
NFS_BIND_CODE(0x007a1070, nfs::frontend::Send_7a1070);
NFS_DIAGNOSTIC_CODE(0x007a1070, nfs::frontend::Send_7a1070);
