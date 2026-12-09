#include "game/net/legacy/bitstreamrecord.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void ResetBrowserState_79f240();
}  // namespace nfs::net


// SkipBitAndReset, EA library unit 02.

namespace nfs::net {
// 0x0079F3E0, 32 bytes. Skips one bit of the reader (0x0078A3A0, thiscall,
// ret 0x8: a zeroed local word and the count 1) and resets the browser
// state (0x0079F240, cdecl, no words). cdecl, `ret`.
using Reset79f3e0Fn = void();

void SkipBitAndReset_79f3e0(void* reader) {
    unsigned bits = 0;
    ::nfs::net::BitStreamRecord::Read(reader, &bits, 1);
    ::nfs::Named<Reset79f3e0Fn>(&::nfs::net::ResetBrowserState_79f240)();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f3e0, nfs::net::SkipBitAndReset_79f3e0);
NFS_DIAGNOSTIC_CODE(0x0079f3e0, nfs::net::SkipBitAndReset_79f3e0);
