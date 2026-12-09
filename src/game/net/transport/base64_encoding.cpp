#include "game/net/transport/base64_encoding.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
namespace {
using AliasedWord = unsigned __attribute__((may_alias));
inline volatile unsigned& Word(unsigned address) {
    return *reinterpret_cast<volatile AliasedWord*>(address);
}
inline unsigned ReadByte(unsigned address) {
    unsigned value;
    asm volatile("movzbl (%1),%0" : "=r"(value) : "r"(address) : "memory");
    return value;
}
inline void WriteByte(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned char*>(address) = static_cast<unsigned char>(value);
}
}  // namespace

unsigned Base64Encoding::EncodeBorrowed(const volatile unsigned* cells, unsigned scratch) {
    unsigned source = cells[0];
    if (source == 0) return 0;
    const unsigned length = cells[1];
    const unsigned destination = cells[2];
    const unsigned alphabet = NFS_AT(rdata_008A8020);
    unsigned read = 0;
    unsigned written = 0;
    if (length != 0) {
        Word(scratch + 4u) = 3u - destination;
        do {
            const unsigned firstInput = ReadByte(source + read);
            WriteByte(scratch + 2u, firstInput);
            unsigned secondInput = 0;
            if (read + 1u < length) secondInput = ReadByte(source + read + 1u);
            WriteByte(scratch + 3u, secondInput);
            unsigned thirdInput = 0;
            if (read + 2u < length) thirdInput = ReadByte(source + read + 2u);
            WriteByte(scratch + 1u, thirdInput);
            read += 3u;
            if (destination != 0) {
                const unsigned difference = Word(scratch + 4u);
                const unsigned capacity = cells[3];
                const unsigned out = destination + written;
                const unsigned needed = difference + out;
                if (capacity >= needed) {
                    const unsigned first = ReadByte(scratch + 2u);
                    const unsigned firstDigit = ReadByte(alphabet + (first >> 2));
                    WriteByte(out, firstDigit);
                    const unsigned second = ReadByte(scratch + 3u);
                    const unsigned secondDigit = ReadByte(alphabet + (((first & 3u) << 4) | (second >> 4)));
                    WriteByte(out + 1u, secondDigit);
                    const unsigned third = ReadByte(scratch + 1u);
                    unsigned thirdDigit = '=';
                    if (read != length + 2u)
                        thirdDigit = ReadByte(alphabet + (((second & 15u) << 2) | (third >> 6)));
                    WriteByte(out + 2u, thirdDigit);
                    unsigned fourthDigit = '=';
                    if (read < length + 1u) fourthDigit = ReadByte(alphabet + (third & 63u));
                    WriteByte(out + 3u, fourthDigit);
                }
                source = cells[0];
            }
            written += 4u;
        } while (read < length);
    }
    const unsigned terminate = ReadByte(reinterpret_cast<unsigned>(cells) + 16u);
    if (terminate == 1u) {
        if (destination != 0) {
            const unsigned capacity = cells[3];
            if (capacity > written) WriteByte(destination + written, 0);
        }
        ++written;
    }
    return written;
}
unsigned Base64Encoding::Encode(const void* source, unsigned length, void* destination,
                                unsigned capacity, unsigned char terminate) {
    volatile unsigned cells[]{reinterpret_cast<unsigned>(source), length,
        reinterpret_cast<unsigned>(destination), capacity, terminate};
    unsigned scratch[2];
    return EncodeBorrowed(cells, reinterpret_cast<unsigned>(scratch));
}
unsigned Base64Encoding::EncodeNative([[maybe_unused]] const void* source,
        [[maybe_unused]] unsigned length, [[maybe_unused]] void* destination,
        [[maybe_unused]] unsigned capacity, [[maybe_unused]] unsigned char terminate) {
    asm volatile("sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "lea 12(%%esp),%%eax\n\tmov %%esp,%%edx\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        :: [body] "i" (&Base64Encoding::EncodeBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00653100, nfs::net::Base64Encoding::EncodeNative);
NFS_DIAGNOSTIC_CODE(0x00653100, nfs::net::Base64Encoding::EncodeNative);
