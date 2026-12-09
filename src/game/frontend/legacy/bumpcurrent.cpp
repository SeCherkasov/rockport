#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// BumpCurrent, zFe.obj.

namespace nfs::sweep14 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

unsigned NFS_THISCALL BumpCurrent_524500(void* self) {
    const int value = At<int>(self, 0x1164);
    if (value < At<int>(self, 0x1168)) {
        At<int>(self, 0x1164) = value + 1;
    }
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*)>(0x00524390u)(self);
}

}  // namespace nfs::sweep14

NFS_BIND_CODE(0x00524500, nfs::sweep14::BumpCurrent_524500);
NFS_DIAGNOSTIC_CODE(0x00524500, nfs::sweep14::BumpCurrent_524500);
