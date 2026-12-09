#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/video/original_data/objects.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::shape19 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// A deleting destructor of the plainest kind: the vtable is lowered to the base
// class and the block goes back only if the caller asked for it. The flag
// arrives in a four-byte slot of which the original reads one byte, so the upper
// three carry whatever the caller had in ecx; only the low bit means anything.
template <auto Vtable>
void* NFS_THISCALL SetVtableMaybeFree(void* self, unsigned flags) {
    At<unsigned>(self, 0) = Vtable.Address();
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

}  // namespace nfs::shape19

namespace {

NFS_BIND_CODE(0x007f7160, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C2510)>);
NFS_DIAGNOSTIC_CODE(0x007f7160, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C2510)>);
NFS_BIND_CODE(0x007f72c7, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C2510)>);
NFS_DIAGNOSTIC_CODE(0x007f72c7, nfs::shape19::SetVtableMaybeFree<NFS_COPY_LOCATION(rdata_008C2510)>);

}  // namespace
