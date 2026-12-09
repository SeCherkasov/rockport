#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kDescription = 0x38;
constexpr unsigned kDescriptionSlotCount = 4;
constexpr unsigned kFirstSlot = 4;
constexpr unsigned kSlotStride = 4;

volatile unsigned& Word(unsigned base, unsigned offset = 0) {
    return *reinterpret_cast<volatile unsigned*>(base + offset);
}

// EDX:EAX carries the native description/result pair through the C++ boundary.
// Holding the original argument frame also keeps the two input loads ordered.
unsigned long long NFS_THISCALL ReadDescriptionSlotIncoming(
    NFSMixMap* self, const volatile unsigned* incoming) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned description = Word(owner, kDescription);
    const unsigned index = incoming[0];
    unsigned result = 0;
    if (__builtin_bit_cast(int, index) <
        __builtin_bit_cast(int, Word(description, kDescriptionSlotCount))) {
        result = Word(owner, kFirstSlot + index * kSlotStride);
    }
    return (static_cast<unsigned long long>(description) << 32) | result;
}

unsigned long long NFS_THISCALL WriteDescriptionSlotIncoming(
    NFSMixMap* self, const volatile unsigned* incoming) {
    // Native loads the value before the index, then publishes the slot once.
    const unsigned word = incoming[1];
    const unsigned index = incoming[0];
    const unsigned result = NFSMixMap::WriteDescriptionSlotWord(
        self, __builtin_bit_cast(int, index), word);
    return (static_cast<unsigned long long>(index) << 32) | result;
}
}  // namespace

unsigned NFS_THISCALL NFSMixMap::ReadDescriptionSlotWord(
    NFSMixMap* self, int index) {
    const unsigned incoming = __builtin_bit_cast(unsigned, index);
    return static_cast<unsigned>(ReadDescriptionSlotIncoming(self, &incoming));
}

unsigned NFS_THISCALL NFSMixMap::WriteDescriptionSlotWord(
    NFSMixMap* self, int index, unsigned word) {
    // Neither native entry imposes a lower bound; writing has no bound at all.
    const unsigned offset = kFirstSlot +
        __builtin_bit_cast(unsigned, index) * kSlotStride;
    Word(reinterpret_cast<unsigned>(self), offset) = word;
    return word;
}

// Both native entries retain ECX. The incoming helpers return the two native
// output registers as a 64-bit integer, without rereading an aliased slot.
__attribute__((naked)) unsigned NFS_THISCALL ReadDescriptionSlotEntry(NFSMixMap*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 :: "i"(&ReadDescriptionSlotIncoming));
    __builtin_unreachable();
}

__attribute__((naked)) unsigned NFS_THISCALL WriteDescriptionSlotEntry(
    NFSMixMap*, int, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $8"
                 :: "i"(&WriteDescriptionSlotIncoming));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3060, nfs::audio::ReadDescriptionSlotEntry);
NFS_DIAGNOSTIC_CODE(0x004e3060, nfs::audio::ReadDescriptionSlotEntry);
NFS_BIND_CODE(0x004e3080, nfs::audio::WriteDescriptionSlotEntry);
NFS_DIAGNOSTIC_CODE(0x004e3080, nfs::audio::WriteDescriptionSlotEntry);
