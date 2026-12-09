#include "game/sim/cinematic_storage.h"
#include "game/render/scene/vehicle_effect_scale.h"
#include "game/car/original_data/objects.h"
#include "game/car/render/car_render_conn.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/render/particles/emittergroup.h"
#include "game/world/vehicles/vehicle_emitter_effect.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
// Existing 744980 entry: four raw pointer words, thiscall / RET16.
void NFS_THISCALL VehicleRenderConn_Effect_Fire(void*, const float*, void*, void*, void*);
}

namespace nfs::car {
struct __attribute__((may_alias)) CarEffectArguments {
    volatile unsigned holderBits;
    volatile unsigned contextBits;
};
static_assert(sizeof(CarEffectArguments) == 8);

// Prefix of an existing pooled attachment; no allocation or ownership transfer.
struct __attribute__((may_alias)) CarEffectNode {
    CarEffectNode* volatile next;
    unsigned char unk_04[0x4c];
    render::EmitterGroup* volatile emitter;
};
static_assert(offsetof(CarEffectNode, emitter) == 0x50);

struct CarEffectResources {
    unsigned nearKey;
    unsigned zeroKey;
    unsigned markedKey;
    unsigned flaggedKey;
    unsigned plainKey;
};

struct __attribute__((may_alias)) CarEffectResourceRecord {
    unsigned unk_00;
    volatile unsigned resource;
};
static_assert(offsetof(CarEffectResourceRecord, resource) == 4);

namespace {
using EffectFloat = float __attribute__((may_alias));
struct __attribute__((may_alias)) EffectState {
    unsigned char unk_00[0x71];
    volatile unsigned char lampState;
    volatile unsigned char marked;
    unsigned char unk_73[0x1d];
    volatile float amount;
};
static_assert(offsetof(EffectState, lampState) == 0x71);
static_assert(offsetof(EffectState, marked) == 0x72);
static_assert(offsetof(EffectState, amount) == 0x90);


template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

const CarEffectResourceRecord* FindResource(void* collection, unsigned key) {
    const void* value = attrib::GetValuePtr(collection, key, 0);
    if (!value) value = attrib::DefaultValuePtr(12);
    return static_cast<const CarEffectResourceRecord*>(value);
}

void DisableEffect(CarEffectNode& node) {
    auto* emitter = node.emitter;
    if (emitter) emitter->DisableEmission();
}

void DisableRing(CarAttachmentRing& ring) {
    auto* const end = reinterpret_cast<CarEffectNode*>(&ring);
    for (auto* node = reinterpret_cast<CarEffectNode*>(ring.next);
         node != end; node = node->next)
        DisableEffect(*node);
}

void ApplyEffect(CarRenderConn& owner, CarEffectNode& node,
                 unsigned key, unsigned contextBits) {
    // 75634D/3A9/6413/6449/646B load the velocity pointer at each call.
    world::UpdateVehicleEmitter(reinterpret_cast<world::VehicleEmitterEffect*>(&node),
        reinterpret_cast<const float*>(reinterpret_cast<unsigned char*>(&owner) + 0x330),
        key, contextBits, 0x3f800000u, owner.velocity);
}

__attribute__((noipa)) void UpdateEffectsIncoming(
    CarRenderConn* owner, volatile CarEffectArguments* incoming) {
    owner->UpdateEffectsIncoming(*incoming);
}
}  // namespace

const CarEffectResourceRecord* CarRenderConn::ReadEffectResources(CarEffectResources& resources) {
    auto* const collection = reinterpret_cast<unsigned char*>(this) + 0x14;
    resources.nearKey = FindResource(collection, 0x30b2997bu)->resource;
    resources.zeroKey = FindResource(collection, 0xf7b59fc7u)->resource;
    resources.markedKey = FindResource(collection, 0xd9cca9a3u)->resource;
    resources.flaggedKey = FindResource(collection, 0xb699b7beu)->resource;
    // The final +4 load follows the primary head and original context loads.
    return FindResource(collection, 0x60cec115u);
}

void CarRenderConn::DisableAttachedEffects() {
    DisableRing(primaryAttachments);
    DisableRing(secondaryAttachments);
}

void CarRenderConn::UpdatePrimaryEffects(CarEffectNode* node,
    const CarEffectResources& resources, volatile CarEffectArguments& incoming,
    unsigned contextBits) {
    auto* const end = reinterpret_cast<CarEffectNode*>(&primaryAttachments);
    for (; node != end; node = node->next) {
        // Native 756342 reloads the actual holder before each node.
        const auto* holder = reinterpret_cast<const EffectState*>(incoming.holderBits);
        if (holder->lampState != 0) {
            ApplyEffect(*this, *node, resources.plainKey, contextBits);
            continue;
        }

        const unsigned flags = weatherFlags;
        if ((flags & 2u) != 0) {
            attrib::VehicleRenderConn_Effect_Fire(node,
                reinterpret_cast<const float*>(reinterpret_cast<unsigned char*>(this) + 0x330),
                reinterpret_cast<void*>(resources.flaggedKey),
                reinterpret_cast<void*>(0x3f800000u),
                const_cast<float*>(velocity));
            continue;
        }

        const auto& event = reinterpret_cast<const volatile EffectFloat&>(steeringEventBits);
        if ((flags & 0x10u) != 0 && event != 0.0f) {
            ApplyEffect(*this, *node, resources.plainKey, contextBits);
            continue;
        }
        DisableEffect(*node);
    }
}

void CarRenderConn::UpdateSecondaryEffects(const CarEffectResources& resources,
    volatile CarEffectArguments& incoming, unsigned contextBits) {
    auto* const end = reinterpret_cast<CarEffectNode*>(&secondaryAttachments);
    for (auto* node = reinterpret_cast<CarEffectNode*>(secondaryAttachments.next);
         node != end; node = node->next) {
        // The same holder is used for the two comparisons and marked BYTE,
        // but is reacquired on the next node after any callback.
        const auto* holder = reinterpret_cast<const EffectState*>(incoming.holderBits);
        if (resources.zeroKey != 0 && holder->amount <= 0.0f) {
            ApplyEffect(*this, *node, resources.zeroKey, contextBits);
            continue;
        }
        if (resources.nearKey != 0 && holder->amount <= 0.5f) {
            ApplyEffect(*this, *node, resources.nearKey, contextBits);
            continue;
        }
        if (holder->marked != 0) {
            ApplyEffect(*this, *node, resources.markedKey, contextBits);
            continue;
        }
        DisableEffect(*node);
    }
}

void CarRenderConn::UpdateEffectsIncoming(volatile CarEffectArguments& incoming) {
    // 7561C3..1D8 rounds the threshold before eligibility can call out.
    const long double distanceScale = static_cast<volatile float&>(::nfs::render::VehicleEffectScale());
    const unsigned overrideActive = Global<volatile unsigned>(::nfs::sim::CinematicDirectorAddress());
    const volatile float reach = static_cast<float>(distanceScale *
        Global<volatile float>(NFS_AT(carRenderReachAndLodThreshold)));
    if (!CanUpdateSteering(reach, overrideActive)) {
        DisableAttachedEffects();
        return;
    }

    CarEffectResources resources;
    const auto* plainRecord = ReadEffectResources(resources);
    auto* first = reinterpret_cast<CarEffectNode*>(primaryAttachments.next);
    unsigned contextBits = incoming.contextBits;
    // 756326/32C retain head and context before the final record +4 load.
    // Callbacks may change the original context cell; this value stays held.
    asm volatile("" : "+r"(first), "+r"(contextBits) : : "memory");
    resources.plainKey = plainRecord->resource;
    UpdatePrimaryEffects(first, resources, incoming, contextBits);
    UpdateSecondaryEffects(resources, incoming, contextBits);
    weatherFlags &= ~2u;
}

__attribute__((naked, noipa)) void NFS_THISCALL UpdateCarAttachedEffects(
    CarRenderConn*, RenderFrameState*, unsigned) {
    // This borrowed front preserves the real S+4 holder across all callbacks.
    asm volatile(
        "pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[update]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [update] "i"(&UpdateEffectsIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x007561c0, nfs::car::UpdateCarAttachedEffects);
NFS_DIAGNOSTIC_CODE(0x007561c0, nfs::car::UpdateCarAttachedEffects);
