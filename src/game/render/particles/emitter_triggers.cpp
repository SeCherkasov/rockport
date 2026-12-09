#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/render/device/scene_effect_settings.h"
#include "game/sim/interface_index_storage.h"
#include "game/attrib/database/database.h"
#include "game/render/particles/emittersystem.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emitter.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math



// TriggerEmitters, zEcstasy.obj.

// Emitter triggers near the player cars (zEcstasy.obj).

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using Object50ce20Fn = void* NFS_THISCALL(void* self);
using Vector50ce20Fn = const float* NFS_THISCALL(void* self);
// 0x00504210 -- cdecl, bare `ret`: writes the triggers in range of the
// point into the list, answers their count.
// 0x0050C7B0 -- thiscall on 0x009166C0, `ret 0x8`.
using CopyMatrix50ce20Fn = void(void* out, const void* in);

constexpr auto kPlayers = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset); };
constexpr auto kPlayerCount = [] { return ::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset); };

void** PlayersEnd() {
    return Global<void**>(NFS_LOCATION_ADDRESS(kPlayers)) + Global<unsigned>(NFS_LOCATION_ADDRESS(kPlayerCount));
}

// 0x0050CEDA..0x0050CF9D: one trigger without a group gets one, bound to the
// trigger's matrix at +0x10, and every emitter of the group is armed.
void ArmTrigger(void* trigger) {
    if (At<void*>(trigger, 0xc) != nullptr ||
        ::nfs::render::ParticleEmissionEnabled() == 0) {
        return;
    }
    void* const collection = ::nfs::attrib::Database::FindCollection(0xaba86e60u, At<unsigned>(trigger, 0x0));
    if (collection == nullptr) {
        return;
    }
    void* const group = ::nfs::render::EmitterSystem::Current().CreateGroup(
            static_cast<::nfs::attrib::Collection*>(collection), 0x0c000000u);
    if (group == nullptr) {
        return;
    }
    auto* const emitter_group = static_cast<::nfs::render::EmitterGroup*>(group);
    void* const matrix = &At<unsigned char>(trigger, 0x10);
    emitter_group->field_60 = reinterpret_cast<unsigned>(trigger);
    emitter_group->field_6c = CodeAddress(0x004fdfd0u);
    At<void*>(trigger, 0xc) = group;
    ::nfs::Named<CopyMatrix50ce20Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(
        &emitter_group->field_20, matrix);

    void* const head = &emitter_group->field_8;
    for (void* node = emitter_group->field_8; node != head;
         node = static_cast<::nfs::render::Emitter*>(node)->next) {
        ::nfs::Named<CopyMatrix50ce20Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(
            &static_cast<::nfs::render::Emitter*>(node)->field_20, matrix);
    }
    emitter_group->field_18 |= 1u;
    for (void* node = emitter_group->field_8; node != head;
         node = static_cast<::nfs::render::Emitter*>(node)->next) {
        void* const owner = static_cast<::nfs::render::Emitter*>(node)->field_7c;
        if (At<void*>(owner, 0x4) != nullptr &&
            At<unsigned char>(xbox360_particles::EmitterAttributeBase(owner), 0x112) != 0) {
            static_cast<::nfs::render::Emitter*>(node)->field_18 |= 1u;
        }
    }
}

}  // namespace

// 0x0050CE20, 449 bytes. For every player in 0x0092D87C[0x0092D884], takes
// the position (slot +0x20) plus the velocity (slot +0x24) scaled by
// 0x008910EC, remaps it to (z, -x, y), collects the triggers in range
// (0x00504210, 64-slot list on the frame) and arms each one that has no
// emitter group yet; then updates the triggers (0x005041A0). cdecl, bare
// `ret`.
void EmitterSystem::TriggerPlayerEffects() {
    for (void** player = Global<void**>(NFS_LOCATION_ADDRESS(kPlayers));
         player != PlayersEnd(); ++player) {
        void* const owner = Slot<Object50ce20Fn>(*player, 0x4)(*player);
        if (owner == nullptr) {
            continue;
        }
        void* const body = Slot<Object50ce20Fn>(owner, 0x54)(owner);
        if (body == nullptr) {
            continue;
        }
        const float* const position =
            Slot<Vector50ce20Fn>(body, 0x20)(body);
        const float* const velocity =
            Slot<Vector50ce20Fn>(body, 0x24)(body);
        const float scale = NFS_OBJ(sharedFloat0p15);
        // 0x0050CE80..0x0050CEB8: each sum is rounded once by its `fstp`.
        float point[4];
        point[0] = static_cast<long double>(velocity[2]) * scale + position[2];
        point[1] =
            -(static_cast<long double>(velocity[0]) * scale + position[0]);
        point[2] = static_cast<long double>(velocity[1]) * scale + position[1];

        void* list[64];
        const int count =
            CollectWorldTriggers(point, list);
        for (int i = 0; i < count; ++i) {
            ArmTrigger(list[i]);
        }
    }
    UpdateWorldTriggerCooldowns();
}

}  // namespace nfs::render

namespace nfs::frontend {
void TriggerEmitters_50ce20() { render::EmitterSystem::TriggerPlayerEffects(); }
}

NFS_BIND_CODE(0x0050ce20, nfs::frontend::TriggerEmitters_50ce20);
NFS_DIAGNOSTIC_CODE(0x0050ce20, nfs::frontend::TriggerEmitters_50ce20);
