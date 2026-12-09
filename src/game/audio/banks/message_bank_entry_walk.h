#pragma once
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) MessageBankWalkEntry {
    unsigned char marker;
    unsigned char tagIndex;
    unsigned char destination;
    unsigned char unk_03[5];
};
struct __attribute__((may_alias)) MessageBankWalkGroup {
    unsigned char unk_00[4];
    signed char entryCount;
    unsigned char unk_05[7];
};
struct __attribute__((may_alias)) MessageBankWalkStateGroup {
    short bank;
    unsigned char unk_02[4];
    unsigned char pickIndex;
    unsigned char unk_07[5];
};
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(sizeof(MessageBankWalkEntry) == 8);
static_assert(offsetof(MessageBankWalkEntry, destination) == 2);
static_assert(sizeof(MessageBankWalkGroup) == 12);
static_assert(offsetof(MessageBankWalkGroup, entryCount) == 4);
static_assert(sizeof(MessageBankWalkStateGroup) == 12);
static_assert(offsetof(MessageBankWalkStateGroup, pickIndex) == 6);

// Two projections of one bank pattern: scratch bytes and runtime notifications.
class MessageBankEntryWalk final {
public:
    static void Scatter(void* pattern, void* probe, void* state);
    static void Notify(void* pattern, void* probe, void* state);
    // Native entries hold the pattern in EBX and borrow two original stack words.
    static void ScatterEntry(void* probe, void* state);
    static void NotifyEntry(void* probe, void* state);
private:
    typedef unsigned Word __attribute__((may_alias));
    static void ScatterIncoming(void* pattern, volatile Word* incoming);
    static void NotifyIncoming(void* pattern, volatile Word* incoming);
};
} // namespace nfs::audio
