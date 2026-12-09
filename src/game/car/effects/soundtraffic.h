#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// SoundTraffic extends the accepted SoundCar storage with the source at +0x98.
// Construction6B47C0, protocol6A40C0 and deleting6B48A0 prove this layout.
struct __attribute__((may_alias)) SoundTraffic {
    static void* NFS_THISCALL ConstructEntry(void*, void* parameters, void* mode);
    static void* CreateEntry(void* parameters);
    static void NFS_THISCALL BehaviorChangedEntry(void*, const void* message);
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);

    void OnBehaviorChanged(const void* message);
    void ResolveTrafficSource(void* bindings);

    volatile unsigned primaryTable;
    unsigned char unk_04[4];
    volatile unsigned secondaryTable;
    unsigned char unk_0c[0x28];
    void* volatile behaviorOwner;
    unsigned char unk_38[0x14];
    volatile unsigned listenerTable;
    unsigned char unk_50[4];
    volatile unsigned taskListenerTable;
    unsigned char unk_58[0x40];
    void* volatile trafficSource;

private:
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* DeleteIncoming(SoundTraffic*, const volatile unsigned char* originalFlags);
};
static_assert(offsetof(SoundTraffic, primaryTable) == 0);
static_assert(offsetof(SoundTraffic, secondaryTable) == 8);
static_assert(offsetof(SoundTraffic, behaviorOwner) == 0x34);
static_assert(offsetof(SoundTraffic, listenerTable) == 0x4c);
static_assert(offsetof(SoundTraffic, taskListenerTable) == 0x54);
static_assert(offsetof(SoundTraffic, trafficSource) == 0x98);
static_assert(sizeof(SoundTraffic) == 0x9c);

}  // namespace nfs::car
