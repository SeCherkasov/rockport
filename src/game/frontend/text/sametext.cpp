#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}  // namespace nfs::str



// SameText, zFe2.obj.

namespace nfs::frontend {
namespace {using CompareFn_564850 = int(const char* left, const char* right);

}  // namespace

// 0x00564850, 24 bytes. One when the two strings are equal ignoring case
// (0x00460DD0; `neg; sbb; inc`), zero otherwise. Cdecl, `ret`.
unsigned SameText_564850(const char* left, const char* right) {
    return ::nfs::Named<CompareFn_564850>(&::nfs::str::CompareNoCase)(left, right) == 0
               ? 1u
               : 0u;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00564850, nfs::frontend::SameText_564850);
NFS_DIAGNOSTIC_CODE(0x00564850, nfs::frontend::SameText_564850);
