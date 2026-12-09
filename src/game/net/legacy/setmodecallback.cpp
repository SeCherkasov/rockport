#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// A callback 0x007A1310 (net/lib02helpers2.cpp) stores at +0x04 of its
// record.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x007A11D0 (net/lib02helpers2.cpp): cdecl, two words, plain `ret`; its
// eax is passed on.
using SetMode7a12c0Fn = unsigned(int id, unsigned on);

}  // namespace

// 0x007A12C0, 31 bytes. When the second argument's word at +0x04 is zero
// and its word at +0x0C is 5, 0x007A11D0 with the word at +0x00 and 0,
// whose eax is the answer; otherwise the record itself is left in eax.
// cdecl, two words, `ret`.
unsigned SetModeOff_7a12c0(void* /*unused*/, void* record) {
    if (At<unsigned>(record, 0x4) != 0 || At<int>(record, 0xc) != 5) {
        return reinterpret_cast<unsigned>(record);
    }
    return ::nfs::CodeAt<SetMode7a12c0Fn>(0x007a11d0u)(
        At<int>(record, 0x0), 0);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a12c0, nfs::net::SetModeOff_7a12c0);
NFS_DIAGNOSTIC_CODE(0x007a12c0, nfs::net::SetModeOff_7a12c0);
