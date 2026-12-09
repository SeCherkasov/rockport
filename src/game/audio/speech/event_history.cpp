#include "game/audio/speech/speech_eventhistory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
using Entry = Speech_EventHistory::Entry;

// These are native 32-bit byte addresses, including wrapped count*12 spans.
// Do not replace them with a pointer subtraction or an array-size policy.
Entry* AdvanceBytes(Entry* entry, unsigned bytes) {
    return reinterpret_cast<Entry*>(reinterpret_cast<unsigned>(entry) + bytes);
}

// Existing sorted-record lower-bound boundary: begin, end, probe, predicate.
// Its algorithm and storage ownership are outside EventHistory's operations.
using LowerBound = Entry*(Entry* begin, Entry* end, const Entry* probe, unsigned predicate);
} // namespace

void Speech_EventHistory::ResetUsage() {
    const unsigned initialSpan = count * 12u;
    Entry* cursor = entries;
    Entry* end = AdvanceBytes(cursor, initialSpan);
    if (cursor == end) {
        return;
    }
    do {
        // Keep the key. These three stores have distinct native widths/order.
        cursor->usage.useCount = 0;
        cursor->usage.lastUse = 0;
        cursor->usage.contextBits = 0;

        // The writes may alias this prefix. Count precedes the fresh base read.
        const unsigned span = count * 12u;
        Entry* const currentBase = entries;
        cursor = AdvanceBytes(cursor, 12u);
        end = AdvanceBytes(currentBase, span);
    } while (cursor != end);
}

Speech_EventHistory::Usage* Speech_EventHistory::FindUsage(unsigned key) {
    const unsigned span = count * 12u;
    Entry* const begin = entries;
    Entry probe{key, {0, 0, 0}};
    Entry* const found = CodeAt<LowerBound>(0x004c71a0u)(
        begin, AdvanceBytes(begin, span), &probe, 0);

    // Lower-bound can change the owner. Native retains the original span,
    // rereads entries, and tests the found key only after the end comparison.
    Entry* const currentEnd = AdvanceBytes(entries, span);
    if (found == currentEnd || static_cast<volatile Entry*>(found)->key != key) {
        return nullptr;
    }
    return &found->usage;
}

// Ordinary explicit-self thiscall entries keep the established native seats;
// working callers use the typed owner methods above.
void NFS_THISCALL EventHistoryReset_4ba9e0(void* self) {
    static_cast<Speech_EventHistory*>(self)->ResetUsage();
}
Speech_EventHistory::Usage* NFS_THISCALL EventHistoryFind_4cb3f0(void* self, unsigned key) {
    return static_cast<Speech_EventHistory*>(self)->FindUsage(key);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004ba9e0, nfs::audio::EventHistoryReset_4ba9e0);
NFS_DIAGNOSTIC_CODE(0x004ba9e0, nfs::audio::EventHistoryReset_4ba9e0);
NFS_BIND_CODE(0x004cb3f0, nfs::audio::EventHistoryFind_4cb3f0);
NFS_DIAGNOSTIC_CODE(0x004cb3f0, nfs::audio::EventHistoryFind_4cb3f0);
