#include "game/render/geometry/render_pools.h"
#include "game/render/particles/emittersystem.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/render/particles/particle.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void* self, const void* node);
void NFS_THISCALL Drain_5081b0(void* self);
}  // namespace nfs::stl



// EmitterGroup, zEcstasy.obj.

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

// 0x00463CA0, Pool_Free: cdecl, pool then block.
using PoolFreeFn = void(void* pool, void* block);

}  // namespace

// 0x00508060, 76 bytes. Empty the emitter list whose sentinel is at +0x8,
// always taking the node at the tail (+0xC): unlink it, drop the count
// halfword +0x1C, destroy it (0x00507E90, thiscall, bare `ret`), give it
// back to the pool held at 0x00916064 and drop the global count at
// 0x00916A54. thiscall, bare `ret`.
void EmitterGroup::ClearEmitters() {
    EmitterGroup* const self = this;
    EmitterGroup* const group = this;
    unsigned char* const sentinel = reinterpret_cast<unsigned char*>(self) + 0x8;
    if (group->field_8 == sentinel) {
        return;
    }
    do {
        void* const node = group->field_c;
        auto* const child = static_cast<Emitter*>(node);
        void* const prev = child->previous;
        void* const next = child->next;
        At<void*>(prev, 0x0) = next;
        At<void*>(next, 0x4) = prev;
        --group->field_1c;
        static_cast<Emitter*>(node)->ReleaseResources();
        ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Global<void*>(::nfs::render::kEmitterPool.Address()),
                                               node);
        ::nfs::StoreWord(&EmitterSystem::Current().field_394, 0,
            static_cast<unsigned>(EmitterSystem::Current().field_394) - 1u);
    } while (group->field_8 != sentinel);
}

// 0x00463CA0 -- Pool_Free, cdecl.

// 0x00507E90 -- Emitter::~Emitter, thiscall, bare `ret`.

// 0x00508BA0, 138 bytes. EmitterGroup::UnloadEmitters: unlinks every
// emitter of the list at +0x8; with `kill` set its particles are killed
// through the system at 0x009166C0, otherwise an emitter without flag 0x8
// in +0x18 marks each particle of its list at +0x80 (+0x5C |= 1) and then
// takes that flag. Each emitter is destroyed, freed into the pool at
// 0x00916064, and both counters (+0x1C word, 0x00916A54) drop. Thiscall,
// `ret 0x4`.
void EmitterGroup::UnloadEmitters(bool kill) {
    EmitterGroup* const self = this;
    volatile EmitterGroup* const group = this;
    unsigned char* const head = reinterpret_cast<unsigned char*>(self) + 8;
    if (group->field_8 == head) {
        return;
    }
    do {
        auto* const emitter = reinterpret_cast<Emitter*>(group->field_8);
        void* const next = emitter->next;
        void* const previous = emitter->previous;
        At<void*>(previous, 0x0u) = next;
        At<void*>(next, 0x4u) = previous;
        if (kill) {
            EmitterSystem::Current().ClearParticles(*reinterpret_cast<Emitter*>(emitter));
        } else if (((emitter->field_18 >> 3) & 1u) == 0) {
            void* const list = &emitter->field_80;
            for (void* particle = emitter->field_80;
                 particle != list;
                 particle = static_cast<ParticlePrefix*>(particle)->next) {
                static_cast<ParticlePrefix*>(particle)->flags |= 1u;
            }
            emitter->field_18 |= 8u;
        }
        emitter->ReleaseResources();
        ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(
            Global<void*>(::nfs::render::kEmitterPool.Address()), emitter);
        group->field_1c =
            static_cast<unsigned short>(group->field_1c - 1);
        ::nfs::StoreWord(&EmitterSystem::Current().field_394, 0,
            static_cast<unsigned>(EmitterSystem::Current().field_394) - 1u);
    } while (group->field_8 != head);
}

// 0x005094C0, 128 bytes. EmitterGroup destructor: emitters unloaded
// (0x00508BA0, thiscall, `ret 0x4`, 1); when the group is on the list
// 0x00916A38 (0x0045D3A0, thiscall, `ret 0x4`) the count 0x00916A50 drops
// and the group unlinks itself (+0x0 next, +0x4 previous); a callback at
// +0x6C is called (cdecl) with +0x60 and the group when both are set; the
// member at +0x8 goes (0x005081B0, thiscall). FuncInfo 0x008D0298, no try
// blocks. Thiscall, `ret`.
using Dtor5094c0FindFn = unsigned NFS_THISCALL(const void* self,
                                               const void* node);
using Dtor5094c0CallbackFn = void(void* context, void* group);
using Dtor5094c0PlainFn = void NFS_THISCALL(void* self);

void EmitterGroup::ReleaseResources() {
    EmitterGroup* const self = this;
    EmitterGroup* const group = this;
    UnloadEmitters(true);
    if (::nfs::Named<Dtor5094c0FindFn>(&::nfs::stl::RingPositionOf)(
            &EmitterSystem::Current().field_378, self) != 0) {
        ::nfs::StoreWord(&EmitterSystem::Current().field_390, 0,
            static_cast<unsigned>(EmitterSystem::Current().field_390) - 1u);
        unsigned char* const next = group->field_0;
        unsigned char* const prev = group->field_4;
        At<unsigned char*>(prev, 0x0) = next;
        At<unsigned char*>(next, 0x4) = prev;
    }
    void* const context = reinterpret_cast<void*>(group->field_60);
    if (context != nullptr) {
        Dtor5094c0CallbackFn* const callback =
            reinterpret_cast<Dtor5094c0CallbackFn*>(group->field_6c);
        if (callback != nullptr) {
            callback(context, self);
        }
    }
    ::nfs::Named<Dtor5094c0PlainFn>(&::nfs::stl::Drain_5081b0)(
        reinterpret_cast<unsigned char*>(self) + 0x8);
}

void NFS_THISCALL DeleteEmitters_508060(void* self) {
    static_cast<EmitterGroup*>(self)->ClearEmitters();
}
void NFS_THISCALL UnloadEmitters_508ba0(void* self, bool kill) {
    static_cast<EmitterGroup*>(self)->UnloadEmitters(kill);
}
void NFS_THISCALL Destroy_5094c0(void* self) {
    static_cast<EmitterGroup*>(self)->ReleaseResources();
}
}

NFS_BIND_CODE(0x00508060, nfs::render::DeleteEmitters_508060);
NFS_DIAGNOSTIC_CODE(0x00508060, nfs::render::DeleteEmitters_508060);
NFS_BIND_CODE(0x00508ba0, nfs::render::UnloadEmitters_508ba0);
NFS_DIAGNOSTIC_CODE(0x00508ba0, nfs::render::UnloadEmitters_508ba0);
NFS_BIND_CODE(0x005094c0, nfs::render::Destroy_5094c0);
NFS_DIAGNOSTIC_CODE(0x005094c0, nfs::render::Destroy_5094c0);
