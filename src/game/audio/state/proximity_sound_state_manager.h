#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

// Tracks source sound states near the player; kind6 allocates0x28 bytes.
// The established view also covers the embedded source-record ring.
struct __attribute__((may_alias)) ProximitySoundStateManager {
    static void UpdateSourceProximity(ProximitySoundStateManager*, unsigned rawStep)
        __attribute__((noipa));
    static void NFS_THISCALL UpdateSourceProximityEntry(
        ProximitySoundStateManager*, unsigned rawStep) __attribute__((naked, noipa));

    ProximitySoundStateManager* Construct() __attribute__((noipa));
    void Destroy() __attribute__((noipa));
    ProximitySoundStateManager* Delete(const volatile unsigned& flags) __attribute__((noipa));
    static void* NFS_THISCALL ConstructEntry(void*)
        __attribute__((noipa, force_align_arg_pointer));
    static void NFS_THISCALL DestroyEntry(void*)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL DeleteEntry(void*, unsigned) __attribute__((naked, noipa));

    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    void* field_10;
    unsigned field_14;
    unsigned char field_18;
    unsigned char pad_19[0x7];
    void* field_20;
    unsigned field_24;

private:
    static ProximitySoundStateManager* DeleteIncoming(
        ProximitySoundStateManager*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void UpdateSourceProximityIncoming(
        ProximitySoundStateManager*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(sizeof(ProximitySoundStateManager) == 0x28);
static_assert(offsetof(ProximitySoundStateManager, field_0) == 0x0);
static_assert(offsetof(ProximitySoundStateManager, field_4) == 0x4);
static_assert(offsetof(ProximitySoundStateManager, field_8) == 0x8);
static_assert(offsetof(ProximitySoundStateManager, field_c) == 0xc);
static_assert(offsetof(ProximitySoundStateManager, field_10) == 0x10);
static_assert(offsetof(ProximitySoundStateManager, field_14) == 0x14);
static_assert(offsetof(ProximitySoundStateManager, field_18) == 0x18);
static_assert(offsetof(ProximitySoundStateManager, field_20) == 0x20);
static_assert(offsetof(ProximitySoundStateManager, field_24) == 0x24);

}  // namespace nfs::audio
