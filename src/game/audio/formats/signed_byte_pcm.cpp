#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/formats/signed_byte_pcm.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using SampleWord = unsigned __attribute__((may_alias));
using PcmExpansionTable = float[256];
static_assert(sizeof(PcmExpansionTable) == 0x400);

constinit volatile PcmExpansionTable signedByteSamples{};

volatile PcmExpansionTable& ExpansionSamples() {
    return signedByteSamples;
}

volatile SampleWord& WordAt(unsigned address) {
    return *reinterpret_cast<volatile SampleWord*>(address);
}
unsigned ByteAt(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
unsigned TableWord(unsigned index) {
    return *reinterpret_cast<volatile SampleWord*>(&ExpansionSamples()[index]);
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned SignedBytePcm::BuildTableIncoming(volatile int* counter) {
    unsigned index;
    bool more;
    do {
        long double sample;
        asm volatile("fildl %1" : "=t"(sample) : "m"(*counter) : "memory");
        index = *reinterpret_cast<const volatile unsigned char*>(counter);
        // The original increments its actual local before reading the scale.
        const unsigned incremented = static_cast<unsigned>(*counter) + 1u;
        *counter = __builtin_bit_cast(int, incremented);
        more = *counter <= 127;
        const auto* const scale = reinterpret_cast<const volatile float*>(
            NFS_AT(sharedFloat256));
        asm volatile("fmuls %1" : "+t"(sample) : "m"(*scale) : "memory");
        auto& output = ExpansionSamples()[index];
        // One F32 publication per integer, without an earlier F32 conversion.
        asm volatile("fstps %0" : "=m"(output) : "t"(sample) : "st", "memory");
    } while (more);
    return index;
}

__attribute__((noipa, force_align_arg_pointer))
void SignedBytePcm::ExpandIncoming(const volatile unsigned* input) {
    unsigned remaining = input[0];
    const unsigned source = input[1];
    const unsigned destination = input[2];
    for (;;) {
        if ((remaining & 3u) != 0) {
            const unsigned index = ByteAt(source + remaining - 1u);
            const unsigned sample = TableWord(index);
            WordAt(destination + remaining * 4u - 4u) = sample;
            --remaining;
            if (remaining == 0) return;
            continue;
        }

        // Capture all four input bytes before publishing the first two words.
        // The last two table words remain late: output may alias the table.
        const unsigned firstIndex = ByteAt(source + remaining - 4u);
        const unsigned secondIndex = ByteAt(source + remaining - 3u);
        const unsigned first = TableWord(firstIndex);
        const unsigned second = TableWord(secondIndex);
        const unsigned thirdIndex = ByteAt(source + remaining - 2u);
        const unsigned fourthIndex = ByteAt(source + remaining - 1u);
        WordAt(destination + remaining * 4u - 16u) = first;
        WordAt(destination + remaining * 4u - 12u) = second;
        const unsigned third = TableWord(thirdIndex);
        const unsigned fourth = TableWord(fourthIndex);
        WordAt(destination + remaining * 4u - 8u) = third;
        WordAt(destination + remaining * 4u - 4u) = fourth;
        // JG observes the SUB flags, including signed overflow; testing only
        // the wrapped result would restart the most-negative count.
        const bool more = __builtin_bit_cast(int, remaining) > 4;
        remaining -= 4u;
        // Zero and negative input still execute one group, as the native loop.
        if (!more) return;
    }
}

__attribute__((naked, noipa)) unsigned SignedBytePcm::BuildTable() {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%ecx\n\tmovl $-128,-4(%%ebp)\n\t"
        "subl $32,%%esp\n\t"
        "pushl %%edx\n\t.cfi_offset 2,-48\n\t"
        "pushl %%ecx\n\t.cfi_offset 1,-52\n\t"
        "leal -4(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[build]\n\taddl $4,%%esp\n\t"
        "popl %%ecx\n\t.cfi_restore 1\n\t"
        "popl %%edx\n\t.cfi_restore 2\n\t"
        "addl $32,%%esp\n\tleave\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [build] "i"(&BuildTableIncoming));
}

__attribute__((naked, noipa))
void SignedBytePcm::Expand(int, const unsigned char*, unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\tpushal\n\t.cfi_adjust_cfa_offset 32\n\t"
        ".cfi_offset 0,-12\n\t.cfi_offset 1,-16\n\t.cfi_offset 2,-20\n\t"
        ".cfi_offset 3,-24\n\t.cfi_offset 6,-36\n\t.cfi_offset 7,-40\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $32,%%esp\n\t"
        ".cfi_adjust_cfa_offset 32\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[expand]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $32,%%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "popal\n\t.cfi_adjust_cfa_offset -32\n\t"
        ".cfi_restore 0\n\t.cfi_restore 1\n\t.cfi_restore 2\n\t"
        ".cfi_restore 3\n\t.cfi_restore 6\n\t.cfi_restore 7\n\t"
        "leave\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        : : [expand] "i"(&ExpandIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008273f3, nfs::audio::SignedBytePcm::BuildTable);
NFS_DIAGNOSTIC_CODE(0x008273f3, nfs::audio::SignedBytePcm::BuildTable);
NFS_BIND_CODE(0x00828f10, nfs::audio::SignedBytePcm::Expand);
NFS_DIAGNOSTIC_CODE(0x00828f10, nfs::audio::SignedBytePcm::Expand);
