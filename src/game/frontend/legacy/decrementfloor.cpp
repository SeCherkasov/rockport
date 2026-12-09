#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// DecrementFloor, zFe.obj.

namespace nfs::sweep14 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00524520 / 0x00524500. Adjust the counter at +0x1164 (clamped by the
// floor 0xc for one, by the limit at +0x1168 for the other), then tail into
// 0x00524390. That function is not restored in this pass; its answer is the
// return value of 0x00557E20 (a message dispatcher) for the message that
// reaches these two, so it is forwarded explicitly rather than dropped.
unsigned NFS_THISCALL DecrementFloor_524520(void* self) {
    const int value = At<int>(self, 0x1164);
    if (value > 0xc) {
        At<int>(self, 0x1164) = value - 1;
    }
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*)>(0x00524390u)(self);
}

}  // namespace nfs::sweep14

NFS_BIND_CODE(0x00524520, nfs::sweep14::DecrementFloor_524520);
NFS_DIAGNOSTIC_CODE(0x00524520, nfs::sweep14::DecrementFloor_524520);
