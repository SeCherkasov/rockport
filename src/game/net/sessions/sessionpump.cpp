#include "game/net/sessions/runtime_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void DrainArrivals_7a1640();
void DrainPackets_7a0290();
void Leave_7a10e0();
void PublishSequenced_7a0c20(void* payload);
void ResetBrowserState_79f240();
}  // namespace nfs::net



// Entry points the world code calls into the network library with: each
// runs the browser half when its count at 0x009B41FC is above zero and the
// session half when the count at 0x009B4220 is (net/browserreset.cpp,
// net/drainpackets.cpp, net/session.cpp, net/lib02helpers2.cpp).

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A10B0, 5 bytes. A jump to 0x007A0C20 (net/publishsequenced.cpp,
// cdecl, the payload). Called by 0x00735EF0. cdecl, one word, `ret` (the
// callee's).
using Publish7a10b0Fn = void(void* payload);

void Publish_7a10b0(void* payload) {
    ::nfs::Named<Publish7a10b0Fn>(&::nfs::net::PublishSequenced_7a0c20)(payload);
}

// 0x007A12E0, 38 bytes. 0x0079F240 (reset of the browser state) when the
// count at 0x009B41FC is above zero; then, when the count at 0x009B4220 is
// above zero, a tail jump to 0x007A10E0 (leave the session). On the path
// without the browser the original reads the second count twice with
// nothing in between; one read is the same value.
// All cdecl, no arguments. Called by 0x007361E0, 0x00761140, 0x00761B30.
// cdecl, no arguments, `ret`.
using Step7a12e0Fn = void();

void Shutdown_7a12e0() {
    if (Global<int>(NFS_AT(bss_009B41FC)) > 0) {
        ::nfs::Named<Step7a12e0Fn>(&::nfs::net::ResetBrowserState_79f240)();
    } else if (Global<int>(NFS_AT(networkSessionPumpState)) <= 0) {
        return;
    }
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        ::nfs::Named<Step7a12e0Fn>(&::nfs::net::Leave_7a10e0)();
    }
}

// 0x007A1740, 29 bytes. 0x007A0290 (drain the packets) when the count at
// 0x009B41FC is above zero; then 0x007A1640 (drain the arrivals, tail
// jump) when the count at 0x009B4220 is. All cdecl, no arguments. Called by
// 0x00761B30. cdecl, no arguments, `ret`.
using Step7a1740Fn = void();

void Pump_7a1740() {
    if (Global<int>(NFS_AT(bss_009B41FC)) > 0) {
        ::nfs::Named<Step7a1740Fn>(&::nfs::net::DrainPackets_7a0290)();
    }
    if (Global<int>(NFS_AT(networkSessionPumpState)) > 0) {
        ::nfs::Named<Step7a1740Fn>(&::nfs::net::DrainArrivals_7a1640)();
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a10b0, nfs::net::Publish_7a10b0);
NFS_DIAGNOSTIC_CODE(0x007a10b0, nfs::net::Publish_7a10b0);
NFS_BIND_CODE(0x007a12e0, nfs::net::Shutdown_7a12e0);
NFS_DIAGNOSTIC_CODE(0x007a12e0, nfs::net::Shutdown_7a12e0);
NFS_BIND_CODE(0x007a1740, nfs::net::Pump_7a1740);
NFS_DIAGNOSTIC_CODE(0x007a1740, nfs::net::Pump_7a1740);
