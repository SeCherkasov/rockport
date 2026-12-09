#pragma once
#include "core/original.h"

namespace nfs::audio {
// Module startup, host memory hooks, and the eight transient module slots.
class MessageBankRuntime final {
public:
    using AllocateHook = void*(unsigned bytes);
    using ReleaseHook = int(void* block);
    // Initialization-gated delivery hooks retain opaque callback signatures.
    static int ScaleSetting(int first, int second, int mode);
    static void ConfigureDelivery(void* callback0, void* notify);
    static void SetDeliveryCallback2(void* callback);
    static void SetDeliveryCallback3(void* callback);
    static void SeedGenerator(unsigned seed);
    static void* AllocateNode(unsigned bytes);
    static void* NFS_STDCALL AllocateNodeWithUnusedWord(unsigned bytes, unsigned unused);
    static void* AllocateNodeLocked(unsigned bytes);
    static int NFS_THISCALL ReleaseNode(void* block);
    // Entries installed in the two allocator-wrapper callback tables.
    static void* NFS_THISCALL InitializeSecondaryAllocatorWrapper(void* storage);
    static void* NFS_THISCALL InitializePrimaryAllocatorWrapper(void* storage);
    static int NFS_THISCALL ReleaseWithSecondaryAllocator(void* unusedSelf,
                                                         void* block, int unused);
    static int NFS_THISCALL ReleaseWithPrimaryAllocator(void* unusedSelf,
                                                       void* block, int unused);
    static void* NFS_STDCALL AllocateWithPrimaryAllocator(unsigned bytes,
                        unsigned unused1, unsigned unused2, unsigned unused3,
                        unsigned unused4);
    static void* CreatePrimary(void* allocator);
    static void* CreateSecondary(void* allocator);
    // Primary allocator publication clears the opposite registry slot first.
    static int PublishPrimary(void* allocator);
    // Publish the secondary registry slot after clearing the primary slot.
    static int PublishSecondary(void* object);
    static int Initialize();
    static void Shutdown();
    static ReleaseHook* Configure(AllocateHook* allocate, ReleaseHook* release);
    static void* Allocate(unsigned bytes);
    static int Release(void* block);
    static void ResetSlots();
private:
    typedef unsigned Word __attribute__((may_alias));
    static unsigned ConfigureDeliveryIncoming(volatile Word* input, unsigned incomingEax);
    static unsigned SetDeliveryCallback2Incoming(volatile Word* input, unsigned incomingEax);
    static unsigned SetDeliveryCallback3Incoming(volatile Word* input, unsigned incomingEax);
    static int ReleaseWithSecondaryAllocatorIncoming(volatile Word* input);
    static int ReleaseWithPrimaryAllocatorIncoming(volatile Word* input);
    static void* AllocateWithPrimaryAllocatorIncoming(volatile Word* input);
    static int PublishPrimaryIncoming(volatile Word* input);
    static int PublishSecondaryIncoming(volatile Word* input);
    static void* AllocateNodeIncoming(volatile Word* input);
    static ReleaseHook* ConfigureIncoming(volatile Word* input);
};
} // namespace nfs::audio
