#include "game/race/placements/gameplay_trigger.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::hash { unsigned long long Hash64String(const char*); }
namespace nfs::sweep12 { void InitTransform_bddf0(void*, const unsigned*); }

namespace nfs::race {
struct __attribute__((may_alias)) GameplayTrigger::EmitterSpawnArguments {
    const char* volatile name;
    const float* volatile position;
};

render::EmitterGroup* GameplayTrigger::SpawnEmitter(const char* name, const float* position) {
    const EmitterSpawnArguments arguments{name, position};
    return SpawnEmitterIncoming(this, &arguments);
}

render::EmitterGroup* GameplayTrigger::SpawnEmitterIncoming(
    GameplayTrigger* self, const EmitterSpawnArguments* arguments) {
    // Hold the name across both hashes; the position word is borrowed late.
    const char* volatile name = arguments->name;
    const unsigned long long wide = hash::Hash64String(name);
    unsigned resource[4];
    resource[0] = static_cast<unsigned>(wide);
    resource[1] = static_cast<unsigned>(wide >> 32u);
    resource[2] = HashString(name);
    resource[3] = reinterpret_cast<unsigned>(name);
    auto* const system = &render::EmitterSystem::Current();
    render::EmitterGroup* const group = reinterpret_cast<render::EmitterGroup*>(
        system->CreateGroupFromResource(resource, 0x08040000u));
    if (group == nullptr) return nullptr;

    const float* const position = arguments->position;
    unsigned offset[3];
    unsigned z, y;
    // Native conversion is {z, -x, y}. FCHS/FSTP preserves the original
    // float conversion, including the raw y/z words and its load order.
    asm volatile("movl 8(%[position]),%[z]\n\tflds (%[position])\n\t"
                 "movl 4(%[position]),%[y]\n\tfchs\n\tfstps %[x]"
        : [z] "=&r"(z), [y] "=&r"(y), [x] "=m"(offset[1])
        : [position] "r"(position) : "st", "memory");
    offset[0] = z;
    offset[2] = y;
    float transform[16];
    sweep12::InitTransform_bddf0(transform, offset);
    group->SetTransform(transform);
    auto& storage = *static_cast<volatile render::EmitterGroup*>(group);
    storage.field_18 = storage.field_18 | 1u;
    // 4FF160's two stores: owner before its completion callback.
    storage.field_60 = reinterpret_cast<unsigned>(self);
    storage.field_6c = reinterpret_cast<unsigned>(&GameplayTrigger::OnEmitterReleased);
    group->DisableEmission();
    system->RegisterGroup(group);
    return group;
}

GameplayTrigger* GameplayTrigger::OnEmitterReleased(GameplayTrigger* self, unsigned group) {
    auto& storage = *static_cast<volatile GameplayTrigger*>(self);
    void* const released = reinterpret_cast<void*>(group);
    if (storage.emitterGroups[0] == released) storage.emitterGroups[0] = nullptr;
    if (storage.emitterGroups[1] == released) storage.emitterGroups[1] = nullptr;
    return self;
}

render::EmitterGroup* NFS_THISCALL GameplayTrigger::SpawnEmitterEntry(
    GameplayTrigger*, const char*, const float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&GameplayTrigger::SpawnEmitterIncoming) : "memory");
}
} // namespace nfs::race

NFS_BIND_CODE(0x005e2a50, nfs::race::GameplayTrigger::SpawnEmitterEntry);
NFS_DIAGNOSTIC_CODE(0x005e2a50, nfs::race::GameplayTrigger::SpawnEmitterEntry);
NFS_BIND_CODE(0x005db5b0, nfs::race::GameplayTrigger::OnEmitterReleased);
NFS_DIAGNOSTIC_CODE(0x005db5b0, nfs::race::GameplayTrigger::OnEmitterReleased);
