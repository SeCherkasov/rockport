#include "game/render/geometry/render_pools.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/particle.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
using PoolFreeFn = void(void* pool, void* block);
}

void Emitter::MarkParticlesForRetirement() {
    if ((field_18 & 8u) != 0) return;
    void* const sentinel = reinterpret_cast<unsigned char*>(this) + 0x80;
    auto* particle = static_cast<ParticlePrefix*>(field_80);
    while (particle != sentinel) {
        particle->flags |= 1u;
        particle = static_cast<ParticlePrefix*>(particle->next);
    }
    field_18 |= 8u;
}

void EmitterSystem::RemoveParticle(Emitter& source, ParticlePrefix& particle) {
    Emitter* const emitter = &source;
    unsigned* const counter = ParticleKindCounter(this, emitter->field_1e);
    if (counter != nullptr) --*counter;
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord(this, 0, ParticleReadWord(this, 0) - 1u);
    __asm__ volatile("" ::: "memory");
    emitter->field_1c = static_cast<unsigned short>(emitter->field_1c - 1u);
    __asm__ volatile("" ::: "memory");
    auto* const link = &particle;
    void* const next = link->next;
    void* const previous = link->previous;
    ::nfs::StoreWord(previous, 0, next);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord(next, 4, previous);
    __asm__ volatile("" ::: "memory");
    ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(
        Global<void*>(NFS_AT(bss_00916060)), &particle);
}

void EmitterSystem::ClearParticles(Emitter& emitter) {
    Emitter* const source = &emitter;
    unsigned char* const ring = reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::Address>(&emitter) + offsetof(Emitter, field_80));
    unsigned char* particle = static_cast<unsigned char*>(source->field_80);
    while (particle != ring) {
        const unsigned kind = source->field_1e;
        unsigned* const counter = ParticleKindCounter(this, kind);
        const unsigned left = counter != nullptr ? *counter - 1u : 0u;
        __asm__ volatile("" ::: "memory");
        auto* const link = reinterpret_cast<ParticlePrefix*>(particle);
        unsigned char* const following = static_cast<unsigned char*>(link->next);
        __asm__ volatile("" ::: "memory");
        if (counter != nullptr) *counter = left;
        __asm__ volatile("" ::: "memory");
        ::nfs::StoreWord(this, 0, ParticleReadWord(this, 0) - 1u);
        __asm__ volatile("" ::: "memory");
        source->field_1c = static_cast<unsigned short>(source->field_1c - 1u);
        __asm__ volatile("" ::: "memory");
        unsigned char* const next = static_cast<unsigned char*>(link->next);
        unsigned char* const prev = static_cast<unsigned char*>(link->previous);
        ::nfs::StoreWord(prev, 0, next);
        __asm__ volatile("" ::: "memory");
        ::nfs::StoreWord(next, 4, prev);
        __asm__ volatile("" ::: "memory");
        ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Global<void*>(NFS_AT(bss_00916060)),
                                              particle);
        particle = following;
    }
}

void EmitterSystem::RemoveEffects(unsigned flags) {
    EmitterSystem* const system = this;
    unsigned char* const sentinel = reinterpret_cast<unsigned char*>(&system->field_378);
    unsigned char* node = static_cast<unsigned char*>(system->field_378);
    if (node == sentinel) {
        return;
    }
    do {
        auto* const group = reinterpret_cast<volatile ::nfs::render::EmitterGroup*>(node);
        const unsigned group_flags = group->field_18;
        unsigned char* const next = group->field_0;
        if ((group_flags & flags) != 0) {
            reinterpret_cast<EmitterGroup*>(node)->UnloadEmitters(true);
            reinterpret_cast<EmitterGroup*>(node)->ReleaseResources();
            ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(
                Global<void*>(::nfs::render::kEmitterGroupPool.Address()), node);
        }
        node = next;
    } while (node != sentinel);
}

void NFS_THISCALL KillParticle_507f50(void* self, void* emitter, void* particle) {
    static_cast<EmitterSystem*>(self)->RemoveParticle(
        *static_cast<Emitter*>(emitter), *static_cast<ParticlePrefix*>(particle));
}
void NFS_THISCALL KillParticles_508b40(void* self, void* emitter) {
    static_cast<EmitterSystem*>(self)->ClearParticles(*static_cast<Emitter*>(emitter));
}
void NFS_THISCALL KillMatching_509ad0(void* self, unsigned flags) {
    static_cast<EmitterSystem*>(self)->RemoveEffects(flags);
}
}

NFS_BIND_CODE(0x00507f50, nfs::render::KillParticle_507f50);
NFS_DIAGNOSTIC_CODE(0x00507f50, nfs::render::KillParticle_507f50);
NFS_BIND_CODE(0x00508b40, nfs::render::KillParticles_508b40);
NFS_DIAGNOSTIC_CODE(0x00508b40, nfs::render::KillParticles_508b40);
NFS_BIND_CODE(0x00509ad0, nfs::render::KillMatching_509ad0);
NFS_DIAGNOSTIC_CODE(0x00509ad0, nfs::render::KillMatching_509ad0);

namespace nfs::file {
void NFS_STDCALL MarkMembers_503ab0(void* root) {
    static_cast<render::Emitter*>(root)->MarkParticlesForRetirement();
}
}
NFS_BIND_CODE(0x00503ab0, nfs::file::MarkMembers_503ab0);
NFS_DIAGNOSTIC_CODE(0x00503ab0, nfs::file::MarkMembers_503ab0);
