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
inline unsigned ReadByte(const unsigned char* address) {
    return *static_cast<const volatile unsigned char*>(address);
}
template <class Output>
unsigned ReadBits(BitStreamRecord* storage, Output output, volatile unsigned& countCell) {
    auto* const record = reinterpret_cast<unsigned char*>(storage);
    const unsigned count = countCell;
    const unsigned position = Word(record + 0x404u)->value;
    unsigned index = static_cast<unsigned>(static_cast<int>(position) / 8);
    const int offset = static_cast<int>(position) % 8;
    countCell = count;
    unsigned first = static_cast<unsigned>(8 - offset);
    const unsigned next = position + count;
    Word(record + 0x404u)->value = next;
    if (static_cast<int>(first) > static_cast<int>(count)) first = count;
    const unsigned firstByte = ReadByte(record + static_cast<std::int32_t>(index));
    auto* const out = output();
    const unsigned value = firstByte << (static_cast<unsigned>(offset + 24) & 31u);
    unsigned shift = 24u - first;
    ++index;
    unsigned left = count - first;
    Word(out)->value = value;
    if (static_cast<int>(shift) > 0) {
        const unsigned whole = ((shift - 1u) >> 3) << 3;
        left -= 8u + whole;
        do {
            const unsigned byte = ReadByte(record + static_cast<std::int32_t>(index));
            const unsigned held = Word(out)->value;
            const unsigned part = byte << (shift & 31u);
            shift -= 8u;
            const unsigned combined = held | part;
            ++index;
            Word(out)->value = combined;
        } while (static_cast<int>(shift) > 0);
    }
    if (static_cast<int>(left) > 0) {
        const unsigned byte = ReadByte(record + static_cast<std::int32_t>(index));
        const unsigned part = byte >> ((0u - shift) & 31u);
        const unsigned held = Word(out)->value;
        Word(out)->value = held | part;
    }
    const unsigned freshCount = countCell;
    const unsigned held = Word(out)->value;
    const unsigned reply = held >> ((32u - freshCount) & 31u);
    Word(out)->value = reply;
    return reply;
}
} // namespace

unsigned BitStreamRecord::Read(void* record, void* out, int count) {
    volatile unsigned countCell = static_cast<unsigned>(count);
    return ReadBits(static_cast<BitStreamRecord*>(record),
                    [out] { return static_cast<unsigned char*>(out); }, countCell);
}
#if defined(__i386__)
unsigned BitStreamRecord::ReadBorrowed(unsigned record, volatile unsigned* cells) {
    return ReadBits(reinterpret_cast<BitStreamRecord*>(record),
                    [cells] { return reinterpret_cast<unsigned char*>(cells[0]); }, cells[1]);
}
unsigned BitStreamRecord::ReadNative([[maybe_unused]] void* record,
        [[maybe_unused]] void* out, [[maybe_unused]] int count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [body] "i" (&BitStreamRecord::ReadBorrowed) : "memory", "cc");
}
#endif
} // namespace nfs::net
#if defined(__i386__)
NFS_BIND_CODE(0x0078a3a0, nfs::net::BitStreamRecord::ReadNative);
NFS_DIAGNOSTIC_CODE(0x0078a3a0, nfs::net::BitStreamRecord::ReadNative);
#endif
