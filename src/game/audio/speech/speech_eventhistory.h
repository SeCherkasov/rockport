#pragma once

#include <cstddef>

namespace nfs::audio {

// 0x008892A0 initializes the two dispatch tables; the second is at +0xc70.
struct Speech_EventHistory {
    struct Usage {
        volatile unsigned lastUse;
        volatile unsigned short useCount;
        volatile unsigned short contextBits;
    };
    struct Entry {
        unsigned key;
        Usage usage;
    };

    void** dispatch;
    Entry* volatile entries;
    unsigned capacity;
    volatile unsigned count;
    unsigned char unk_10[0xc60];
    unsigned secondaryDispatch;
    unsigned char unk_c74[4];

    void InitializeFromCollections();
    void ResetUsage();
    Usage* FindUsage(unsigned key);

    int UseCount(unsigned key);
    unsigned ContextBits(unsigned key);
    unsigned* ReadLastUse(unsigned* out, unsigned key);
    bool HasContext(unsigned bit, unsigned key);
    Usage* RecordUse(unsigned key, unsigned short context);

private:
    void InsertInitialEntry(const Entry& entry);
    static void RecordContext(Usage* usage, unsigned short context);
};
static_assert(sizeof(Speech_EventHistory::Usage) == 8);
static_assert(offsetof(Speech_EventHistory::Usage, useCount) == 4);
static_assert(offsetof(Speech_EventHistory::Usage, contextBits) == 6);
static_assert(sizeof(Speech_EventHistory::Entry) == 12);
static_assert(offsetof(Speech_EventHistory::Entry, usage) == 4);
static_assert(offsetof(Speech_EventHistory, entries) == 4);
static_assert(offsetof(Speech_EventHistory, count) == 0xc);
static_assert(offsetof(Speech_EventHistory, secondaryDispatch) == 0xc70);
static_assert(sizeof(Speech_EventHistory) == 0xc78);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern Speech_EventHistory speechEventHistory __asm__("speechEventHistory");
#endif

[[gnu::always_inline]] inline Speech_EventHistory& SharedSpeechHistory() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return speechEventHistory;
#else
    return *reinterpret_cast<Speech_EventHistory*>(0x00992718u);
#endif
}

} // namespace nfs::audio
