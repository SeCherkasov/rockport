#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {

int Speech_EventHistory::UseCount(unsigned key) {
    const Usage* const usage = FindUsage(key);
    return usage != nullptr ? usage->useCount : -1;
}

unsigned Speech_EventHistory::ContextBits(unsigned key) {
    const Usage* const usage = FindUsage(key);
    return usage != nullptr ? usage->contextBits : 0u;
}

unsigned* Speech_EventHistory::ReadLastUse(unsigned* out, unsigned key) {
    const Usage* const usage = FindUsage(key);
    *out = usage != nullptr ? usage->lastUse : 0u;
    return out;
}

bool Speech_EventHistory::HasContext(unsigned bit, unsigned key) {
    const Usage* const usage = FindUsage(key);
    if (usage == nullptr || static_cast<unsigned short>(bit) >= 10) {
        return false;
    }
    return (usage->contextBits & (1u << (bit & 0x1fu))) != 0;
}

void Speech_EventHistory::RecordContext(Usage* usage, unsigned short context) {
    if (context < 10) {
        const unsigned short mask = usage->contextBits;
        const unsigned bit = 1u << context;
        if ((mask & bit) == 0) {
            usage->contextBits = static_cast<unsigned short>(mask | bit);
        }
    }
}

Speech_EventHistory::Usage* Speech_EventHistory::RecordUse(
    unsigned key, unsigned short context) {
    Usage* const usage = FindUsage(key);
    if (usage == nullptr) {
        return nullptr;
    }

    // 4CB511 -> 4CB517 -> 4CB51B: capture clock before the 16-bit count update.
    const unsigned heldClock =
        *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
    ++usage->useCount;
    usage->lastUse = heldClock;
    RecordContext(usage, context);
    return usage;
}

} // namespace nfs::audio
