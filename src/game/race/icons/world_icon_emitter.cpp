#include "game/race/icons/world_icon.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
render::EmitterGroup* WorldIcon::SpawnEmitter(unsigned key) {
    return SpawnEmitterIncoming(this, &key);
}

render::EmitterGroup* WorldIcon::SpawnEmitterIncoming(WorldIcon* self,
                                                     const unsigned* key) {
    auto* const system = &render::EmitterSystem::Current();
    render::EmitterGroup* const group = system->CreateGroupFromKey(key, 0x08040000u);
    if (group == nullptr) return nullptr;
    auto& storage = *static_cast<volatile render::EmitterGroup*>(group);
    storage.field_18 = storage.field_18 | 1u;
    // The existing completion setter publishes the owner before the callback.
    storage.field_60 = reinterpret_cast<unsigned>(self);
    storage.field_6c = reinterpret_cast<unsigned>(&WorldIcon::OnEmitterReleased);
    group->DisableEmission();
    system->RegisterGroup(group);
    return group;
}

WorldIcon* WorldIcon::OnEmitterReleased(WorldIcon* self, unsigned released) {
    auto& storage = *static_cast<volatile WorldIcon*>(self);
    if (storage.group == reinterpret_cast<render::EmitterGroup*>(released))
        storage.group = nullptr;
    return self;
}

render::EmitterGroup* NFS_THISCALL WorldIcon::SpawnEmitterEntry(WorldIcon*, unsigned) {
    // CreateGroupFromKey receives the native caller's original key home.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&WorldIcon::SpawnEmitterIncoming) : "memory");
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005de610, nfs::race::WorldIcon::SpawnEmitterEntry);
NFS_DIAGNOSTIC_CODE(0x005de610, nfs::race::WorldIcon::SpawnEmitterEntry);
NFS_BIND_CODE(0x005de5f0, nfs::race::WorldIcon::OnEmitterReleased);
NFS_DIAGNOSTIC_CODE(0x005de5f0, nfs::race::WorldIcon::OnEmitterReleased);
