#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
}  // namespace nfs::attrib



// Bodies of zEAXSound2.obj that have no file of their own yet.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

using Open4e6480Fn = void* NFS_THISCALL(void* instance, unsigned key,
                                        unsigned zero, unsigned none);

// 0x004E6480, 130 bytes. Sort predicate over two attribute keys: each is
// opened as a local Attrib instance (0x004E4F20, 0x14 bytes) and the answer
// is whether the float +0x54 of the first layout (+0x8) is greater than
// the second's; `test ah,0x41` with `jne`, so NaN answers no. The second
// instance is closed first. The EH frame only covers the destructors.
// cdecl, answer in al.
bool Greater_4e6480(unsigned first, unsigned second) {
    unsigned left[5];
    unsigned right[5];
    ::nfs::CodeAt<Open4e6480Fn>(0x004e4f20u)(left, first, 0u, 0u);
    ::nfs::CodeAt<Open4e6480Fn>(0x004e4f20u)(right, second, 0u, 0u);
    const bool greater =
        At<float>(At<void*>(left, 0x8u), 0x54u) >
        At<float>(At<void*>(right, 0x8u), 0x54u);
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(right));
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(left));
    return greater;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004e6480, nfs::attrib::Greater_4e6480);
NFS_DIAGNOSTIC_CODE(0x004e6480, nfs::attrib::Greater_4e6480);
