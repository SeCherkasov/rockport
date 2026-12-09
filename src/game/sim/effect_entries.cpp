#include "game/sim/effect.h"
#include "game/memory/scalar_deleting_storage.h"
#include "core/hook.h"
namespace nfs::sim {
struct EffectEntries {
    static SimEffect* Initialize(SimEffect* effect, volatile unsigned* arguments) {
        return effect->InitializeArguments(arguments);
    }
    static void Set(SimEffect* effect, volatile unsigned* arguments) {
        effect->SetArguments(arguments);
    }
    static void Fire(volatile unsigned* arguments) { SimEffect::FireArguments(arguments); }
};
__attribute__((naked)) void* NFS_THISCALL ConstructEffect(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $8" :: "i"(&EffectEntries::Initialize));
}
__attribute__((naked)) void NFS_THISCALL SetEffect(void*, void*, const void*, const void*,
                                                 unsigned, unsigned char, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $24" :: "i"(&EffectEntries::Set));
}
__attribute__((naked)) void FireEffect(void*, const void*, const void*, void*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret" :: "i"(&EffectEntries::Fire));
}
void NFS_THISCALL StopEffect(void* self) { static_cast<SimEffect*>(self)->Stop(); }
bool NFS_THISCALL PublishEffect(const void* self, unsigned key, void* output) {
    return static_cast<const SimEffect*>(self)->PublishIfMatching(key, output);
}

void NFS_THISCALL StopEmbeddedEffect(void* owner) {
    StopEffect(static_cast<char*>(owner) + 0x90);
}

void NFS_THISCALL StopEmbeddedEffectAlternate(void* owner) {
    StopEmbeddedEffect(owner);
}
}  // namespace nfs::sim
NFS_BIND_CODE(0x006eea40, nfs::sim::ConstructEffect);
NFS_DIAGNOSTIC_CODE(0x006eea40, nfs::sim::ConstructEffect);
NFS_BIND_CODE(0x006eeb10, nfs::sim::StopEffect);
NFS_DIAGNOSTIC_CODE(0x006eeb10, nfs::sim::StopEffect);
NFS_BIND_CODE(0x006f4430, nfs::sim::FireEffect);
NFS_DIAGNOSTIC_CODE(0x006f4430, nfs::sim::FireEffect);
NFS_BIND_CODE(0x006f44e0, nfs::sim::SetEffect);
NFS_DIAGNOSTIC_CODE(0x006f44e0, nfs::sim::SetEffect);
NFS_BIND_CODE(0x0069b810, nfs::sim::SimEffect::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x0069b810, nfs::sim::SimEffect::ReleaseStorage);
NFS_BIND_CODE(0x006b02f0, nfs::sim::SimEffect::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x006b02f0, nfs::sim::SimEffect::ReleaseStorage);
NFS_BIND_CODE(0x006f4370, nfs::sim::SimEffect::ReleaseStorage);
NFS_DIAGNOSTIC_CODE(0x006f4370, nfs::sim::SimEffect::ReleaseStorage);
NFS_BIND_CODE(0x006e9db0, nfs::sim::PublishEffect);
NFS_DIAGNOSTIC_CODE(0x006e9db0, nfs::sim::PublishEffect);

NFS_BIND_CODE(0x0068c280, nfs::sim::StopEmbeddedEffect);
NFS_DIAGNOSTIC_CODE(0x0068c280, nfs::sim::StopEmbeddedEffect);
NFS_BIND_CODE(0x0068c290, nfs::sim::StopEmbeddedEffectAlternate);
NFS_DIAGNOSTIC_CODE(0x0068c290, nfs::sim::StopEmbeddedEffectAlternate);

NFS_BIND_CODE(0x0069b880,
    nfs::memory::DeleteOwnedStorage<0x0069b880, &nfs::sim::SimEffect::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x0069b880,
    nfs::memory::DeleteOwnedStorage<0x0069b880, &nfs::sim::SimEffect::ReleaseStorage>);
NFS_BIND_CODE(0x006b02d0,
    nfs::memory::DeleteOwnedStorage<0x006b02d0, &nfs::sim::SimEffect::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x006b02d0,
    nfs::memory::DeleteOwnedStorage<0x006b02d0, &nfs::sim::SimEffect::ReleaseStorage>);
NFS_BIND_CODE(0x006f4350,
    nfs::memory::DeleteOwnedStorage<0x006f4350, &nfs::sim::SimEffect::ReleaseStorage>);
NFS_DIAGNOSTIC_CODE(0x006f4350,
    nfs::memory::DeleteOwnedStorage<0x006f4350, &nfs::sim::SimEffect::ReleaseStorage>);
