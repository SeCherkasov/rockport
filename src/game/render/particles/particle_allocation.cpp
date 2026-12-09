#include "game/render/geometry/render_pools.h"
#include "game/memory/pools/slotpool.h"
#include "game/render/particles/particle.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emitter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {
template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

using Release = void(void*, void*);

// The pair of calls the original makes to give one entry back: the entry is
// taken apart first and only then handed to the pool at 0x00916068.
inline void GiveBack(unsigned char* entry) {
    reinterpret_cast<EmitterGroup*>(entry)->ReleaseResources();
    ::nfs::CodeAt<Release>(0x00463ca0u)(ReadAt<void*>(::nfs::render::kEmitterGroupPool.Address()), entry);
}


// Preserve both native selection passes and stop after the first retirement.
void RetireGroupForParticle(EmitterSystem& state, Emitter& owner) {
    EmitterSystem* const system = &state;
    Emitter* const owner_emitter = &owner;
    void* const self = &state;
    bool retired = false;

    if (system->field_0 == 0x400) {
        const void* const block = owner_emitter->field_8c;
        if (((Read<unsigned>(block, 0x18) >> 18) & 1u) != 0) {
            unsigned char* const head = reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::Address>(self) + 0x378u);

            for (unsigned char* entry = static_cast<unsigned char*>(system->field_378);
                 entry != head;) {
                auto* const group = reinterpret_cast<EmitterGroup*>(entry);
                const unsigned short count = group->field_1c;
                __asm__ volatile("" ::: "memory");
                unsigned char* const next = group->field_0;
                __asm__ volatile("" ::: "memory");
                if (count != 0) {
                    unsigned char* const ring = reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::Address>(entry) + 8u);
                    unsigned total = 0;
                    for (unsigned char* step = group->field_8;
                         step != ring; step = static_cast<unsigned char*>(reinterpret_cast<Emitter*>(step)->next)) {
                        total += reinterpret_cast<Emitter*>(step)->field_1c;
                    }
                    if (total != 0) {
                        const unsigned flags = group->field_18;
                        if ((flags & 0x8000000u) != 0 &&
                            (flags & 0x4040000u) == 0) {
                            retired = true;
                            GiveBack(entry);
                        }
                    }
                }

                if (retired) {
                    break;
                }
                entry = next;
            }

            if (!retired) {
                for (unsigned char* entry = static_cast<unsigned char*>(system->field_378);
                     entry != head;) {
                    auto* const group = reinterpret_cast<EmitterGroup*>(entry);
                    const unsigned flags = group->field_18;
                    __asm__ volatile("" ::: "memory");
                    unsigned char* const next = group->field_0;
                    __asm__ volatile("" ::: "memory");
                    if ((flags & 0x40000u) == 0) {
                        retired = true;
                        GiveBack(entry);
                    }
                    if (retired) {
                        break;
                    }
                    entry = next;
                }
            }
        }
    }

}

// Keep the exact DWORD/WORD/BYTE stores; opaque gaps are not bulk-cleared.
void ResetParticle(ParticlePrefix& value) {
    ParticlePrefix* const particle = &value;
    auto* const made = reinterpret_cast<unsigned char*>(&value);
    ::nfs::StoreWord<unsigned>(&particle->field_10, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_14, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_18, 0, 0u);
    __asm__ volatile("" ::: "memory");
    Write<unsigned>(made, 0x20, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_30, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_34, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_38, 0, 0u);
    __asm__ volatile("" ::: "memory");
    Write<unsigned>(made, 0x40, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->next, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->previous, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->colour, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->size, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_58, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_54, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->field_50, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->flags, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->uv_first, 0, 0u);
    __asm__ volatile("" ::: "memory");
    ::nfs::StoreWord<unsigned>(&particle->uv_last, 0, 0u);
    __asm__ volatile("" ::: "memory");
    particle->life = 0;
    __asm__ volatile("" ::: "memory");
    particle->spin = 0;
    __asm__ volatile("" ::: "memory");
    particle->uv_frame = 0;
    __asm__ volatile("" ::: "memory");
    particle->field_6e = 0;
    __asm__ volatile("" ::: "memory");
    particle->field_6f = 0;
    __asm__ volatile("" ::: "memory");

}
}

ParticlePrefix* EmitterSystem::AllocateParticle(Emitter& owner) {
    if (!IsParticleKindValid(owner.field_1e)) return nullptr;
    RetireGroupForParticle(*this, owner);
    unsigned char* const made = static_cast<unsigned char*>(
        reinterpret_cast<::nfs::memory::SlotPool*>(ReadAt<void*>(NFS_AT(bss_00916060)))->Allocate());
    if (made == nullptr) {
        return nullptr;
    }

    auto* const particle = reinterpret_cast<ParticlePrefix*>(made);
    Emitter* const emitter = &owner;
    ResetParticle(*particle);

    particle->flags = emitter->field_18 & 0xffff0000u;
    __asm__ volatile("" ::: "memory");

    void* const tail = emitter->field_84;
    void* const anchor = reinterpret_cast<void*>(reinterpret_cast<::nfs::Address>(&owner) + 0x80u);
    ::nfs::StoreWord(tail, 0, made);
    __asm__ volatile("" ::: "memory");
    emitter->field_84 = made;
    __asm__ volatile("" ::: "memory");
    particle->previous = tail;
    __asm__ volatile("" ::: "memory");
    particle->next = anchor;
    __asm__ volatile("" ::: "memory");

    const unsigned kind = emitter->field_1e;
    __asm__ volatile("" ::: "memory");
    // Preserve the original late kind reload after allocation and linking.
    // If it became invalid, undo this insertion before any count changes.
    if (!IsParticleKindValid(kind)) {
        ::nfs::StoreWord(particle->previous, 0, particle->next);
        __asm__ volatile("" ::: "memory");
        ::nfs::StoreWord(particle->next, 4, particle->previous);
        __asm__ volatile("" ::: "memory");
        ::nfs::CodeAt<void(void*, void*)>(0x00463ca0u)(
            ReadAt<void*>(NFS_AT(bss_00916060)), made);
        return nullptr;
    }
    ::nfs::StoreWord(this, 0, ParticleReadWord(this, 0) + 1u);
    __asm__ volatile("" ::: "memory");
    unsigned* const count = ParticleKindCounter(this, kind);
    *count += 1u;

    return particle;
}

void* NFS_THISCALL EmitterSystem_GetNewParticle(void* self, void* owner) {
    return static_cast<EmitterSystem*>(self)->AllocateParticle(*static_cast<Emitter*>(owner));
}
}

NFS_BIND_CODE(0x00509710, nfs::render::EmitterSystem_GetNewParticle);
NFS_DIAGNOSTIC_CODE(0x00509710, nfs::render::EmitterSystem_GetNewParticle);
