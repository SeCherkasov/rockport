#include "game/audio/speech/speech_pending_queue.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL DropEntry_70d1f0(void* self, void* entry);
}
namespace nfs::audio {
void NFS_THISCALL StoreAt_4b1d90(void* self, void* item, unsigned char slot);
}
namespace nfs::sweep28 {
unsigned NFS_THISCALL SlotFind_705980(void* self, unsigned key0, unsigned key1);
}
namespace nfs::sweep29 {
long long NFS_STDCALL InterleaveBits_6fff90(int first, int second);
}

namespace nfs::audio {
namespace {

constexpr unsigned kRecordBytes = 0x2cu;

template<class T> volatile T& At(void* base, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}

// Keep the established provider signatures, including EDX:EAX interleave and
// the table's low-key-word-first lookup. No cache provider is reinterpreted.
using SpanFn = unsigned(unsigned char* first, unsigned char* last);
using LookupFn = void* NFS_THISCALL(void* self, void* owner, const unsigned* record);
using StoreFn = void NFS_THISCALL(void* self, void* item, unsigned char slot);
using DropFn = void NFS_THISCALL(void* self, void* entry);
using InterleaveFn = long long NFS_STDCALL(int first, int second);
using SlotFindFn = unsigned NFS_THISCALL(void* self, unsigned key0, unsigned key1);

void* CacheSlotTable() {
    return const_cast<unsigned char**>(&SharedSpeechCache().slots);
}

} // namespace

bool SpeechPendingQueue::Prepare(DrainOperation& operation) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0u)
        return false;

    unsigned char* record = Global<unsigned char*>(NFS_AT(bss_00993C44, 0x8));
    if (record == nullptr)
        return false;

    unsigned char* last = Global<unsigned char*>(NFS_AT(bss_00993C44, 0xc));
    const int span = static_cast<int>(last - record) / 0x2c;
    if (span == 0)
        return false;

    if (static_cast<unsigned>(span) > 1u) {
        CodeAt<SpanFn>(0x00711900u)(record, last);
        last = Global<unsigned char*>(NFS_AT(bss_00993C44, 0xc));
        record = Global<unsigned char*>(NFS_AT(bss_00993C44, 0x8));
    }
    operation.record = record;
    return record != last;
}

void SpeechPendingQueue::ResolveFront(DrainOperation& operation) {
    unsigned char* const record = operation.record;
    void* const found = Named<LookupFn>(&Load_70f6d0)(
        &SharedSpeechCache(), operation.requester, reinterpret_cast<const unsigned*>(record));
    if (found != nullptr) {
        void* const sink = At<void*>(record, 0x20);
        if (sink != nullptr) {
            Named<StoreFn>(&StoreAt_4b1d90)(sink, found, At<unsigned char>(record, 0x28));
        } else if (static_cast<Speech_SpeechSampleData*>(found)->field_19 == 0) {
            Named<DropFn>(&attrib::DropEntry_70d1f0)(&SharedSpeechCache(), found);
        }
    } else if (At<void*>(record, 0x20) != nullptr) {
        CreateForSink(operation);
    }
}

void SpeechPendingQueue::CreateForSink(DrainOperation& operation) {
    unsigned char* const record = operation.record;
    void* const made = Named<LookupFn>(&Fetch_70f610)(
        &SharedSpeechCache(), operation.requester, reinterpret_cast<const unsigned*>(record));
    // Fetch can disable audio or mutate the request/table. Read each gate and
    // the eventual sink/slot only at the point it was consumed by 711B90.
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0u)
        return;
    const long long woven = Named<InterleaveFn>(&sweep29::InterleaveBits_6fff90)(
        At<int>(record, 0x0), At<int>(record, 0x4));
    if (woven == 0)
        return;
    const unsigned long long key = static_cast<unsigned long long>(woven);
    const unsigned index = Named<SlotFindFn>(&sweep28::SlotFind_705980)(
        CacheSlotTable(), static_cast<unsigned>(key), static_cast<unsigned>(key >> 32));
    auto* const cache = &SharedSpeechCache();
    if (index >= cache->capacity)
        return;
    unsigned char* const base = cache->slots;
    SpeechCacheSlot* const slot = SpeechCacheSlotAt(base, index);
    void* const held = slot->entry;
    if (held != slot && held != nullptr) {
        Named<StoreFn>(&StoreAt_4b1d90)(
            At<void*>(record, 0x20), made, At<unsigned char>(record, 0x28));
    }
}

bool SpeechPendingQueue::EraseFront(DrainOperation& operation) {
    // The record cursor stays fixed after sorting, even if a provider changes
    // the queue globals. Erase uses a fresh end and the original eleven-word
    // forward copy, then reads end again only when a copy actually occurred.
    unsigned char* const record = operation.record;
    unsigned char* end = Global<unsigned char*>(NFS_AT(bss_00993C44, 0xc));
    unsigned char* source = record + kRecordBytes;
    if (source != end) {
        unsigned char* destination = record;
        do {
            CopyWords(destination, source, 0xbu);
            source += kRecordBytes;
            destination += kRecordBytes;
        } while (source != end);
        end = Global<unsigned char*>(NFS_AT(bss_00993C44, 0xc));
    }
    end -= kRecordBytes;
    Global<unsigned char*>(NFS_AT(bss_00993C44, 0xc)) = end;
    return record != end;
}

void SpeechPendingQueue::Drain(void* requester) {
    DrainOperation operation{requester, nullptr};
    if (!Prepare(operation))
        return;
    do {
        ResolveFront(operation);
    } while (EraseFront(operation));
}

namespace {
// 711B90: void thiscall, no stack arguments; the known 712F20 client ignores
// the reply. Keep this address entry while source clients use the queue owner.
void NFS_THISCALL DrainPendingSpeech(void* requester) {
    SpeechPendingQueue::Drain(requester);
}
} // namespace
} // namespace nfs::audio

NFS_BIND_CODE(0x00711b90, nfs::audio::DrainPendingSpeech);
NFS_DIAGNOSTIC_CODE(0x00711b90, nfs::audio::DrainPendingSpeech);
