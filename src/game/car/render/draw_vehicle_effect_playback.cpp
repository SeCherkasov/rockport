#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/memory/runtime_memory.h"
#include "game/car/render/draw_vehicle_effect_playback.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "game/containers/linked_list.h"
#include "game/sim/effect.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void NFS_THISCALL ListIncsize(void* list, unsigned count); }

namespace nfs::car {
namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class Fn> Fn* Entry(unsigned table, unsigned offset) {
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
using GetInformation = void* NFS_THISCALL(void*);
using GetSource = unsigned NFS_THISCALL(void*);
}  // namespace

struct __attribute__((may_alias)) KeyedDrawVehicleEffect {
    sim::SimEffect effect;
    volatile DrawEffectWord key;
};
static_assert(offsetof(KeyedDrawVehicleEffect, key) == 0x58);
static_assert(sizeof(KeyedDrawVehicleEffect) == 0x5c);

struct DrawVehicleEffectPlaybackState {
    DrawVehicleResources* owner;
    volatile DrawVehicleEffectArguments* incoming;
    unsigned key;
    volatile bool allocationOwned = false;
};

KeyedDrawVehicleEffect* DrawVehicleEffectPlayback::FindEffect(
    DrawVehicleResources& owner, unsigned key) {
    auto* const head = owner.effectsHead;
    for (auto* node = head->next; node != head; node = node->next) {
        auto* const effect = static_cast<KeyedDrawVehicleEffect*>(node->effect);
        if (effect->key == key) return effect;
    }
    return nullptr;
}

KeyedDrawVehicleEffect* DrawVehicleEffectPlayback::CreateEffect(
    DrawVehicleEffectPlaybackState& state) {
    auto* const owner = Held(state.owner);
    const unsigned key = Held(state.key);
    auto* const allocation = static_cast<KeyedDrawVehicleEffect*>(
        memory::runtime::Allocate(sizeof(KeyedDrawVehicleEffect)));
    state.incoming->keyOrEffect = reinterpret_cast<unsigned>(allocation);
    state.allocationOwned = true;
    if (allocation) {
        void* const info = Entry<GetInformation>(owner->objectTable, 0x44)(owner);
        // Native captures the new table before reading the returned record.
        const unsigned table = Held(owner->objectTable);
        const unsigned kind = *reinterpret_cast<const volatile DrawEffectWord*>(
            static_cast<unsigned char*>(info) + 4);
        const unsigned source = Entry<GetSource>(table, 0xc)(owner);
        sim::SimEffect::Initialize(allocation, reinterpret_cast<void*>(source), kind);
        allocation->effect.link.table = NFS_AT(rdata_008AB8F8, 0xbc);
        allocation->key = key;
    }
    return allocation;
}

void DrawVehicleEffectPlayback::AppendEffect(DrawVehicleEffectPlaybackState& state,
                                            KeyedDrawVehicleEffect* effect) {
    auto* const list = reinterpret_cast<unsigned char*>(state.owner) + 0x1c;
    auto* const head = Held(state.owner->effectsHead);
    auto* const previous = Held(head->previous);
    state.allocationOwned = false;
    state.incoming->keyOrEffect = reinterpret_cast<unsigned>(effect);
    // The native node constructor borrows the repurposed original S+4 cell.
    auto* const value = const_cast<const DrawEffectWord*>(&state.incoming->keyOrEffect);
    auto* const node = Held(reinterpret_cast<DrawVehicleEffectNode*>(
        containers::NodeList::CreateValueNode(head, previous, value)));
    stl::ListIncsize(list, 1);
    head->previous = node;
    node->previous->next = node;
}

void DrawVehicleEffectPlayback::Run(void* payload) {
    auto& state = *static_cast<DrawVehicleEffectPlaybackState*>(payload);
    auto* effect = FindEffect(*state.owner, state.key);
    if (!effect) {
        effect = Held(CreateEffect(state));
        AppendEffect(state, effect);
    }
    auto* const heldEffect = Held(effect);
    // These are genuine late incoming cells, in native load order.
    const unsigned flag = state.incoming->flag;
    const unsigned heading = state.incoming->heading;
    const unsigned origin = state.incoming->origin;
    const unsigned subject = state.incoming->subject;
    // The accepted Set contract consumes the low flag byte.
    heldEffect->effect.Set(reinterpret_cast<void*>(subject),
        reinterpret_cast<const void*>(origin), reinterpret_cast<const void*>(heading),
        0u, static_cast<unsigned char>(flag), 0u);
}

void DrawVehicleEffectPlayback::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<DrawVehicleEffectPlaybackState*>(payload);
    if (!state.allocationOwned) return;
    state.allocationOwned = false;
    // Original 87E130 reads this actual cell, not a private allocation copy.
    ::nfs::memory::runtime::Release(reinterpret_cast<void*>(state.incoming->keyOrEffect));
}

void DrawVehicleEffectPlayback::PlayIncoming(DrawVehicleResources& owner,
    volatile DrawVehicleEffectArguments& incoming) {
    const unsigned emptyKey = *reinterpret_cast<const volatile DrawEffectWord*>(
        NFS_AT(sharedNullGameKey));
    const unsigned key = incoming.keyOrEffect;
    if (key == emptyKey) return;
    DrawVehicleEffectPlaybackState state{Held(&owner), &incoming, Held(key)};
    platform::RunWithRuntimeCleanup(Run, ReleaseAllocation, &state);
}

__attribute__((noipa, used)) static void PlayArguments(
    DrawVehicleResources* owner, volatile DrawVehicleEffectArguments* incoming) {
    DrawVehicleEffectPlayback::PlayIncoming(*owner, *incoming);
}

__attribute__((naked)) void NFS_THISCALL DrawVehicleEffectPlayback::Play(
    void*, unsigned, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[play]; addl $8,%%esp; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret $20"
        : : [play] "i"(&PlayArguments) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006bb7f0, nfs::car::DrawVehicleEffectPlayback::Play);
NFS_DIAGNOSTIC_CODE(0x006bb7f0, nfs::car::DrawVehicleEffectPlayback::Play);
