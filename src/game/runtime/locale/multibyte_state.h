#pragma once

#include <cstddef>

namespace nfs::runtime {
// The published code-page snapshot, shared with the thread locale record.
struct __attribute__((may_alias)) CodePageRecord {
    unsigned referenceCount;
    unsigned codePage;
    int multibyte;
    unsigned locale;
    unsigned short localeRanges[5];
    unsigned char unk_1A[2];
    unsigned char classification[0x101];
    unsigned char caseMap[0x100];
    unsigned char unk_21D[3];

    bool IsLeadByte(unsigned char byte) const {
        return (classification[static_cast<unsigned>(byte) + 1u] & 0x04u) != 0;
    }
};
static_assert(sizeof(CodePageRecord) == 0x220);
static_assert(offsetof(CodePageRecord, codePage) == 4);
static_assert(offsetof(CodePageRecord, multibyte) == 8);
static_assert(offsetof(CodePageRecord, locale) == 0xc);
static_assert(offsetof(CodePageRecord, localeRanges) == 0x10);
static_assert(offsetof(CodePageRecord, classification) == 0x1c);
static_assert(offsetof(CodePageRecord, caseMap) == 0x11d);

// Publishes the shared character tables as one runtime snapshot under lock13.
class MultibyteState final {
public:
    static int SetCodePage(int codePage);
    static CodePageRecord* PublishedCodePage();
private:
    static int Apply(volatile int& codePage);
};
} // namespace nfs::runtime
