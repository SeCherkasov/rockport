#pragma once

#include <cstddef>

namespace nfs::audio {
// Shared borrowed command prefix; these fields do not establish allocation size.
struct __attribute__((may_alias)) SoundTrackRecord {
    volatile unsigned key;
    struct RecordTagWords { volatile short value; unsigned short unk_06; };
    union { unsigned unk_04; RecordTagWords recordTag; };
    volatile unsigned flags;
    unsigned char unk_0c[0x70];
    char pathStart;
    unsigned char unk_7d[0x7f];
    struct PendingLoadWords {
        unsigned char unk_00[0x20];
        volatile int index;
        volatile unsigned ticket;
        volatile unsigned active;
        volatile unsigned handle;
    };
    // Native pending-load writes alias the tail of the existing name bytes.
    union {
        char debugName[0x30];
        PendingLoadWords pendingLoad;
    };
    void* volatile driver;
    volatile unsigned short auxiliaryWord;
    unsigned short unk_132;
    volatile unsigned firstLoadedSize;
    volatile unsigned secondLoadedSize;
};
static_assert(offsetof(SoundTrackRecord, recordTag) == 4);
static_assert(offsetof(SoundTrackRecord, flags) == 8);
static_assert(offsetof(SoundTrackRecord, pathStart) == 0x7c);
static_assert(offsetof(SoundTrackRecord, debugName) == 0xfc);
static_assert(offsetof(SoundTrackRecord, pendingLoad) +
              offsetof(SoundTrackRecord::PendingLoadWords, index) == 0x11c);
static_assert(offsetof(SoundTrackRecord, pendingLoad) +
              offsetof(SoundTrackRecord::PendingLoadWords, ticket) == 0x120);
static_assert(offsetof(SoundTrackRecord, pendingLoad) +
              offsetof(SoundTrackRecord::PendingLoadWords, active) == 0x124);
static_assert(offsetof(SoundTrackRecord, pendingLoad) +
              offsetof(SoundTrackRecord::PendingLoadWords, handle) == 0x128);
static_assert(offsetof(SoundTrackRecord, driver) == 0x12c);
static_assert(offsetof(SoundTrackRecord, auxiliaryWord) == 0x130);
static_assert(offsetof(SoundTrackRecord, firstLoadedSize) == 0x134);
static_assert(offsetof(SoundTrackRecord, secondLoadedSize) == 0x138);

// Borrowed prefix of the driver-created bank entries, not an allocation size.
struct __attribute__((may_alias)) SoundTrackBankEntry {
    volatile unsigned value;
    volatile unsigned priority;
    volatile unsigned firstSize;
    volatile unsigned secondSize;
    volatile int index;
    volatile unsigned state;
    unsigned unk_18[2];
    void* volatile block;
    volatile int lastUse;
};
static_assert(sizeof(SoundTrackBankEntry) == 0x28);
static_assert(offsetof(SoundTrackBankEntry, firstSize) == 8);
static_assert(offsetof(SoundTrackBankEntry, secondSize) == 0xc);
static_assert(offsetof(SoundTrackBankEntry, index) == 0x10);
static_assert(offsetof(SoundTrackBankEntry, state) == 0x14);
static_assert(offsetof(SoundTrackBankEntry, block) == 0x20);
static_assert(offsetof(SoundTrackBankEntry, lastUse) == 0x24);

// Registry-backed stream-track commands. Each entry borrows its incoming
// words across callbacks; no record allocation or lifetime is claimed here.
class SoundTrackCommands final {
public:
    static int AttachRecord(unsigned key, const char* path)
        __attribute__((naked, noipa));
    static int Create(unsigned key, const char* path, unsigned options)
        __attribute__((naked, noipa));
    static int SetWord(unsigned key, const char* path, unsigned word)
        __attribute__((naked, noipa));
    static int Retire(unsigned key, int index)
        __attribute__((naked, noipa));
    static int ClearEvents(unsigned key)
        __attribute__((naked, noipa));
    static int LoadSubBank(void* command, int which)
        __attribute__((naked, noipa));
    static int QueueTrack(SoundTrackRecord* command, int index, int bytes)
        __attribute__((naked, noipa));
    static int RetireEarliestLoadedTrack(SoundTrackRecord* command)
        __attribute__((noipa, force_align_arg_pointer));
    static int CompleteTrackLoad(SoundTrackRecord* command, int index)
        __attribute__((naked, noipa));
    static int RetireLoadedTrack(SoundTrackRecord* command, int index)
        __attribute__((naked, noipa));
private:
    static int AttachRecordIncoming(const volatile unsigned* words)
        __attribute__((noipa, force_align_arg_pointer));
    static int CompleteTrackLoadIncoming(volatile unsigned* words)
        __attribute__((noipa, force_align_arg_pointer));
    static int RetireLoadedTrackIncoming(const volatile unsigned* words)
        __attribute__((noipa, force_align_arg_pointer));
    static int QueueTrackIncoming(volatile unsigned* words)
        __attribute__((noipa, force_align_arg_pointer));
    static int LoadSubBankIncoming(volatile unsigned* words)
        __attribute__((noipa, force_align_arg_pointer));
    static int CreateIncoming(const volatile unsigned* words) __attribute__((noipa));
    static int SetWordIncoming(const volatile unsigned* words) __attribute__((noipa));
    static int RetireIncoming(const volatile unsigned* words) __attribute__((noipa));
    static int ClearEventsIncoming(const volatile unsigned* words) __attribute__((noipa));
    static void ClearActivatedSlots();
};
}  // namespace nfs::audio
