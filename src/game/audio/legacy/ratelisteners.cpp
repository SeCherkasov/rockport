#include "core/hook.h"
#include "core/original.h"
#include "game/audio/device/audio_rate_listener.h"
#include "game/audio/original_data/objects.h"

// The listeners on the list at 0x009C1B5C (each node: next at +0x0, the
// callback at +0x8, its context at +0xC), told by the mixer pump
// PumpMix_82049e (audio/movevoicetoidle.cpp) whenever the rounded tick at
// 0x009C1B58 moves.

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0081BB18, 45 bytes. When the tick at 0x009C1B58 differs from the one
// last seen at 0x009C1B60, the new one is kept and every node of the list
// is called with its context, the next link read before the call. Cdecl,
// no arguments, bare `ret`; the caller does not read eax.
void NotifyTick_81bb18() {
    const int tick = Global<int>(NFS_AT(bss_009C1B58));
    if (tick == Global<int>(NFS_AT(bss_009C1B60))) {
        return;
    }
    Global<int>(NFS_AT(bss_009C1B60)) = tick;
    auto* node = Global<AudioRateListenerNode*>(NFS_AT(bss_009C1B5C));
    while (node != nullptr) {
        auto* const next = node->next;
        node->callback(node->context);
        node = next;
    }
}

// 0x0081F98A, 44 bytes: the listener BindModule_81ab36 puts on the list
// in its fixed node 0x009C1BF4 (callback at 0x009C1BFC); glued after the
// `ret` of UnloadSlot_81f86b. While the byte at 0x009C1BF2 is raised the
// tick is only counted in the byte at 0x009C1BF1. Otherwise every node of
// the second list at 0x009C1BE8 is called with its context, the next link
// read before the call. The context is not read, and on the counting path
// eax is left as the caller had it: no answer. Cdecl, bare `ret`.
void Tick_81f98a(void* /*context*/) {
    if (NFS_OBJ(bss_009C1BF2) != 0) {
        NFS_OBJ(bss_009C1BF1) += 1;
        return;
    }
    auto* node = Global<AudioRateListenerNode*>(NFS_AT(bss_009C1BE8));
    while (node != nullptr) {
        auto* const next = node->next;
        node->callback(node->context);
        node = next;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081bb18, nfs::audio::NotifyTick_81bb18);
NFS_DIAGNOSTIC_CODE(0x0081bb18, nfs::audio::NotifyTick_81bb18);
NFS_BIND_CODE(0x0081f98a, nfs::audio::Tick_81f98a);
NFS_DIAGNOSTIC_CODE(0x0081f98a, nfs::audio::Tick_81f98a);
