#include "core/hook.h"
#include "game/render/resources/retirement.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned PumpWindowMessages_6c21a0();
}  // namespace nfs::frontend



// One turn of the wait loop in net/lib00helpers.cpp (0x0078B190).

namespace nfs::net {

// 0x006DF8E0, 10 bytes. The three held items drain (0x006DE100, cdecl),
// then the window messages are pumped (0x006C21A0, cdecl; tail jump, so
// its answer is ours). Cdecl, no arguments.
using Pump6df8e0Fn = unsigned();

unsigned DrainAndPump_6df8e0() {
    render::ResourceRetirement::Current().DrainHeldFrame();
    return ::nfs::Named<Pump6df8e0Fn>(&::nfs::frontend::PumpWindowMessages_6c21a0)();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x006df8e0, nfs::net::DrainAndPump_6df8e0);
NFS_DIAGNOSTIC_CODE(0x006df8e0, nfs::net::DrainAndPump_6df8e0);
