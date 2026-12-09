#include "game/world/effects/skid_maker.h"
#include "core/hook.h"

namespace nfs::world {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Original 0x007267A0 and identical 0x00736B50 alias: ECX receiver,
// no stack words, full held owner pointer (including null), RET 0.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SkidMaker::StopSkid(void* self) {
    auto* const skidmaker = static_cast<SkidMaker*>(self);
    void* const owner = skidmaker->field_0;
    if (owner == nullptr) {
        return owner;
    }
    void* const held = At<void*>(owner, 0x2c);
    if (held == nullptr) {
        return owner;
    }
    At<void*>(held, 0) = nullptr;
    At<void*>(owner, 0x2c) = nullptr;
    return owner;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007267a0, nfs::world::SkidMaker::StopSkid);
NFS_DIAGNOSTIC_CODE(0x007267a0, nfs::world::SkidMaker::StopSkid);
NFS_BIND_CODE(0x00736b50, nfs::world::SkidMaker::StopSkid);
NFS_DIAGNOSTIC_CODE(0x00736b50, nfs::world::SkidMaker::StopSkid);

namespace nfs::world {

void* NFS_THISCALL StopEmbeddedSkid(void* owner) {
    return SkidMaker::StopSkid(static_cast<char*>(owner) + 0x5c);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00738d40, nfs::world::StopEmbeddedSkid);
NFS_DIAGNOSTIC_CODE(0x00738d40, nfs::world::StopEmbeddedSkid);
