#include "game/audio/speech/speech_cache_owner.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/speech/speech_cache_pool.h"
#include "game/attrib/legacy/speech_speechhashidmap.h"
#include "game/audio/speech/speech_cache_detail.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/attrib/original_data/objects.h"

namespace nfs::audio {
using namespace cachedetail;
namespace {

// Borrowed nodes of the speaker list consulted by the unused-sample pass.
struct SpeakerUseNode {
    SpeakerUseNode* volatile next;
    SpeakerUseNode* previous;
    volatile unsigned key;
};
static_assert(offsetof(SpeakerUseNode, key) == 8);

using EraseSlot = void NFS_THISCALL(void* table, unsigned index);

void ObserveHeap() {
    memory::HeapLargestFreeBlock(Global<volatile unsigned>(SpeechCachePoolAddress()));
}

}  // namespace

unsigned SpeechCache::NextEvictionSlot(unsigned from) {
    const unsigned limit = capacity;
    if (from >= limit) return from;
    auto* slot = SpeechCacheSlotAt(slots, from);
    unsigned index = from;
    do {
        if (At<void*>(slot, 8) != slot) break;
        ++index;
        slot = SpeechCacheSlotBytes(slot, 16u);
    } while (index < limit);
    return index;
}

bool SpeechCache::SpeakerReferencesSample(
    const volatile Speech_SpeechSampleData* sample) {
    auto* const head = At<SpeakerUseNode*>(speakers, 4);
    auto* node = head->next;
    if (node == head) return false;

    const unsigned key = sample->field_c;
    bool referenced = false;
    do {
        if (node->key == key || key == 0xffffu) referenced = true;
        // Native continues traversing after a match; do not short-circuit it.
        node = node->next;
    } while (node != head);
    return referenced;
}

void SpeechCache::RefreshSampleCollection(
    const volatile Speech_SpeechSampleData* sample) {
    attrib::CollectionHandle handle;
    const unsigned key = ::nfs::attrib::SpeechHashIDMap::Lookup(sample->field_10);
    ::nfs::attrib::CollectionHandle::BindSpeech(&handle, key);
    attrib::HandleRelease(&handle);
}

void SpeechCache::EvictSamples(EvictionPass pass) {
    void* const table = const_cast<unsigned char**>(&slots);
    for (unsigned index = NextEvictionSlot(0); index < capacity;
         index = NextEvictionSlot(index + 1u)) {
        auto* const checkedSlot = SpeechCacheSlotAt(slots, index);
        if (At<void*>(checkedSlot, 8) == checkedSlot) break;

        // Reload the slot base and entry independently, as native does.
        auto* const freshSlot = SpeechCacheSlotAt(slots, index);
        void* const value = At<void*>(freshSlot, 8);
        auto* const sample = static_cast<volatile Speech_SpeechSampleData*>(
            value == freshSlot ? nullptr : value);
        if (sample->field_18 != 0 || sample->field_4 == 0) continue;
        const bool hasPayload = sample->field_19 != 0;
        if (pass == EvictionPass::Idle ? hasPayload : !hasPayload) continue;
        if (pass == EvictionPass::LowUse && static_cast<int>(sample->field_8) >= 2) continue;
        if (pass == EvictionPass::Unused && SpeakerReferencesSample(sample)) continue;

        if (pass == EvictionPass::Idle &&
            Global<volatile unsigned>(NFS_AT(bss_00992298)) != 0) {
            RefreshSampleCollection(sample);
        }
        Free_700120(&::nfs::audio::SharedSpeechCache(),
                    const_cast<Speech_SpeechSampleData*>(sample));
        CodeAt<EraseSlot>(0x00708ae0u)(table, index);
    }
}

void SpeechCache::ReleaseIdleSamples() {
    EvictSamples(EvictionPass::Idle);
    auto& counter = Global<volatile unsigned>(NFS_AT(bss_0099229C));
    counter = counter + 1u;
}

void SpeechCache::ReleaseUnusedSamples() {
    ObserveHeap();
    EvictSamples(EvictionPass::Unused);
    ObserveHeap();
    auto& counter = Global<volatile unsigned>(NFS_AT(bss_009922A4));
    counter = counter + 1u;
}

void SpeechCache::ReleaseLowUseSamples() {
    ObserveHeap();
    EvictSamples(EvictionPass::LowUse);
    ObserveHeap();
    auto& counter = Global<volatile unsigned>(NFS_AT(bss_009922A0));
    counter = counter + 1u;
}

void SpeechCache::ReleaseCachedSamples() {
    ObserveHeap();
    EvictSamples(EvictionPass::All);
    ObserveHeap();
    auto& counter = Global<volatile unsigned>(NFS_AT(bss_009922A8));
    counter = counter + 1u;
}

// Ordinary entry functions preserve the existing thiscall/no-word boundaries.
void NFS_THISCALL ReleaseIdleSpeechSamples(SpeechCache* self) {
    self->ReleaseIdleSamples();
}
void NFS_THISCALL ReleaseUnusedSpeechSamples(SpeechCache* self) {
    self->ReleaseUnusedSamples();
}
void NFS_THISCALL ReleaseLowUseSpeechSamples(SpeechCache* self) {
    self->ReleaseLowUseSamples();
}
void NFS_THISCALL ReleaseCachedSpeechSamples(SpeechCache* self) {
    self->ReleaseCachedSamples();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0070d2f0, nfs::audio::ReleaseIdleSpeechSamples);
NFS_DIAGNOSTIC_CODE(0x0070d2f0, nfs::audio::ReleaseIdleSpeechSamples);
NFS_BIND_CODE(0x0070d570, nfs::audio::ReleaseUnusedSpeechSamples);
NFS_DIAGNOSTIC_CODE(0x0070d570, nfs::audio::ReleaseUnusedSpeechSamples);
NFS_BIND_CODE(0x0070d3e0, nfs::audio::ReleaseLowUseSpeechSamples);
NFS_DIAGNOSTIC_CODE(0x0070d3e0, nfs::audio::ReleaseLowUseSpeechSamples);
NFS_BIND_CODE(0x0070d4b0, nfs::audio::ReleaseCachedSpeechSamples);
NFS_DIAGNOSTIC_CODE(0x0070d4b0, nfs::audio::ReleaseCachedSpeechSamples);
