#include "game/render/device/scene_effect_settings.h"
#include "game/render/particles/emittersystem.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/emitterworldprefix.h"
#include "game/render/geometry/render_pools.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL AdmitNode_50c7b0(void*, Collection*, unsigned);
}
namespace nfs::math { void CopyMatrix4x4_444fe0(void*, const void*); }
namespace nfs::sweep12 {
void DrawXenonEmitters(unsigned, unsigned, unsigned, unsigned,
                       unsigned, unsigned, unsigned, unsigned);
}

namespace nfs::render {
namespace {
template <class T>
volatile T& At(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

inline constexpr unsigned kNodeClassKey = 0xaba86e60u;



}

void EmitterSystem::ClearTransientEffects() {
    auto* const head = reinterpret_cast<unsigned char*>(&field_378);
    auto* node = static_cast<unsigned char*>(field_378);
    while (node != head) {
        auto* const group = reinterpret_cast<EmitterGroup*>(node);
        const unsigned char flags =
            *reinterpret_cast<volatile unsigned char*>(&group->field_18);
        __asm__ volatile("" ::: "memory");
        unsigned char* const next = group->field_0;
        __asm__ volatile("" ::: "memory");
        if ((flags & 2u) == 0) {
            reinterpret_cast<EmitterGroup*>(node)->ReleaseResources();
            CodeAt<void(void*, void*)>(0x00463ca0u)(
                Global<void*>(::nfs::render::kEmitterGroupPool.Address()), node);
        }
        // Keep the port's retained-group progress fix on both branches.
        node = next;
    }
    const unsigned emitterStorage = Global<unsigned>(
        reinterpret_cast<::nfs::Address>(&EmitterSystem::Current().field_390));
    const unsigned groupStorage = Global<unsigned>(
        reinterpret_cast<::nfs::Address>(&EmitterSystem::Current().field_394));
    sweep12::DrawXenonEmitters(0, 0x400, 0, 0x2e, groupStorage, 500,
                              emitterStorage, 200);
}

void EmitterSystem::BeginCinematic() {
    if (EmitterCinematicActive() != 0) return;
    Current().ClearTransientEffects();
    RenderPools::RetainEmitterPages();
    Current().RefreshWorldEffects();
    EmitterCinematicActive() = 1;
}

void EmitterSystem::EndCinematic() {
    if (EmitterCinematicActive() == 0) return;
    Current().ClearTransientEffects();
    RenderPools::ReclaimEmitterPages();
    Current().RefreshWorldEffects();
    EmitterCinematicActive() = 0;
}

unsigned EmitterSystem::RefreshWorldEffects() {
    EmitterSystem* const emitter_system = this;
    void* const self = this;
    void* const sentinel = reinterpret_cast<void*>(reinterpret_cast<::nfs::Address>(self) + 0x380u);
    for (void* node = emitter_system->field_380; node != sentinel;) {
        auto* const reset = static_cast<::nfs::render::WorldEffectResetPrefix*>(node);
        reset->field_26 = 1;
        __asm__ volatile("" ::: "memory");
        reset->field_28 = 0;
        __asm__ volatile("" ::: "memory");
        node = reset->links.next;
    }

    for (unsigned index = 0;; ++index) {
        unsigned char* const cursor = WorldEffectPairAt(index);
        if (cursor == nullptr) break;
        auto* const item = static_cast<::nfs::render::WorldEffectItemPrefix*>(At<void*>(cursor, 0x4));
        if (item == nullptr) __builtin_trap();
        if (item->group == nullptr &&
            item->count != 0 &&
            static_cast<volatile unsigned char&>(::nfs::render::ParticleEmissionEnabled()) != 0) {
            attrib::Collection* const collection =
                attrib::FindCollection(kNodeClassKey, item->key);
            if (collection != nullptr) {
                void* const made = attrib::AdmitNode_50c7b0(
                    &Current(), collection,
                    0x8000000u);
                if (made != nullptr) {
                    void* const carried = item->unk_10;
                    auto* const group = static_cast<::nfs::render::EmitterGroup*>(made);

                    ::nfs::StoreWord(&group->field_60, 0, item);
                    __asm__ volatile("" ::: "memory");
                    group->field_6c = CodeAddress(0x004fdfd0u);
                    __asm__ volatile("" ::: "memory");
                    item->group = made;
                    __asm__ volatile("" ::: "memory");

                    math::CopyMatrix4x4_444fe0(
                        &group->field_20, carried);

                    void* const head = reinterpret_cast<void*>(reinterpret_cast<::nfs::Address>(made) + 8u);
                    for (void* child = group->field_8; child != head;
                         child = static_cast<::nfs::render::Emitter*>(child)->next) {
                        math::CopyMatrix4x4_444fe0(
                            static_cast<::nfs::render::Emitter*>(child)->field_20, carried);
                    }

                    group->field_18 |= 1u;
                }
            }
        }
    }

    return attrib::GameplayManager::RefreshMarkers(attrib::GameplayManager::Current());
}


void NFS_THISCALL KillEverything_50af20(void* self) {
    static_cast<EmitterSystem*>(self)->ClearTransientEffects();
}
void OnStartNis_50d280() { EmitterSystem::BeginCinematic(); }
void OnEndNis_50d2f0() { EmitterSystem::EndCinematic(); }
}  // namespace nfs::render

namespace nfs::attrib {
unsigned NFS_THISCALL EmitterSystem_RefreshWorldEffects(void* self) {
    return static_cast<render::EmitterSystem*>(self)->RefreshWorldEffects();
}
}

NFS_BIND_CODE(0x0050af20, nfs::render::KillEverything_50af20);
NFS_DIAGNOSTIC_CODE(0x0050af20, nfs::render::KillEverything_50af20);
NFS_BIND_CODE(0x0050d170, nfs::attrib::EmitterSystem_RefreshWorldEffects);
NFS_DIAGNOSTIC_CODE(0x0050d170, nfs::attrib::EmitterSystem_RefreshWorldEffects);
NFS_BIND_CODE(0x0050d280, nfs::render::OnStartNis_50d280);
NFS_DIAGNOSTIC_CODE(0x0050d280, nfs::render::OnStartNis_50d280);
NFS_BIND_CODE(0x0050d2f0, nfs::render::OnEndNis_50d2f0);
NFS_DIAGNOSTIC_CODE(0x0050d2f0, nfs::render::OnEndNis_50d2f0);
