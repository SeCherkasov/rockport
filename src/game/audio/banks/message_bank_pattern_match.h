#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::audio {
// Bank predicate masks and the two record-table matching stages.
class MessageBankPatternMatch final {
public:
    static unsigned Mask(void* record, const int* values);
    static int Intersects(void* shape, void* record, const unsigned* table);
    static int Matches(void* record, int index, unsigned wanted, unsigned mask);
    static int NFS_REGPARM3 IntersectsEntry(void*, int, void*, const unsigned*);
private:
    typedef unsigned Word __attribute__((may_alias));
    struct __attribute__((may_alias)) RecordHeader {
        unsigned char unk_00[2];
        unsigned char groupBits;
        unsigned char unk_03[3];
        unsigned char rowCount;
        unsigned char bitCount;
        unsigned char predicateBits;
    };
    static unsigned MaskIncoming(volatile Word* input);
    static int IntersectsIncoming(void* shape, void* record, volatile Word* input);
    static int MatchesIncoming(volatile Word* input);
    static_assert(offsetof(RecordHeader, groupBits) == 2);
    static_assert(offsetof(RecordHeader, rowCount) == 6);
    static_assert(offsetof(RecordHeader, bitCount) == 7);
    static_assert(offsetof(RecordHeader, predicateBits) == 8);
};
} // namespace nfs::audio
