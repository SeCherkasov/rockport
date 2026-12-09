#pragma once

#include "core/hook.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

struct Speech_SpeechSampleData;

// Speech::Cache. The two native tables and all fields through +28 are owned
// here; slot lookup/insertion retain their established container interface.
struct SpeechCache {
    volatile unsigned vtable;
    void* volatile speakers;
    void* volatile heap;
    volatile unsigned heapBytes;
    volatile int initialFreeBytes;
    void* volatile samplePool;
    volatile unsigned slotVtable;
    unsigned char* volatile slots;
    volatile unsigned capacity;
    volatile unsigned used;
    volatile unsigned slotFlags;

    SpeechCache* Construct();
    static void* NFS_THISCALL SamplePoolEntry(const SpeechCache*) __attribute__((noipa));
    void Destroy();
    SpeechCache* Delete(const volatile unsigned& flags);
    void Shutdown();
    void Initialize(volatile unsigned& bytes);
    void* Allocate(const volatile unsigned& bytes);
    static bool DiagnosticsEnabled() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return diagnosticsEnabled_ != 0;
#else
        return *reinterpret_cast<const volatile unsigned char*>(0x00992295u) != 0;
#endif
    }
    void* MakeEntry(volatile unsigned* arguments);
    void* Fetch(const volatile unsigned* arguments);
    void* Load(volatile unsigned* arguments);
    void ReleaseSlots();
    void ReleaseIdleSamples();
    void ReleaseUnusedSamples();
    void ReleaseLowUseSamples();
    void ReleaseCachedSamples();
    unsigned NextOccupied(unsigned from, unsigned limit);
    unsigned Budget(volatile unsigned* publishHash = nullptr, unsigned hash = 0);

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static volatile unsigned char diagnosticsEnabled_;
#endif
    enum class EvictionPass { Idle, Unused, LowUse, All };
    void EvictSamples(EvictionPass pass);
    unsigned NextEvictionSlot(unsigned from);
    bool SpeakerReferencesSample(const volatile Speech_SpeechSampleData* sample);
    void RefreshSampleCollection(const volatile Speech_SpeechSampleData* sample);
    Speech_SpeechSampleData* FindSample(unsigned long long folded);
};
static_assert(offsetof(SpeechCache, speakers) == 4);
static_assert(offsetof(SpeechCache, heapBytes) == 0xc);
static_assert(offsetof(SpeechCache, samplePool) == 0x14);
static_assert(offsetof(SpeechCache, slots) == 0x1c);
static_assert(offsetof(SpeechCache, slotFlags) == 0x28);
static_assert(sizeof(SpeechCache) == 0x2c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SpeechCache sharedSpeechCache __asm__("sharedSpeechCache");
#endif

[[gnu::always_inline]] inline SpeechCache& SharedSpeechCache() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sharedSpeechCache;
#else
    return *reinterpret_cast<SpeechCache*>(0x009922c8u);
#endif
}

void* NFS_THISCALL Construct_70d1a0(void*);
void NFS_THISCALL Destruct_7100b0(void*);
void* NFS_THISCALL Delete_711d10(void*, unsigned);
void NFS_THISCALL ReleaseBucketTable_70ffa0(void*);
void NFS_THISCALL InitCache_70f500(void*, unsigned);
void* NFS_THISCALL Alloc_709f00(void*, int, unsigned);
void* NFS_THISCALL MakeEntry_70e880(void*, const void*, unsigned);
void* NFS_THISCALL Fetch_70f610(void*, void*, const unsigned*);
void* NFS_THISCALL Load_70f6d0(void*, void*, const unsigned*);
}
