#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first, unsigned second);
}  // namespace nfs::frontend



// HasMatch, zFe2.obj.

namespace nfs::frontend {
namespace {using CountFn_57adb0 = unsigned NFS_THISCALL(void* self, unsigned first,
                                             unsigned second);

}  // namespace

// 0x0057ADB0, 27 bytes. Count of matches of the pair in this (0x00576F10,
// thiscall `ret 0x8`, same ecx); al is one when positive, the upper bytes
// of eax stay the callee's. Thiscall, two stack words, `ret 0x8`.
unsigned NFS_THISCALL HasMatch_57adb0(void* self, unsigned first,
                                      unsigned second) {
    const unsigned count =
        ::nfs::Named<CountFn_57adb0>(&::nfs::frontend::CountMatches_576f10)(self, first, second);
    return (count & 0xffffff00u) | (static_cast<int>(count) > 0 ? 1u : 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0057adb0, nfs::frontend::HasMatch_57adb0);
NFS_DIAGNOSTIC_CODE(0x0057adb0, nfs::frontend::HasMatch_57adb0);
