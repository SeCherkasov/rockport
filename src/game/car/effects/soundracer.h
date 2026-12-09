#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// SoundRacer owns its 0xA0-byte allocation and reuses SoundCar destruction.
// The protocol and lifecycle operations prove the following borrowed fields.
struct __attribute__((may_alias)) SoundRacer {
    static void* CreateEntry(void* source);
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);
    static void* NFS_THISCALL ConstructEntry(void*, void* source, void* extra);
    static void NFS_THISCALL BehaviorChangedEntry(void*, const void* message);
    static void NFS_THISCALL ServiceEntry(void*, void* output);
    static void NFS_THISCALL ServiceTireEntry(void*, void* output, unsigned tire,
                                             int index);

    void OnBehaviorChanged(const void* message);
    void OnService(void* output);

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
    void* volatile serviceSource;
    void* volatile tireSource;

private:
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* DeleteIncoming(SoundRacer*, const volatile unsigned char* originalFlags);
    static void ServiceTireIncoming(SoundRacer*, const volatile unsigned* arguments);
};
static_assert(offsetof(SoundRacer, primaryTable) == 0x00);
static_assert(offsetof(SoundRacer, secondaryTable) == 0x08);
static_assert(offsetof(SoundRacer, behaviorOwner) == 0x34);
static_assert(offsetof(SoundRacer, listenerTable) == 0x4c);
static_assert(offsetof(SoundRacer, taskListenerTable) == 0x54);
static_assert(offsetof(SoundRacer, serviceSource) == 0x98);
static_assert(offsetof(SoundRacer, tireSource) == 0x9c);
static_assert(sizeof(SoundRacer) == 0xa0);

}  // namespace nfs::car
