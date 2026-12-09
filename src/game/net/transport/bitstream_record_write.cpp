#include "game/net/legacy/bitstreamrecord.h"
#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#endif

namespace nfs::net {
namespace {
struct __attribute__((packed, may_alias)) WordCell {
    unsigned value;
};
inline volatile WordCell* Word(unsigned char* address) {
    return reinterpret_cast<volatile WordCell*>(address);
}
inline volatile unsigned char& Byte(unsigned char* address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
unsigned WriteBits(BitStreamRecord* storage, volatile unsigned* cells) {
    auto* const record = reinterpret_cast<unsigned char*>(storage);
    const unsigned value = cells[0];
    const unsigned position = Word(record + 0x400u)->value;
    unsigned left = cells[1];
    Word(record + 0x400u)->value = position + left;
    unsigned index = static_cast<unsigned>(static_cast<int>(position) >> 3);
    const unsigned fraction = position & 7u;
    unsigned bits = value << ((32u - left) & 31u);
    if (fraction != 0) {
        unsigned taken = 8u - fraction;
        if (static_cast<int>(taken) > static_cast<int>(left)) taken = left;
        left -= taken;
        // The original reuses its actual count argument as the held-bit cell.
        cells[1] = bits;
        bits <<= taken & 31u;
        const unsigned held = cells[1];
        const unsigned part = held >> ((fraction + 24u) & 31u);
        const unsigned char previous = Byte(record + static_cast<std::int32_t>(index));
        Byte(record + static_cast<std::int32_t>(index)) = static_cast<unsigned char>(previous | part);
        ++index;
    }
    if (static_cast<int>(left) > 8) {
        auto* out = record + static_cast<std::int32_t>(index);
        unsigned whole = ((left - 1u) >> 3) + 1u;
        do {
            Byte(out) = static_cast<unsigned char>(bits >> 24);
            ++out;
            bits <<= 8;
            --whole;
        } while (whole != 0);
        return whole;
    }
    // This also clears the next byte when the partial first byte spent all bits.
    Byte(record + static_cast<std::int32_t>(index)) = static_cast<unsigned char>(bits >> 24);
    return index;
}
} // namespace

unsigned BitStreamRecord::Write(void* record, unsigned value, int count) {
    volatile unsigned cells[]{value, static_cast<unsigned>(count)};
    return WriteBits(static_cast<BitStreamRecord*>(record), cells);
}
#if defined(__i386__)
unsigned BitStreamRecord::WriteBorrowed(unsigned record, volatile unsigned* cells) {
    return WriteBits(reinterpret_cast<BitStreamRecord*>(record), cells);
}
unsigned BitStreamRecord::WriteNative([[maybe_unused]] void* record,
        [[maybe_unused]] unsigned value, [[maybe_unused]] int count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [body] "i" (&BitStreamRecord::WriteBorrowed) : "memory", "cc");
}
#endif
} // namespace nfs::net
#if defined(__i386__)
NFS_BIND_CODE(0x0078a310, nfs::net::BitStreamRecord::WriteNative);
NFS_DIAGNOSTIC_CODE(0x0078a310, nfs::net::BitStreamRecord::WriteNative);
#endif
