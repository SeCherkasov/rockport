#pragma once
#include <cstddef>
namespace nfs::audio {
// Collect indexed hook replies before bare replies, publishing refusals last.
class MessageBankEntryAnswers final {
public:
    static int Collect(void* probe, void* record, const int* table, int* refused);
private:
    typedef unsigned Word __attribute__((may_alias));
    struct __attribute__((may_alias)) RecordHeader {
        unsigned char unk_00[6];
        unsigned char wordCount;
        unsigned char entryCount;
        unsigned char unk_08[4];
    };
    struct __attribute__((may_alias)) Entry {
        unsigned char tag;
        unsigned char tableIndex;
        unsigned char unk_02;
    };
    struct Walk;
    static void Indexed(volatile Word* input, Walk& walk);
    static void Bare(volatile Word* input, Walk& walk);
    static int CollectIncoming(volatile Word* input);
    static_assert(sizeof(RecordHeader) == 12);
    static_assert(offsetof(RecordHeader, wordCount) == 6);
    static_assert(offsetof(RecordHeader, entryCount) == 7);
    static_assert(sizeof(Entry) == 3);
    static_assert(offsetof(Entry, tableIndex) == 1);
};
} // namespace nfs::audio
