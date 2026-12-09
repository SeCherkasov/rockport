#include "game/memory/pools/objpool.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "core/original_data/location.h"
#include "game/world/original_data/objects.h"

namespace nfs::shape16 {

// The tail of a scalar deleting destructor: the object goes back to its pool if
// the caller asked for it, and comes back either way. Only the pool differs
// between the copies; the flag is the low bit of the first argument, and it is
// the low byte that the original tests.
template <auto Pool>
void* NFS_THISCALL FreeIfAsked(void* self, unsigned char flags) {
    if ((flags & 1u) != 0) {
        ::nfs::memory::ObjPool::ReleaseObjectTo(
            static_cast<::nfs::memory::ObjPool*>(
                *reinterpret_cast<void**>(Pool.Address())),
            self);
    }
    return self;
}

}  // namespace nfs::shape16

namespace {

NFS_BIND_CODE(0x0072cd20, nfs::shape16::FreeIfAsked<NFS_COPY_LOCATION(bss_009A3AC8)>);
NFS_DIAGNOSTIC_CODE(0x0072cd20, nfs::shape16::FreeIfAsked<NFS_COPY_LOCATION(bss_009A3AC8)>);

}  // namespace
