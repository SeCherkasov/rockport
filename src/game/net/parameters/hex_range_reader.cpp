#include "game/net/parameters/hex_range_reader.h"
#include "core/hook.h"

namespace nfs::net {

struct __attribute__((may_alias)) HexRangeReader::LastArgument {
    unsigned* volatile last;
};

const signed char* HexRangeReader::ReadNumber(const signed char* cursor, unsigned* value) {
    unsigned parsed = 0;
    for (;; ++cursor) {
        signed char digit = *cursor;
        if (digit >= '0' && digit <= '9') {
        } else if ((digit >= 'a' && digit <= 'f') ||
                   (digit >= 'A' && digit <= 'F')) {
            digit = static_cast<signed char>(digit + 9);
        } else {
            break;
        }
        parsed = (parsed << 4) | (static_cast<unsigned char>(digit) & 0xfu);
    }
    *value = parsed;
    return cursor;
}

const signed char* HexRangeReader::ReadRange(const signed char* cursor,
                                            unsigned* first, unsigned* last) {
    LastArgument argument{last};
    return ReadRangeIncoming(cursor, first, &argument);
}

const signed char* HexRangeReader::ReadRangeIncoming(const signed char* cursor,
    unsigned* first, LastArgument* lastArgument) {
    static_assert(sizeof(LastArgument) == 4);
    const signed char* at = ReadNumber(cursor, first);
    if (*at != ':') return nullptr;
    // The first output may alias the native incoming last-pointer cell.
    unsigned* const last = lastArgument->last;
    at = ReadNumber(at + 1, last);
    if (*at == ',') ++at;
    return at;
}

// EAX is the cursor, ESI the output, no physical stack arguments.
const signed char* HexRangeReader::ReadNumberEntry() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 8(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&ReadNumber) : "eax", "ecx", "edx", "memory", "cc");
}

// EAX is the cursor, ECX the first output; the last output is one stack word.
const signed char* HexRangeReader::ReadRangeEntry(unsigned*) {
    asm volatile("lea 4(%%esp),%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 12(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i" (&ReadRangeIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

} // namespace nfs::net

NFS_BIND_CODE(0x00845e90, nfs::net::HexRangeReader::ReadNumberEntry);
NFS_DIAGNOSTIC_CODE(0x00845e90, nfs::net::HexRangeReader::ReadNumberEntry);
NFS_BIND_CODE(0x00845ed0, nfs::net::HexRangeReader::ReadRangeEntry);
NFS_DIAGNOSTIC_CODE(0x00845ed0, nfs::net::HexRangeReader::ReadRangeEntry);
