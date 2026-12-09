#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// SetVtableByArg, zEAXSound.obj.

namespace nfs::shape32 {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x004A07B0 and two copies. A vtable written into the object the argument
// names -- and the argument arrives on the stack, not in ecx.
template <auto Vtable>
void SetVtableByArg(void* self) {
    At<unsigned>(self, 0x00) = Vtable.Address();
}

}  // namespace nfs::shape32

NFS_BIND_CODE(0x004a07b0, nfs::shape32::SetVtableByArg<NFS_COPY_LOCATION(rdata_00895BB0)>);
NFS_DIAGNOSTIC_CODE(0x004a07b0, nfs::shape32::SetVtableByArg<NFS_COPY_LOCATION(rdata_00895BB0)>);
NFS_BIND_CODE(0x004a07c0, nfs::shape32::SetVtableByArg<NFS_COPY_LOCATION(animationKind17Dispatch)>);
NFS_DIAGNOSTIC_CODE(0x004a07c0, nfs::shape32::SetVtableByArg<NFS_COPY_LOCATION(animationKind17Dispatch)>);
NFS_BIND_CODE(0x004a8700, nfs::shape32::SetVtableByArg<NFS_COPY_LOCATION(rdata_00895908, 0x90)>);
NFS_DIAGNOSTIC_CODE(0x004a8700, nfs::shape32::SetVtableByArg<NFS_COPY_LOCATION(rdata_00895908, 0x90)>);
