#include "game/audio/banks/message_bank_layout.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned HeaderByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
} // namespace

unsigned char* MessageBankLayout::PackedData(void* record) {
    const unsigned base = reinterpret_cast<unsigned>(record);
    const unsigned bitCount = HeaderByte(base + 7u);
    const unsigned rows = HeaderByte(base + 6u);
    const unsigned bitTableBytes = ((bitCount + 1u) * 3u) & ~3u;
    const unsigned rowTableBytes = (rows * 2u + 3u) & ~3u;
    return reinterpret_cast<unsigned char*>(base + bitTableBytes + rowTableBytes + 12u);
}

void MessageBankLayout::ReadPackedPair(void* record, unsigned* firstOutput,
                                     unsigned* secondOutput, volatile unsigned* indexAndShift) {
    auto& first = *reinterpret_cast<volatile Word*>(firstOutput);
    auto& second = *reinterpret_cast<volatile Word*>(secondOutput);
    // Native AND reads and clears each output before inspecting the header.
    first = first & 0u;
    second = second & 0u;
    const unsigned base = reinterpret_cast<unsigned>(record);
    const int width = (static_cast<int>(HeaderByte(base + 7u)) + 7) / 8;
    const unsigned data = reinterpret_cast<unsigned>(PackedData(record));
    const unsigned index = *indexAndShift;
    unsigned one = data + static_cast<unsigned>(width) * index;
    const unsigned rows = HeaderByte(base + 6u);
    unsigned two = one + rows * static_cast<unsigned>(width);
    if (width <= 0 || width > 4) return;

    *indexAndShift = 24u;
    for (int left = width; left != 0; --left, ++one, ++two) {
        const unsigned firstByte = HeaderByte(one);
        const unsigned shift = *indexAndShift;
        *indexAndShift = shift - 8u;
        first = first + (firstByte << (shift & 31u));
        // The first output may alias the next source byte or the public shift cell.
        const unsigned secondByte = HeaderByte(two);
        second = second + (secondByte << (shift & 31u));
    }
}

// Native input: record in EAX, first/second outputs in EBX/EDI, one index
// stack word. Borrow that original word; do not substitute a private copy.
__attribute__((naked, noipa)) void PackedPairEntry(int) {
    asm volatile("leal 4(%%esp),%%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : [body] "i"(&MessageBankLayout::ReadPackedPair) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00831beb, nfs::audio::MessageBankLayout::PackedData);
NFS_DIAGNOSTIC_CODE(0x00831beb, nfs::audio::MessageBankLayout::PackedData);
NFS_BIND_CODE(0x00834c9b, nfs::audio::PackedPairEntry);
NFS_DIAGNOSTIC_CODE(0x00834c9b, nfs::audio::PackedPairEntry);
