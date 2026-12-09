#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/audio/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// ConstructCleared, zEAXSound.obj.

namespace nfs::shape32 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

using SelfFn = void NFS_THISCALL(void*);

}  // namespace

// 0x004BF270 and four copies. The base is stood up, everything from +0x24 to
// +0x4A is cleared, and the vtable is written last -- over the one the base
// has just put there. The order is the original's and is kept.
template <auto Vtable>
void* NFS_THISCALL ConstructCleared(void* self) {
    CodeAddress<SelfFn*>(0x004d61d0u)(self);
    At<unsigned>(self, 0x24) = 0u;
    At<unsigned>(self, 0x28) = 0u;
    At<unsigned>(self, 0x2c) = 0u;
    At<unsigned>(self, 0x30) = 0u;
    At<unsigned char>(self, 0x48) = 0u;
    At<unsigned char>(self, 0x49) = 0u;
    At<unsigned char>(self, 0x4a) = 0u;
    At<unsigned>(self, 0x44) = 0u;
    At<unsigned>(self, 0x34) = 0u;
    At<unsigned>(self, 0x38) = 0u;
    At<unsigned>(self, 0x3c) = 0u;
    At<unsigned>(self, 0x40) = 0u;
    At<unsigned>(self, 0x00) = Vtable.Address();
    return self;
}

}  // namespace nfs::shape32

NFS_BIND_CODE(0x004bf730, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_00897140)>);
NFS_DIAGNOSTIC_CODE(0x004bf730, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_00897140)>);
NFS_BIND_CODE(0x004c5db0, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_008974F8)>);
NFS_DIAGNOSTIC_CODE(0x004c5db0, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_008974F8)>);
NFS_BIND_CODE(0x004c5e30, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_00897540)>);
NFS_DIAGNOSTIC_CODE(0x004c5e30, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_00897540)>);
NFS_BIND_CODE(0x004c60d0, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_00897588)>);
NFS_DIAGNOSTIC_CODE(0x004c60d0, nfs::shape32::ConstructCleared<NFS_COPY_LOCATION(rdata_00897588)>);
