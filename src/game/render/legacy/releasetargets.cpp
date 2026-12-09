#include "platform/render.h"
#include "game/render/textures/road_reflection_targets.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ReleaseTargets, zPhysicsBehaviors.obj.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Releases the interface held at the given global, if any; the global is
// left as it was, like the original.
void ReleaseAt_6bd060(void* const* slot) {
    void* const object = *slot;
    if (object != nullptr) {
        ::nfs::platform::render::ReleaseObject(object);
    }
}

// 0x006BD060, 106 bytes. Releases seven render interfaces in the order
// 0x00982A2C, 0x00982A78, 0x00982A68, 0x00982A6C, 0x00982A84, 0x00982A80,
// 0x00982A7C without clearing the globals. cdecl, ret.
void ReleaseTargets_6bd060() {
    auto& reflection = RoadReflectionTargets::Slots();
    ReleaseAt_6bd060(reinterpret_cast<void* const*>(NFS_AT(bss_00982A2C)));
    ReleaseAt_6bd060(&reflection.depthSurface);
    ReleaseAt_6bd060(&reflection.primarySurface);
    ReleaseAt_6bd060(&reflection.primaryTexture);
    ReleaseAt_6bd060(reinterpret_cast<void* const*>(NFS_AT(bss_00982A84)));
    ReleaseAt_6bd060(reinterpret_cast<void* const*>(NFS_AT(bss_00982A80)));
    ReleaseAt_6bd060(reinterpret_cast<void* const*>(NFS_AT(bss_00982A7C)));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bd060, nfs::render::ReleaseTargets_6bd060);
NFS_DIAGNOSTIC_CODE(0x006bd060, nfs::render::ReleaseTargets_6bd060);
