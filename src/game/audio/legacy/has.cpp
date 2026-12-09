#include "game/time/published_clock_ticks.h"
#include "core/field.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_cache.h"
#include "game/audio/speech/speech_speechsampledata.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep28 {
unsigned NFS_THISCALL SlotFind_705980(void* self, unsigned key0, unsigned key1);
}  // namespace nfs::sweep28
namespace nfs::sweep29 {
long long NFS_STDCALL InterleaveBits_6fff90(int first, int second);
}  // namespace nfs::sweep29



namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The entry of the speech cache at +0x1C that the key `first`, `second`
// names: 0x006FFF90 (stdcall) folds the two words into a sixty-four-bit
// key, zero means none; 0x00705980 (thiscall, `ret 0x8`) gives its index,
// and an index past the count (+0x04), a slot whose entry (+0x08) is the
// slot itself, or a null entry is none too.
void* CacheEntry(void* self, unsigned first, unsigned second) {
    using FoldFn = long long NFS_STDCALL(int first, int second);
    const unsigned long long key = static_cast<unsigned long long>(
        ::nfs::Named<FoldFn>(&::nfs::sweep29::InterleaveBits_6fff90)(static_cast<int>(first),
                                           static_cast<int>(second)));
    if (key == 0u) {
        return nullptr;
    }
    auto* const cache = static_cast<Speech_Cache*>(self);
    void* const table = &cache->field_1c;
    using FindFn = unsigned NFS_THISCALL(void* self, unsigned low,
                                         unsigned high);
    const unsigned index = ::nfs::Named<FindFn>(&::nfs::sweep28::SlotFind_705980)(
        table, static_cast<unsigned>(key), static_cast<unsigned>(key >> 32));
    if (index >= cache->field_20) {
        return nullptr;
    }
    SpeechCacheSlot* const slot = SpeechCacheSlotAt(cache->field_1c, index);
    void* const entry = slot->entry;
    return entry == static_cast<void*>(slot) ? nullptr : entry;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00709E10, 108 bytes. thiscall, `ret 0x8`. No while the flag at
// 0x008F8700 is clear or the cache holds no entry for the key's two words.
// With `loaded` set the answer is whether the entry's byte +0x04 is set;
// without it, yes.
bool NFS_THISCALL Has_709e10(void* self, const unsigned* key,
                             unsigned char loaded) {
    if (Global<unsigned>(NFS_ADDR(::nfs::audio::AudioGates().speechEnabled)) == 0u) {
        return false;
    }
    void* const entry = CacheEntry(self, key[0], key[1]);
    if (entry == nullptr) {
        return false;
    }
    return loaded == 0 ||
           static_cast<Speech_SpeechSampleData*>(entry)->field_4 != 0;
}
// ---------------------------------------------------------------------------
// 0x00709E80, 117 bytes. thiscall, `ret 0x8`, the second word unused. The
// cache entry for the key's first two words, when its +0x00 matches the
// key's third word and its byte +0x04 is set, is touched: +0x08 is
// counted up, +0x1C takes the tick, +0x24 is cleared and +0x18 set. The
// answer is the entry, or null without one.
void* NFS_THISCALL Touch_709e80(void* self, const unsigned* key, unsigned) {
    void* const entry = CacheEntry(self, key[0], key[1]);
    auto* const sample = static_cast<Speech_SpeechSampleData*>(entry);
    if (entry != nullptr && sample->field_0 == key[2] &&
        sample->field_4 != 0) {
        ++sample->field_8;
        sample->field_1c = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
        sample->field_24 = 0u;
        sample->field_18 = 1;
    }
    return entry;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00709e10, nfs::audio::Has_709e10);
NFS_DIAGNOSTIC_CODE(0x00709e10, nfs::audio::Has_709e10);
NFS_BIND_CODE(0x00709e80, nfs::audio::Touch_709e80);
NFS_DIAGNOSTIC_CODE(0x00709e80, nfs::audio::Touch_709e80);
