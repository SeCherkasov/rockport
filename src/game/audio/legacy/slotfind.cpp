#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/speech/speech_cache_slot.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/speech/speech_cache.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

namespace nfs::sweep28 {

using ::nfs::audio::SpeechCacheSlot;
using ::nfs::audio::SpeechCacheSlotAt;
using ::nfs::audio::SpeechCacheSlotBytes;
using ::nfs::audio::SpeechCacheFromTable;

namespace {

// The slot of the open-addressed table, and the two readings of it the
// original spells out by hand everywhere.
inline bool SlotEmpty(SpeechCacheSlot* slot) {
    return slot->entry == slot;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00705980  147 bytes. Looking a key pair up in the open-addressed table.
// The answer is the slot index, or the capacity when there is none -- which is
// the container's end. The probe count kept in the home slot bounds the walk,
// so a key that was never inserted costs as many steps as the longest chain
// through its home and no more.
unsigned NFS_THISCALL SlotFind_705980(void* self, unsigned key0,
                                      unsigned key1) {
    // `this` is the part at +0x1C of Speech_Cache: 0x0070F610 calls
    // 0x00705980 at 0x0070F63D with ecx at +0x1C of its own `this`.
    auto* const obj = SpeechCacheFromTable(self);
    if (obj->field_24 == 0) {
        return obj->field_20;
    }

    unsigned char* const data = obj->field_1c;
    const unsigned capacity = obj->field_20;
    unsigned index = key0 % capacity;

    const unsigned probes =
        SpeechCacheSlotAt(data, index)->probe_span;
    for (unsigned step = 0; step < probes; ++step) {
        SpeechCacheSlot* const slot = SpeechCacheSlotAt(data, index);
        unsigned k0 = 0;
        unsigned k1 = 0;
        if (!SlotEmpty(slot)) {
            k0 = slot->key_0;
            k1 = slot->key_1;
        }
        if (k0 == key0 && k1 == key1) {
            break;
        }
        // The initial remainder and every wrap keep index below capacity.
        // Advance the same probe chain without another integer division.
        if (++index == capacity) index = 0;
    }

    SpeechCacheSlot* const slot = SpeechCacheSlotAt(data, index);
    unsigned k0 = 0;
    unsigned k1 = 0;
    if (!SlotEmpty(slot)) {
        k0 = slot->key_0;
        k1 = slot->key_1;
    }
    return (k0 == key0 && k1 == key1) ? index : capacity;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00705980, nfs::sweep28::SlotFind_705980);
NFS_DIAGNOSTIC_CODE(0x00705980, nfs::sweep28::SlotFind_705980);
