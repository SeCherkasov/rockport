#include "game/net/legacy/bitstreamrecord.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
namespace {
inline volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
}  // namespace

unsigned BitStreamRecord::WriteBytesBorrowed(unsigned record, volatile unsigned* cells,
        unsigned incoming) {
    const unsigned count = cells[1];
    unsigned reply = incoming;
    if (static_cast<int>(count) > 0) {
        const unsigned data = cells[0];
        for (unsigned index = 0; index < count; ++index) {
            const unsigned value = Byte(data + index);
            reply = Write(reinterpret_cast<void*>(record), value, 8);
        }
    }
    return reply;
}
int BitStreamRecord::ReadBytesBorrowed(unsigned record, volatile unsigned* cells) {
    const int count = static_cast<int>(cells[1]);
    if (count > 0) {
        const unsigned out = cells[0];
        for (unsigned index = 0; index < static_cast<unsigned>(count); ++index) {
            cells[1] = 0;
            Read(reinterpret_cast<void*>(record),
                reinterpret_cast<void*>(reinterpret_cast<unsigned>(&cells[1])), 8);
            const unsigned char value = Byte(reinterpret_cast<unsigned>(&cells[1]));
            Byte(out + index) = value;
        }
    }
    return count;
}
unsigned BitStreamRecord::WriteStringBorrowed(unsigned record, volatile unsigned* cells) {
    const unsigned text = cells[0];
    const unsigned length = str::Length(reinterpret_cast<const char*>(text));
    return WriteCounted(reinterpret_cast<void*>(record),
        reinterpret_cast<const void*>(text), static_cast<int>(length));
}
int BitStreamRecord::ReadStringBorrowed(unsigned record, volatile unsigned* cells) {
    const unsigned limit = cells[1];
    const unsigned out = cells[0];
    const int count = ReadCounted(reinterpret_cast<void*>(record),
        reinterpret_cast<void*>(out), limit);
    Byte(out + static_cast<unsigned>(count)) = 0;
    return count;
}
void BitStreamRecord::WriteBytes(void* record, const void* data, int count) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(data), static_cast<unsigned>(count)};
    // Its exact immediate consumer discards EAX; the raw entry supplies native incoming EAX.
    (void)WriteBytesBorrowed(reinterpret_cast<unsigned>(record), cells, 0);
}
int BitStreamRecord::ReadBytes(void* record, void* out, int count) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(out), static_cast<unsigned>(count)};
    return ReadBytesBorrowed(reinterpret_cast<unsigned>(record), cells);
}
unsigned BitStreamRecord::WriteString(void* record, const char* text) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(text)};
    return WriteStringBorrowed(reinterpret_cast<unsigned>(record), cells);
}
int BitStreamRecord::ReadString(void* record, void* out, unsigned limit) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(out), limit};
    return ReadStringBorrowed(reinterpret_cast<unsigned>(record), cells);
}
unsigned BitStreamRecord::WriteBytesNative([[maybe_unused]] void* record,
        [[maybe_unused]] const void* data, [[maybe_unused]] int count) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
        :: [body] "i" (&BitStreamRecord::WriteBytesBorrowed) : "memory", "cc");
}
int BitStreamRecord::ReadBytesNative([[maybe_unused]] void* record,
        [[maybe_unused]] void* out, [[maybe_unused]] int count) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [body] "i" (&BitStreamRecord::ReadBytesBorrowed) : "memory", "cc");
}
unsigned BitStreamRecord::WriteStringNative([[maybe_unused]] void* record,
        [[maybe_unused]] const char* text) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i" (&BitStreamRecord::WriteStringBorrowed) : "memory", "cc");
}
int BitStreamRecord::ReadStringNative([[maybe_unused]] void* record,
        [[maybe_unused]] void* out, [[maybe_unused]] unsigned limit) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: [body] "i" (&BitStreamRecord::ReadStringBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0078a510, nfs::net::BitStreamRecord::WriteBytesNative);
NFS_DIAGNOSTIC_CODE(0x0078a510, nfs::net::BitStreamRecord::WriteBytesNative);
NFS_BIND_CODE(0x0078f940, nfs::net::BitStreamRecord::ReadBytesNative);
NFS_DIAGNOSTIC_CODE(0x0078f940, nfs::net::BitStreamRecord::ReadBytesNative);
NFS_BIND_CODE(0x0078a4f0, nfs::net::BitStreamRecord::WriteStringNative);
NFS_DIAGNOSTIC_CODE(0x0078a4f0, nfs::net::BitStreamRecord::WriteStringNative);
NFS_BIND_CODE(0x0078f920, nfs::net::BitStreamRecord::ReadStringNative);
NFS_DIAGNOSTIC_CODE(0x0078f920, nfs::net::BitStreamRecord::ReadStringNative);
