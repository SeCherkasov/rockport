#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {
struct UnicodeFileEntries;
// A UTF-16 buffer split into zero-terminated lines. Loading publishes a new
// block; release of that block remains the containing screen's responsibility.
struct __attribute__((may_alias)) UnicodeFile {
    unsigned short* volatile storage;
    unsigned short* volatile cursor;
    unsigned short* volatile end;

    unsigned short* Begin();
    unsigned short* Next();
    unsigned short* SplitLines();
    unsigned SwapEndian(unsigned incomingReply);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Load(UnicodeFile*, const char*);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Wrap(UnicodeFile*, int columns);
    static UnicodeFile* NFS_THISCALL __attribute__((naked, noipa)) Initialize(UnicodeFile*, const char*);
private:
    friend struct UnicodeFileEntries;
    struct LineStep { unsigned short* next; unsigned reply; };
    LineStep AdvanceLine(unsigned incomingReply);
    unsigned LoadArguments(volatile unsigned* pathThenLength);
    unsigned WrapLines(const volatile unsigned* columns, unsigned short* scan);
};
static_assert(offsetof(UnicodeFile, storage) == 0);
static_assert(offsetof(UnicodeFile, cursor) == 4);
static_assert(offsetof(UnicodeFile, end) == 8);
static_assert(sizeof(UnicodeFile) == 12);
}  // namespace nfs::frontend
