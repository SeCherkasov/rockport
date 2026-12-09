#include "game/anim/world_scene/world_entity.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
namespace {

// The copied dispatch slots return one word in EAX without changing ECX,
// EDX or flags. A normal C++ call would not promise that register contract.
template <class Value, std::size_t Offset>
__attribute__((naked, noipa))
Value NFS_THISCALL ReadWorldEntityField(const CWorldAnimEntity*) {
    static_assert(sizeof(Value) == 4);
    asm volatile("movl %c[field](%%ecx),%%eax\n\tret"
                 :: [field] "i"(Offset) : "eax", "memory");
}

}  // namespace
}  // namespace nfs::anim

NFS_BIND_CODE(0x00446cb0, nfs::anim::ReadWorldEntityField<unsigned,
    offsetof(nfs::anim::CWorldAnimEntity, key)>);
NFS_DIAGNOSTIC_CODE(0x00446cb0, nfs::anim::ReadWorldEntityField<unsigned,
    offsetof(nfs::anim::CWorldAnimEntity, key)>);
NFS_BIND_CODE(0x00446cc0, nfs::anim::ReadWorldEntityField<unsigned,
    offsetof(nfs::anim::CWorldAnimEntity, flags)>);
NFS_DIAGNOSTIC_CODE(0x00446cc0, nfs::anim::ReadWorldEntityField<unsigned,
    offsetof(nfs::anim::CWorldAnimEntity, flags)>);
NFS_BIND_CODE(0x00446cd0, nfs::anim::ReadWorldEntityField<nfs::anim::WorldEntitySpace*,
    offsetof(nfs::anim::CWorldAnimEntity, spaceNode)>);
NFS_DIAGNOSTIC_CODE(0x00446cd0, nfs::anim::ReadWorldEntityField<nfs::anim::WorldEntitySpace*,
    offsetof(nfs::anim::CWorldAnimEntity, spaceNode)>);
NFS_BIND_CODE(0x00446ce0, nfs::anim::ReadWorldEntityField<nfs::anim::WorldEntityModel*,
    offsetof(nfs::anim::CWorldAnimEntity, model)>);
NFS_DIAGNOSTIC_CODE(0x00446ce0, nfs::anim::ReadWorldEntityField<nfs::anim::WorldEntityModel*,
    offsetof(nfs::anim::CWorldAnimEntity, model)>);
