#include "game/audio/speech/speech_event_ring.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
constinit volatile unsigned char detail::speechBankPublicationFlag = 0;

void PublishSpeechBanks_6ff060();
namespace {
using Word = unsigned __attribute__((may_alias));
volatile Word& Cell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
unsigned long long DispatchResult(unsigned stage, unsigned heldEbx = 0) {
    return static_cast<unsigned long long>(heldEbx) << 32 | stage;
}
enum : unsigned { Empty, Retire, PublishBanks, RestoreAndRetire };
} // namespace

// A ring page holds four codes. Wrap the page by one subtraction, preserving
// the native out-of-range behavior rather than introducing a modulus.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long SpeechEventRing::Dispatch(unsigned ring,
    volatile unsigned* frame, unsigned savedEbx) {
    if (Cell(ring + 0x68u) == 0u) return DispatchResult(Empty);
    const unsigned cursor = Cell(ring + 0x64u);
    unsigned page = cursor >> 2;
    const unsigned slot = cursor - page * 4u;
    const unsigned pages = Cell(ring + 0x60u);
    if (pages <= page) page -= pages;
    const unsigned pageTable = Cell(ring + 0x5cu);
    const unsigned entries = Cell(pageTable + page * 4u);
    const unsigned code = Cell(entries + slot * 4u);

    if (code == 1u) {
        const unsigned list = Cell(NFS_AT(bss_00992280));
        Cell(NFS_AT(bss_00992284)) = list;
        const unsigned count = Cell(list);
        if (__builtin_bit_cast(int, count) > 0) {
            // Native PUSH EBX exists only for a positive count. Its actual
            // S-8 home can alias an accumulator/list store; capture its value
            // at the native POP stage, before retiring the event.
            frame[-1] = savedEbx;
            unsigned index = 0;
            do {
                const unsigned currentList = Cell(NFS_AT(bss_00992284));
                const unsigned term = Cell(currentList + index * 4u + 4u);
                const unsigned accumulated = Cell(ring + 0x24u);
                ++index;
                Cell(ring + 0x24u) = accumulated + term;
            } while (__builtin_bit_cast(int, index) < __builtin_bit_cast(int, count));
            const unsigned heldEbx = frame[-1];
            return DispatchResult(RestoreAndRetire, heldEbx);
        }
    } else if (code == 2u) {
        BankPublicationFlag() = 1u;
        return DispatchResult(PublishBanks);
    }
    return DispatchResult(Retire);
}

// Dispatch can change the ring, including through a bank publication callback.
// Read count afresh, then hold it across the cursor publications. Read capacity
// before the first cursor store, even when those owner fields overlap.
__attribute__((noipa, force_align_arg_pointer))
unsigned SpeechEventRing::Finish(unsigned ring) {
    unsigned remaining = Cell(ring + 0x68u);
    if (remaining == 0u) return 0u;
    const unsigned cursor = Cell(ring + 0x64u);
    const unsigned pages = Cell(ring + 0x60u);
    const unsigned next = cursor + 1u;
    const unsigned capacity = pages << 2;
    Cell(ring + 0x64u) = next;
    if (capacity <= next) Cell(ring + 0x64u) = 0u;
    --remaining;
    Cell(ring + 0x68u) = remaining;
    if (remaining == 0u) Cell(ring + 0x64u) = 0u;
    return remaining;
}

// Keep the native S-4 ESI home and conditional S-8 EBX home. Private C++
// packets lie below both; the bank callback itself has the native no-argument
// packet, with its CALL return at S-8. The callback result is replaced by the
// late remaining-count read. The external result is the full EAX word.
__attribute__((naked, noipa))
unsigned SpeechEventRing::Advance(void*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov 8(%%esp),%%esi\n\tmov %%esp,%%ecx\n\tsub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[dispatch]\n\t"
        "lea 28(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -28\n\ttest %%eax,%%eax\n\tje 3f\n\t"
        "cmp $3,%%eax\n\tjne 1f\n\tmov %%edx,%%ebx\n\tjmp 2f\n\t"
        "1:\n\tcmp $2,%%eax\n\tjne 2f\n\txor %%eax,%%eax\n\tcall %P[publish]\n\t"
        "2:\n\tsub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tpush %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[finish]\n\tlea 20(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "3:\n\tpop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
        :: [dispatch] "i"(&Dispatch), [publish] "i"(&PublishSpeechBanks_6ff060),
           [finish] "i"(&Finish) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0070d0f0, nfs::audio::SpeechEventRing::Advance);
NFS_DIAGNOSTIC_CODE(0x0070d0f0, nfs::audio::SpeechEventRing::Advance);
