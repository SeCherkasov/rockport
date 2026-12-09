#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/audio/speech/speech_cache.h"

// VacateSlot, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

}  // namespace


// 0x00705D50. A slot given up in an open table that keeps, in the fourth word
// of every sixteen byte entry, how far that entry sits from where it hashed.
//
// Three pieces, in the order the original runs them.
//
// First, when the slot asked for is the one being vacated and it is already at
// distance nought, a fresh slot is hunted for: start a whole span back from the
// target, walk forward while the entries are nearer their home than the
// shrinking budget, and answer minus one if the budget runs out.
//
// Second, the entry at the slot's own home is moved onto the target unless it
// is already there, and its old place is blanked -- nought, nought, and the
// address of the place itself in the third word, which is how this table spells
// empty.
//
// Third, the slot's distance is set to the last offset within its old run whose
// entry still hashes back to it, or nought if there is none; an entry that is
// empty counts as hashing to nought. Then, only if the run was exactly as long
// as the table's own recorded reach and both the target and the new distance
// are shorter than it, that reach is recomputed from scratch by a pass over
// every entry -- it is stored doubled with a flag in the low bit, which is why
// it is read shifted and written shifted.
//
// The answer is the home the entry was moved from, or minus one.
unsigned NFS_THISCALL VacateSlot_705d50(void* self, unsigned slot,
                                        unsigned target) {
    // `this` is the part at +0x1C of Speech_Cache: 0x0070D1F0 calls
    // 0x00708AE0 at 0x0070D2B1 with ecx at +0x1C of its own `this`, and
    // 0x00708AE0 hands it on unchanged to 0x00705D50.
    auto* const obj = SpeechCacheFromTable(self);
    const unsigned capacity = obj->field_20;

    if (slot == target) {
        unsigned char* const base = obj->field_1c;
        if (SpeechCacheSlotAt(base, target)->probe_span == 0) {
            unsigned budget = obj->field_28 >> 1;
            unsigned probe = (capacity - budget + target) % capacity;
            if (SpeechCacheSlotAt(base, probe)->probe_span < budget) {
                while (budget != 0) {
                    probe = (probe + 1u) % capacity;
                    --budget;
                    unsigned char* const here = obj->field_1c;
                    if (SpeechCacheSlotAt(here, probe)->probe_span >= budget) {
                        break;
                    }
                }
            }
            if (budget == 0) {
                return 0xffffffffu;
            }
            slot = probe;
        }
    }

    unsigned char* const table = obj->field_1c;
    const unsigned span = SpeechCacheSlotAt(table, slot)->probe_span;
    const unsigned home = (slot + span) % capacity;
    if (target != home) {
        SpeechCacheSlot* const from = SpeechCacheSlotAt(table, home);
        SpeechCacheSlot* const to = SpeechCacheSlotAt(table, target);
        ::nfs::StoreWord<unsigned>(to, offsetof(SpeechCacheSlot, key_0), from->key_0);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(to, offsetof(SpeechCacheSlot, key_1), from->key_1);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<void*>(to, offsetof(SpeechCacheSlot, entry), from->entry);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(from, offsetof(SpeechCacheSlot, key_0), 0u);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<unsigned>(from, offsetof(SpeechCacheSlot, key_1), 0u);
        __asm__ __volatile__("" : : : "memory");
        ::nfs::StoreWord<void*>(from, offsetof(SpeechCacheSlot, entry), from);
        __asm__ __volatile__("" : : : "memory");
    }

    unsigned best = 0;
    if (span > 1u) {
        // 705DDC reloads capacity after the potentially aliased copy.
        const unsigned scan_capacity = obj->field_20;
        for (unsigned step = 1u; step < span; ++step) {
            SpeechCacheSlot* const walk = SpeechCacheSlotAt(
                obj->field_1c, (slot + step) % scan_capacity);
            unsigned key = 0;
            if (walk->entry != walk) {
                key = walk->key_0;
            }
            if (key % scan_capacity == slot) {
                best = step;
            }
        }
    }

    ::nfs::StoreWord<unsigned>(SpeechCacheSlotAt(obj->field_1c, slot),
        offsetof(SpeechCacheSlot, probe_span), best);
    __asm__ __volatile__("" : : : "memory");

    const unsigned packed = obj->field_28;
    const unsigned reach = packed >> 1;
    if (span != reach) {
        return home;
    }
    unsigned char* const again = obj->field_1c;
    if (SpeechCacheSlotAt(again, target)->probe_span >= reach) {
        return home;
    }
    if (best >= span) {
        return home;
    }
    obj->field_28 = packed & 1u;
    if (obj->field_20 == 0) {
        return home;
    }
    SpeechCacheSlot* cursor = SpeechCacheSlotBytes(again, 0);
    unsigned index = 0;
    do {
        const unsigned now = obj->field_28;
        if ((now >> 1) >= reach) {
            return home;
        }
        const unsigned held = cursor->probe_span;
        if (held > (now >> 1)) {
            obj->field_28 = held * 2u | (now & 1u);
        }
        ++index;
        cursor = SpeechCacheSlotBytes(cursor, 0x10u);
    } while (index < obj->field_20);
    return home;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00705d50, nfs::audio::VacateSlot_705d50);
NFS_DIAGNOSTIC_CODE(0x00705d50, nfs::audio::VacateSlot_705d50);
