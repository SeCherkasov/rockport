#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



// Whether a car part carries an attribute; the frontend's skin and caption
// code asks it.

namespace nfs::frontend {
namespace {

// 0x00739730 (car/findstage.cpp): thiscall, two words, `ret 0x8`,
// answers the attribute or null.
using Attribute747a50Fn = void* NFS_THISCALL(void* part, unsigned key,
                                             int index);

}  // namespace

// 0x00747A50, 21 bytes. Looks the key up with index 0 through 0x00739730
// (the part stays in ecx) and answers 1 when found, else 0 (`neg; sbb;
// neg` -- the full word). Thiscall, one word, `ret 0x4`.
int NFS_THISCALL HasAttribute_747a50(void* part, unsigned key) {
    return ::nfs::CodeAt<Attribute747a50Fn>(0x00739730u)(part, key, 0) !=
                   nullptr
               ? 1
               : 0;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00747a50, nfs::frontend::HasAttribute_747a50);
NFS_DIAGNOSTIC_CODE(0x00747a50, nfs::frontend::HasAttribute_747a50);
