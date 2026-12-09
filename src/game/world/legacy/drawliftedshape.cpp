#include "game/world/collision/contact_pipeline.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {
// 7640A0: stdcall, five stack arguments. The shared body snapshots the
// position before clearing the caller's vector, including when they alias.
void NFS_STDCALL DrawLiftedShape_7640a0(const void* source,float scale,
                                       void* target,void* cleared,void* packed) {
    ConfigureLiftedShape(source,scale,*static_cast<car::DynamicsCollisionGeometry*>(target),
                         static_cast<float*>(cleared),*static_cast<unsigned short*>(packed));
}
}
NFS_BIND_CODE(0x007640a0,nfs::world::DrawLiftedShape_7640a0);
NFS_DIAGNOSTIC_CODE(0x007640a0,nfs::world::DrawLiftedShape_7640a0);
