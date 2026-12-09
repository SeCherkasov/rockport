#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/speech/speech_cache_pool.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/runtime_memory.h"
#include "game/audio/speech/speech_cache_detail.h"
#include "game/runtime/exit_registry.h"
#include "platform/runtime_cleanup.h"

namespace nfs::memory { void HeapFree(void*); }
namespace nfs::stl {
void NFS_THISCALL ListClear_705500(void*);
void NFS_THISCALL ElementFree_70e850(void*);
}
namespace nfs::audio {
void NFS_THISCALL Destruct_709a30(void*);
using namespace cachedetail;
namespace {
void RestoreBase(void* payload) { static_cast<SpeechCache*>(payload)->vtable = BaseTable(); }
struct DestroyCredit { SpeechCache* self; volatile int state; };
void ReleaseAcceptedInner(void* payload) {
    Destruct_709a30(static_cast<unsigned char*>(payload) + 0x18);
}
void UnwindDestroy(void* payload) {
    auto& credit = *static_cast<DestroyCredit*>(payload);
    if (credit.state == 1) {
        platform::RunWithRuntimeCleanup(ReleaseAcceptedInner, RestoreBase, credit.self);
    } else if (credit.state == 0) {
        RestoreBase(credit.self);
    }
}
void DestroyBody(void* payload) {
    auto& credit = *static_cast<DestroyCredit*>(payload);
    auto* self = credit.self;
    self->Shutdown();
    self->slotVtable = BaseTable();
    const unsigned char flags = reinterpret_cast<volatile unsigned char&>(self->slotFlags);
    credit.state = 0;
    if ((flags & 1u) == 0) {
        FreeAudio(self->slots);
        self->slots = nullptr; self->capacity = 0;
    }
    const unsigned retained = self->slotFlags & 1u;
    self->used = 0; self->slotFlags = retained;
    RestoreBase(self);
    credit.state = -1;
}

// 70FFBE..CF: HeapFree's argument remains pending through UnregisterPool.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseHeap(void* block) {
    auto* unregister = CodeAt<Unary>(0x00465280);
    const unsigned poolAddress = SpeechCachePoolAddress();
    asm volatile("push %[block]\n\tcall %P[free]\n\t"
                 "mov %[address],%%eax\n\tmov (%%eax),%%eax\n\t"
                 "push %%eax\n\tcall *%[unregister]\n\tadd $8,%%esp"
      : : [block] "m"(block), [free] "i"(&memory::HeapFree),
          [address] "m"(poolAddress), [unregister] "m"(unregister)
      : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

void* NFS_THISCALL SpeechCache::SamplePoolEntry(const SpeechCache* cache) {
    return cache->samplePool;
}

// Startup slot 0x008EAC48 owns the process-wide speech cache.
void DestroySharedSpeechCache() {
    SharedSpeechCache().Destroy();
}

int InitializeSharedSpeechCache() {
    SharedSpeechCache().Construct();
    return runtime::ExitRegistry::RegisterAtExit(DestroySharedSpeechCache);
}

SpeechCache* SpeechCache::Construct() {
    speakers = nullptr; heap = nullptr; heapBytes = 0; initialFreeBytes = 0;
    vtable = OwnTable();
    slots = nullptr; capacity = 0; used = 0; slotFlags = 0;
    slotVtable = SlotTable();
    return this;
}

void SpeechCache::ReleaseSlots() {
    if ((reinterpret_cast<volatile unsigned char&>(slotFlags) & 1) == 0) {
        FreeAudio(slots);
        slots = nullptr; capacity = 0;
    }
    const unsigned retained = slotFlags & 1u;
    used = 0; slotFlags = retained;
}

void SpeechCache::Destroy() {
    vtable = OwnTable();
    // 7100D4 credit1; funclets87FE28 (+18) then87FE20 (outer base).
    DestroyCredit credit{this, 1};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindDestroy, &credit);
}
SpeechCache* SpeechCache::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1) != 0) FreeAudio(this);
    return this;
}

unsigned SpeechCache::NextOccupied(unsigned from, unsigned limit) {
    if (from >= limit) return from;
    unsigned char* slot = slots + from * 16;
    while (Word(slot, 8) == reinterpret_cast<unsigned>(slot)) {
        ++from; slot += 16;
        if (from >= limit) break;
    }
    return from;
}

void SpeechCache::Shutdown() {
    void* held = samplePool;
    if (held != nullptr) ::nfs::memory::SlotPoolManager::DestroyCurrent(held);
    held = heap;
    if (held != nullptr) { ReleaseHeap(held); heap = nullptr; heapBytes = 0; }
    unsigned index = NextOccupied(0, capacity);
    while (index < capacity) {
        auto* slot = slots + index * 16;
        if (Word(slot, 8) == reinterpret_cast<unsigned>(slot)) break;
        // The native rereads the array and the head after its first guard.
        slot = slots + index * 16;
        const unsigned head = Word(slot, 8);
        Free_700120(&::nfs::audio::SharedSpeechCache(),
                    head == reinterpret_cast<unsigned>(slot)
                        ? nullptr : reinterpret_cast<void*>(head));
        const unsigned limit = capacity;
        index = NextOccupied(index + 1, limit);
    }
    ReleaseSlots();
    held = speakers;
    if (held != nullptr) {
        stl::ListClear_705500(held);
        held = speakers;
        if (held != nullptr) { stl::ElementFree_70e850(held); ::nfs::memory::runtime::Release(held); }
    }
    speakers = nullptr;
}
}

NFS_BIND_CODE(0x006fff80, nfs::audio::SpeechCache::SamplePoolEntry);
NFS_DIAGNOSTIC_CODE(0x006fff80, nfs::audio::SpeechCache::SamplePoolEntry);
NFS_BIND_CODE(0x008892e0, nfs::audio::InitializeSharedSpeechCache);
NFS_DIAGNOSTIC_CODE(0x008892e0, nfs::audio::InitializeSharedSpeechCache);
NFS_BIND_CODE(0x0088ebb0, nfs::audio::DestroySharedSpeechCache);
NFS_DIAGNOSTIC_CODE(0x0088ebb0, nfs::audio::DestroySharedSpeechCache);
