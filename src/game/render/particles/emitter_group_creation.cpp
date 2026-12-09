#include "game/render/device/scene_effect_settings.h"
#include "game/render/particles/emittersystem.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
namespace {
template<class T> T Read(const void* record, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(record) + offset);
}
EmitterGroup* CreateForCollection(EmitterSystem& system, unsigned key, unsigned flags) {
    auto* const collection = attrib::FindCollection(0xaba86e60u, key);
    if (collection == nullptr) return nullptr;
    return system.CreateGroup(collection, flags);
}
}

EmitterGroup* EmitterSystem::CreateGroupFromResource(const void* resource, unsigned flags) {
    // The enable gate precedes the first read from the caller's resource.
    if (::nfs::render::ParticleEmissionEnabled() == 0) return nullptr;
    return CreateForCollection(*this, Read<unsigned>(resource, 8), flags);
}
EmitterGroup* EmitterSystem::CreateGroupFromKey(const unsigned* key, unsigned flags) {
    if (::nfs::render::ParticleEmissionEnabled() == 0) return nullptr;
    return CreateForCollection(*this, *key, flags);
}
}

namespace nfs::attrib {
void* NFS_THISCALL BindEmitterGroupAt8_50cbe0(void* self, const void* resource, unsigned flags) {
    return static_cast<render::EmitterSystem*>(self)->CreateGroupFromResource(resource, flags);
}
void* NFS_THISCALL BindEmitterGroupAt0_50cc20(void* self, const void* key, unsigned flags) {
    return static_cast<render::EmitterSystem*>(self)->CreateGroupFromKey(static_cast<const unsigned*>(key), flags);
}
}
NFS_BIND_CODE(0x0050cbe0, nfs::attrib::BindEmitterGroupAt8_50cbe0);
NFS_DIAGNOSTIC_CODE(0x0050cbe0, nfs::attrib::BindEmitterGroupAt8_50cbe0);
NFS_BIND_CODE(0x0050cc20, nfs::attrib::BindEmitterGroupAt0_50cc20);
NFS_DIAGNOSTIC_CODE(0x0050cc20, nfs::attrib::BindEmitterGroupAt0_50cc20);
