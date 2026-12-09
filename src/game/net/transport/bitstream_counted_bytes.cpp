#include "game/net/legacy/bitstreamrecord.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
namespace {
inline volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
inline int SignedHalf(unsigned address) {
    int value;
    asm volatile("movswl (%1),%0" : "=r"(value) : "r"(address) : "memory");
    return value;
}
}  // namespace

unsigned BitStreamRecord::WriteCountedBorrowed(unsigned record, volatile unsigned* cells) {
    const unsigned length = cells[1];
    unsigned reply = Write(reinterpret_cast<void*>(record),
        static_cast<unsigned>(static_cast<int>(static_cast<short>(length))), 16);
    if (static_cast<int>(length) > 0) {
        const unsigned data = cells[0];
        for (unsigned index = 0; index < length; ++index) {
            const unsigned value = Byte(data + index);
            reply = Write(reinterpret_cast<void*>(record), value, 8);
        }
    }
    return reply;
}
int BitStreamRecord::ReadCountedBorrowed(unsigned record, volatile unsigned* cells,
        volatile unsigned* header) {
    *header = 0;
    Read(reinterpret_cast<void*>(record),
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(header)), 16);
    const int count = SignedHalf(reinterpret_cast<unsigned>(header));
    if (count > 0) {
        const unsigned out = cells[0];
        for (unsigned index = 0; index < static_cast<unsigned>(count); ++index) {
            // Native uses its original out argument as the per-byte scratch.
            cells[0] = 0;
            Read(reinterpret_cast<void*>(record),
                reinterpret_cast<void*>(reinterpret_cast<unsigned>(&cells[0])), 8);
            const unsigned char value = Byte(reinterpret_cast<unsigned>(&cells[0]));
            Byte(out + index) = value;
        }
    }
    return count;
}
unsigned BitStreamRecord::WriteCounted(void* record, const void* data, int length) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(data), static_cast<unsigned>(length)};
    return WriteCountedBorrowed(reinterpret_cast<unsigned>(record), cells);
}
int BitStreamRecord::ReadCounted(void* record, void* out, unsigned limit) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(out), limit};
    volatile unsigned header;
    return ReadCountedBorrowed(reinterpret_cast<unsigned>(record), cells, &header);
}
unsigned BitStreamRecord::WriteCountedNative([[maybe_unused]] void* record,
        [[maybe_unused]] const void* data, [[maybe_unused]] int length) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [body] "i" (&BitStreamRecord::WriteCountedBorrowed) : "memory", "cc");
}
int BitStreamRecord::ReadCountedNative([[maybe_unused]] void* record,
        [[maybe_unused]] void* out, [[maybe_unused]] unsigned limit) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $8"
        :: [body] "i" (&BitStreamRecord::ReadCountedBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0078a4b0, nfs::net::BitStreamRecord::WriteCountedNative);
NFS_DIAGNOSTIC_CODE(0x0078a4b0, nfs::net::BitStreamRecord::WriteCountedNative);
NFS_BIND_CODE(0x0078f8c0, nfs::net::BitStreamRecord::ReadCountedNative);
NFS_DIAGNOSTIC_CODE(0x0078f8c0, nfs::net::BitStreamRecord::ReadCountedNative);
