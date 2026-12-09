#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

// Sound::AudioEvent, as its methods read it. Offsets are from the bodies at
// 0x004B87A0/0x004B8800; these methods do not prove a complete object extent.
// Further offsets are from the bodies at 0x004AAE70.
struct Sound_AudioEvent {
    static Sound_AudioEvent* Construct(Sound_AudioEvent*, const void* source);
    static Sound_AudioEvent* NFS_THISCALL ConstructEntry(Sound_AudioEvent*, const void*)
        __attribute__((naked, noipa));
    unsigned Destroy();
    static unsigned NFS_THISCALL DestroyEntry(Sound_AudioEvent*)
        __attribute__((naked, noipa));
    static Sound_AudioEvent* Delete(Sound_AudioEvent* self, const volatile unsigned& flags)
        __attribute__((force_align_arg_pointer, noipa));
    static void ReleaseOwned(Sound_AudioEvent* self) __attribute__((noipa));
    static Sound_AudioEvent* NFS_THISCALL DeleteNative(Sound_AudioEvent* self, unsigned flags)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));

    unsigned field_0;
    unsigned char pad_4[0xc];
    unsigned field_10;
    float field_14;
    float field_18;
    unsigned char pad_1c[0x4];
    unsigned field_20;
    float field_24;
    float field_28;
    unsigned char pad_2c[0x4];
    unsigned field_30;
    float field_34;
    float field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;

private:
    struct ConstructionFrame;
    struct DestructionFrame;
    struct LifecycleOperation;
    static Sound_AudioEvent* ConstructIncoming(Sound_AudioEvent*, ConstructionFrame*, const void*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DestroyIncoming(Sound_AudioEvent*, DestructionFrame*, unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void BuildEvent(void*);
    static void ReleaseEvent(void*);
    static void UnwindParameters(void*);
};

static_assert(offsetof(Sound_AudioEvent, field_0) == 0x0);
static_assert(offsetof(Sound_AudioEvent, field_10) == 0x10);
static_assert(offsetof(Sound_AudioEvent, field_14) == 0x14);
static_assert(offsetof(Sound_AudioEvent, field_18) == 0x18);
static_assert(offsetof(Sound_AudioEvent, field_20) == 0x20);
static_assert(offsetof(Sound_AudioEvent, field_24) == 0x24);
static_assert(offsetof(Sound_AudioEvent, field_28) == 0x28);
static_assert(offsetof(Sound_AudioEvent, field_30) == 0x30);
static_assert(offsetof(Sound_AudioEvent, field_34) == 0x34);
static_assert(offsetof(Sound_AudioEvent, field_38) == 0x38);
static_assert(offsetof(Sound_AudioEvent, field_40) == 0x40);

}  // namespace nfs::audio
