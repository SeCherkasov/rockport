#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// SlotInsert, SlotRehash, zSpeech.obj.

namespace nfs::sweep28 {

using ::nfs::audio::SpeechCacheSlot;
using ::nfs::audio::SpeechCacheSlotAt;
using ::nfs::audio::SpeechCacheSlotBytes;
using ::nfs::audio::SpeechCacheFromTable;
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The neighbours in this range that are still the game's own.
void* NFS_THISCALL Grow_7029c0(void* self, unsigned capacity) {
    using Fn = void* NFS_THISCALL(void*, unsigned);
    return ::nfs::CodeAt<Fn>(0x007029c0u)(self, capacity);
}

// The slot of the open-addressed table, and the two readings of it the
// original spells out by hand everywhere.
inline bool SlotEmpty(SpeechCacheSlot* slot) {
    return slot->entry == slot;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00708B70  238 bytes. Insert into the open-addressed table. The probe count
// the home slot carries is raised to the length of the chain this insert had
// to walk, and the load figure at +0x0c keeps twice the longest chain in its
// upper bits and its own low bit untouched.
bool NFS_THISCALL SlotInsert_708b70(void* self, unsigned key0, unsigned key1,
                                    void* value) {
    if (At<unsigned>(self, 0x08) == At<unsigned>(self, 0x04)) {
        Grow_7029c0(self, At<unsigned>(self, 0x04));
    }

    const unsigned capacity = At<unsigned>(self, 0x04);
    unsigned index = key0 % capacity;
    unsigned probes = 0;
    const unsigned home = index * 16;

    SpeechCacheSlot* slot = SpeechCacheSlotBytes(At<void*>(self, 0x00), home);
    if (!SlotEmpty(slot)) {
        for (;;) {
            slot = SpeechCacheSlotAt(At<void*>(self, 0x00), index);
            unsigned k0 = 0;
            unsigned k1 = 0;
            if (!SlotEmpty(slot)) {
                k0 = slot->key_0;
                k1 = slot->key_1;
            }
            if (k0 == key0 && k1 == key1) {
                return false;
            }
            // The initial remainder and every wrap keep index below capacity.
            // Advance the same probe chain without another integer division.
            if (++index == capacity) index = 0;
            ++probes;
            slot = SpeechCacheSlotAt(At<void*>(self, 0x00), index);
            if (SlotEmpty(slot)) {
                break;
            }
        }
    }

    SpeechCacheSlot* const fresh = SpeechCacheSlotAt(At<void*>(self, 0x00), index);
    if (fresh != nullptr) {
        ::nfs::StoreWord<unsigned>(fresh, offsetof(SpeechCacheSlot, key_0), key0);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(fresh, offsetof(SpeechCacheSlot, key_1), key1);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<void*>(fresh, offsetof(SpeechCacheSlot, entry), value);
        __asm__ __volatile__("" : : : "memory");
    }

    SpeechCacheSlot* const home_slot =
        SpeechCacheSlotBytes(At<void*>(self, 0x00), home);
    const unsigned old_span = home_slot->probe_span;
    const unsigned span = old_span < probes ? probes : old_span;
    // 708C27 writes max(span, probes) even when its value is unchanged.
    __asm__ __volatile__("" : : : "memory");
    ::nfs::StoreWord<unsigned>(home_slot, offsetof(SpeechCacheSlot, probe_span), span);
    __asm__ __volatile__("" : : : "memory");

    const unsigned load = At<unsigned>(self, 0x0c);
    if (probes > (load >> 1)) {
        At<unsigned>(self, 0x0c) = (load & 1u) | (probes * 2);
    }
    ++At<unsigned>(self, 0x08);
    return true;
}

// ---------------------------------------------------------------------------
// 0x00708D80  121 bytes. Rebuilding the table over a block of old slots: every
// slot is emptied first -- an empty one points at itself -- and then the
// occupied ones of the old block are inserted back. The block is handed to the
// audio pool afterwards only when the flag says it belongs to us.
void NFS_THISCALL SlotRehash_708d80(void* self, unsigned char* old_data,
                                    unsigned old_capacity, char owned) {
    if (At<unsigned>(self, 0x04) > 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            SpeechCacheSlot* const slot = SpeechCacheSlotBytes(At<void*>(self, 0x00), offset);
            if (slot != nullptr) {
                ::nfs::StoreWord<unsigned>(slot, offsetof(SpeechCacheSlot, key_0), 0u);
                __asm__ __volatile__("" : : : "memory");
                ::nfs::StoreWord<unsigned>(slot, offsetof(SpeechCacheSlot, key_1), 0u);
                __asm__ __volatile__("" : : : "memory");
                ::nfs::StoreWord<void*>(slot, offsetof(SpeechCacheSlot, entry), slot);
                __asm__ __volatile__("" : : : "memory");
                ::nfs::StoreWord<unsigned>(slot, offsetof(SpeechCacheSlot, probe_span), 0u);
                __asm__ __volatile__("" : : : "memory");
            }
            ++index;
            offset += 16;
        } while (index < At<unsigned>(self, 0x04));
    }

    if (old_data == nullptr) {
        return;
    }

    if (old_capacity > 0) {
        SpeechCacheSlot* slot = SpeechCacheSlotBytes(old_data, 0);
        unsigned left = old_capacity;
        do {
            if (!SlotEmpty(slot)) {
                SlotInsert_708b70(self, slot->key_0,
                                  slot->key_1,
                                  slot->entry);
            }
            slot = SpeechCacheSlotBytes(slot, 16u);
            --left;
        } while (left != 0);
    }

    if (owned != 0) {
        audio::AudioFree(audio::kPool, old_data);
    }
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00708b70, nfs::sweep28::SlotInsert_708b70);
NFS_DIAGNOSTIC_CODE(0x00708b70, nfs::sweep28::SlotInsert_708b70);
NFS_BIND_CODE(0x00708d80, nfs::sweep28::SlotRehash_708d80);
NFS_DIAGNOSTIC_CODE(0x00708d80, nfs::sweep28::SlotRehash_708d80);
