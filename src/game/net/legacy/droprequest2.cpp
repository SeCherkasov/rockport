#include "game/net/link/network_link_runtime.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// A jump front, next to net/droprequest.cpp.

namespace nfs::net {

// 0x0079F040, 5 bytes. `jmp 0x0079E100` (net/droprequest.cpp, thiscall,
// no stack words, plain `ret`) on the same ecx. thiscall, no stack words,
// `ret` (the target's).

void NFS_THISCALL Drop_79f040(void* self) {
    NetworkLinkRuntime::StopReporting(static_cast<ReportingRuntimePrefix*>(self));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f040, nfs::net::Drop_79f040);
NFS_DIAGNOSTIC_CODE(0x0079f040, nfs::net::Drop_79f040);
