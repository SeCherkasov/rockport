#include "game/camera/original_data/camera_mover_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/camera/original_data/objects.h"

namespace nfs::shape2 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// either the byte flag or the global is enough
template <unsigned Flag, auto Global>
unsigned NFS_THISCALL FlagOrGlobal(void* self) {
    if (At<unsigned char>(self, Flag) != 0) {
        return 1u;
    }
    return *reinterpret_cast<unsigned*>(Global.Address()) != 0 ? 1u : 0u;
}

}  // namespace nfs::shape2

namespace {

NFS_BIND_CODE(0x004683e0, nfs::shape2::FlagOrGlobal<0x42u, NFS_COPY_LOCATION(cubicCameraDefaultBasisOverride)>);
NFS_DIAGNOSTIC_CODE(0x004683e0, nfs::shape2::FlagOrGlobal<0x42u, NFS_COPY_LOCATION(cubicCameraDefaultBasisOverride)>);

}  // namespace
