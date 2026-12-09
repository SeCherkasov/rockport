#include "game/render/geometry/render_pools.h"
#include "game/render/device/scene_effect_settings.h"
#include <bit>
#include "game/render/particles/emission_timer.h"
#include "game/render/particles/emittersystem.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/particle.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::render {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// Unlink one node from the doubly linked ring it sits in, tell it so, and
// hand its storage back to the pool at 0x00916064. The counter at 0x00916A54
// is the number of live nodes across the whole game and is kept by hand.
//
// `owner` is the ring's owner and holds the population at +0x1C; the node
// holds its own reference count at the same offset, which is why the caller
// has to test one and decrement the other.
void RetireEmitter(void* owner, unsigned char* node) {
    using PoolFreeFn = void(void*, void*);

    auto* const emitter = reinterpret_cast<Emitter*>(node);
    unsigned char* const prev = static_cast<unsigned char*>(emitter->previous);
    unsigned char* const next = static_cast<unsigned char*>(reinterpret_cast<Emitter*>(node)->next);
    At<unsigned char*>(prev, 0) = next;
    At<unsigned char*>(next, 4) = prev;
    --static_cast<EmitterGroup*>(owner)->field_1c;

    reinterpret_cast<Emitter*>(node)->ReleaseResources();
    ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(
        *reinterpret_cast<void**>(::nfs::render::kEmitterPool.Address()), node);
    ::nfs::StoreWord(&EmitterSystem::Current().field_394, 0,
        static_cast<unsigned>(EmitterSystem::Current().field_394) - 1u);
}

}  // namespace

// 0x0050AF90 -- thiscall, `ret 0x4`: one float on the stack, the time step.
// Advances every child in the ring at self+0x08 and retires the ones that
// have run out.
//
// Owner fields: +0x08 ring head, +0x18 flags, +0x1C population (16 bit),
// +0x50 the block handed to the weigher, +0x64 its second argument,
// +0x68 a float handed on with every advance.
//
// Node fields: +0x00 next, +0x04 previous, +0x08 an embedded object whose
// first word is the kind, +0x18 flags, +0x1C reference count (16 bit),
// +0x5C flags of the things hanging off it, +0x80 a second ring head.
//
// Flag bits used: owner 0x0010 enables the whole body, 0x20000 forces the
// answer of the weigher to one, bit 18 is negated into the weigher's third
// argument, bit 19 retires every unreferenced child unconditionally. On a
// node, 0x0010 enables the child's own advance and 0x0008 records that its
// dependants have already been marked.
//
// 0x3F333333 is 0.7f. It is handed over as the word the original pushes:
// the weigher's parameter is only ever these four bytes, and nothing here
// depends on reading them as a number.
//
// Two things are reproduced rather than tidied.
//
// The sum of the child's answer and the step is compared against zero at
// eighty bits but handed on rounded to a float -- `fst` writes the narrow
// copy, `fcomp` reads the wide one, and near zero the two disagree.
//
// The reference count at node+0x1C is read a second time, after the kind-6
// arm may already have freed the node. That is a read of released pool
// storage, and it is the original's. It is left alone here because the arm is
// only reachable when the owner's bit 19 is set at the same time as a child
// of kind six goes unreferenced, and changing the condition would change
// which nodes survive.
void EmitterGroup::Update(unsigned timeStepBits) {
    EmitterGroup* const self = this;
    EmitterGroup* const group = this;

    if (::nfs::render::ParticleEmissionEnabled() == 0) {
        return;
    }

    const unsigned flags = group->field_18;
    if (((flags >> 4) & 1u) == 0) {
        return;
    }

    unsigned char enabled;
    if ((flags & 0x20000u) != 0) {
        enabled = 1;
    } else {
        enabled = EmitterSystem::Current().IsWithinRange(
            &group->field_50,
            std::bit_cast<float>(group->field_64),
            (~(flags >> 0x12)) & 1u,
            std::bit_cast<float>(0x3f333333u));
    }

    unsigned char* const head = reinterpret_cast<unsigned char*>(&group->field_8);
    unsigned char* node = *reinterpret_cast<unsigned char**>(head);
    if (node == head) {
        return;
    }

    for (;;) {
        unsigned char* const next = static_cast<unsigned char*>(reinterpret_cast<Emitter*>(node)->next);

        float measured = 0.0f;
        unsigned char answered = 0;
        if (::nfs::render::ParticleEmissionEnabled() != 0 &&
            ((reinterpret_cast<Emitter*>(node)->field_18 >> 4) & 1u) != 0) {
            answered = static_cast<unsigned char>(
                reinterpret_cast<EmissionTimer*>(node + 8)->Advance(
                    timeStepBits, node, &measured));
        }

        const int kind = static_cast<int>(reinterpret_cast<Emitter*>(node)->field_8);

        if (answered != 0 && enabled != 0) {
            // Native 50B01E forwards the word unchanged; 50B048 first reads it
            // numerically after both gates. Keep that read inside this arm.
            volatile unsigned arithmeticStepBits = timeStepBits;
            const float step = std::bit_cast<float>(
                static_cast<unsigned>(arithmeticStepBits));
            const long double total =
                static_cast<long double>(measured) + static_cast<long double>(step);
            const float narrowed = static_cast<float>(total);
            if (total > 0.0L) {
                reinterpret_cast<Emitter*>(node)->SpawnParticles(
                    narrowed, group->field_68);
            }
        }

        if (kind == 6) {
            if (((reinterpret_cast<Emitter*>(node)->field_18 >> 3) & 1u) == 0) {
                unsigned char* const ring = node + 0x80;
                unsigned char* walk = static_cast<unsigned char*>(reinterpret_cast<Emitter*>(node)->field_80);
                while (walk != ring) {
                    reinterpret_cast<ParticlePrefix*>(walk)->flags |= 1u;
                    walk = static_cast<unsigned char*>(reinterpret_cast<ParticlePrefix*>(walk)->next);
                }
                reinterpret_cast<Emitter*>(node)->field_18 |= 8u;
            }
            if (reinterpret_cast<Emitter*>(node)->field_1c == 0) {
                RetireEmitter(self, node);
            }
        }

        if (((group->field_18 >> 0x13) & 1u) != 0 &&
            reinterpret_cast<Emitter*>(node)->field_1c == 0) {
            RetireEmitter(self, node);
        }

        if (next == head) {
            return;
        }
        node = next;
    }
}

void NFS_THISCALL EmitterGroup_Update(void* self, unsigned timeStepBits) {
    static_cast<EmitterGroup*>(self)->Update(timeStepBits);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x0050af90, nfs::render::EmitterGroup_Update);
NFS_DIAGNOSTIC_CODE(0x0050af90, nfs::render::EmitterGroup_Update);
