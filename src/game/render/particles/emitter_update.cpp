#include "game/render/particles/xbox360_particles.h"
#include "game/render/geometry/render_pools.h"
#include "game/render/device/scene_effect_settings.h"
#include <bit>
#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/emittergroup.h"
#include "core/fill.h"
#include "core/field.h"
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

static bool IsGroupEmpty(unsigned char* group) {
    auto* const source = reinterpret_cast<::nfs::render::EmitterGroup*>(group);
    if (source->field_1c == 0) return true;
    unsigned char* const head = reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::Address>(group) + 8u);
    unsigned total = 0;
    for (unsigned char* member = source->field_8;
         member != head; member = static_cast<unsigned char*>(reinterpret_cast<::nfs::render::Emitter*>(member)->next))
        total += reinterpret_cast<::nfs::render::Emitter*>(member)->field_1c;
    return total == 0;
}

static void ReleaseGroup(unsigned char* group) {
    reinterpret_cast<EmitterGroup*>(group)->ReleaseResources();
    ::nfs::CodeAt<PoolFreeFn>(0x00463ca0u)(Global<void*>(::nfs::render::kEmitterGroupPool.Address()), group);
}

}  // namespace

void EmitterSystem::Update(unsigned timeStepBits) {
    EmitterSystem* const self = this;
    if (static_cast<volatile unsigned char&>(::nfs::render::ParticleEmissionEnabled()) == 0) return;
    ServiceWorldEffects();
    TriggerPlayerEffects();
    UpdateInterestPoints();
    auto* const system = static_cast<::nfs::render::EmitterSystem*>(self);
    unsigned char* const head = reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::Address>(self) + 0x378u);
    unsigned char* group = static_cast<unsigned char*>(system->field_378);
    while (group != head) {
        auto* const source = reinterpret_cast<::nfs::render::EmitterGroup*>(group);
        const unsigned flags = source->field_18;
        __asm__ volatile("" ::: "memory");
        unsigned char* const next = source->field_0;
        __asm__ volatile("" ::: "memory");
        if ((flags & 0x1u) != 0) {
            reinterpret_cast<EmitterGroup*>(group)->Update(timeStepBits);
        } else if ((flags & 0x40000000u) != 0 && (flags & 0x80000u) == 0 &&
                   IsGroupEmpty(group)) {
            const unsigned idle = static_cast<unsigned>(source->field_74) + 1u;
            ::nfs::StoreWord(&source->field_74, 0, idle);
            if (idle > 10)
                reinterpret_cast<EmitterGroup*>(group)->ClearEmitters();
        }
        __asm__ volatile("" ::: "memory");
        if (source->field_1c == 0 &&
            (*reinterpret_cast<unsigned char*>(&source->field_18) & 0x2u) == 0) {
            ReleaseGroup(group);
            // The group is pooled storage; never inspect it after release.
            group = next;
            continue;
        }
        __asm__ volatile("" ::: "memory");
        const unsigned after_flags =
            *reinterpret_cast<volatile unsigned*>(&source->field_18);
        __asm__ volatile("" ::: "memory");
        if (((after_flags >> 19) & 0x1u) != 0 &&
            IsGroupEmpty(group))
            ReleaseGroup(group);
        group = next;
    }
    UpdateParticles(std::bit_cast<float>(timeStepBits));
    xbox360_particles::Update(std::bit_cast<float>(timeStepBits));
}

}  // namespace nfs::render

namespace nfs::frontend {
// 0x0050D320: thiscall, one raw time-step word, RET4.
void NFS_THISCALL Update_50d320(void* self, unsigned timeStepBits) {
    static_cast<::nfs::render::EmitterSystem*>(self)->Update(timeStepBits);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0050d320, nfs::frontend::Update_50d320);
NFS_DIAGNOSTIC_CODE(0x0050d320, nfs::frontend::Update_50d320);
