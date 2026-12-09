#include "game/audio/speech/speech_reader_storage.h"
#include "game/stl/original_data/low_rdata.h"

#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void NFS_THISCALL FastMemFree(FastMem*, void*, unsigned, const char*);
}
namespace nfs::audio {
namespace {
// Keep the existing sized-free provider void, carrying only its physical EAX.
__attribute__((naked, noipa))
unsigned NFS_THISCALL FreeStorageReply(memory::FastMem*, void*, unsigned, const char*) {
    asm volatile("jmp %c[body]" : : [body] "i"(&memory::FastMemFree) : "memory");
}
unsigned FreeStorage(void* block, unsigned bytes) {
    return FreeStorageReply(reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool)),
        block, bytes, reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
}
}  // namespace

unsigned SpeechReaderStorage::Release() {
    auto& storage = *static_cast<volatile SpeechReaderStorage*>(this);
    if (storage.pending != 0) {
        do {
            const unsigned pending = storage.pending;
            if (pending != 0) {
                const unsigned left = pending - 1u;
                storage.pending = left;
                if (left == 0) storage.unk_0c = 0;
            }
        } while (storage.pending != 0);
    }
    unsigned remaining = storage.count;
    while (remaining != 0) {
        // Read the actual array again after every preceding free callback.
        const unsigned cell = reinterpret_cast<unsigned>(storage.records) +
                              (remaining - 1u) * 4u;
        void* const record = *reinterpret_cast<void* const volatile*>(cell);
        --remaining;
        if (record != nullptr) FreeStorage(record, 0x10u);
    }
    void* const array = storage.records;
    unsigned reply = reinterpret_cast<unsigned>(array);
    if (array != nullptr) {
        const unsigned bytes = storage.count * 4u;
        reply = FreeStorage(array, bytes);
    }
    // These stores follow the final callback and retain the native order.
    storage.count = 0;
    storage.records = nullptr;
    return reply;
}
unsigned NFS_THISCALL SpeechReaderStorage::ReleaseEntry(SpeechReaderStorage* self) {
    return self->Release();
}
unsigned NFS_THISCALL SpeechReaderStorage::DestroyEntry(SpeechReaderStorage*) {
    asm volatile("jmp %c[body]" : : [body] "i"(&SpeechReaderStorage::ReleaseEntry) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00708a50, nfs::audio::SpeechReaderStorage::ReleaseEntry);
NFS_DIAGNOSTIC_CODE(0x00708a50, nfs::audio::SpeechReaderStorage::ReleaseEntry);
NFS_BIND_CODE(0x0070b230, nfs::audio::SpeechReaderStorage::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0070b230, nfs::audio::SpeechReaderStorage::DestroyEntry);
