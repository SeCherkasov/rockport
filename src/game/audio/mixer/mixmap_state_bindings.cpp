#include "game/audio/mixer/nfsmixmapstate.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kFirstBinding = 0x4;
constexpr unsigned kSecondBinding = 0x38;
constexpr unsigned kReadyMark = 0x3c;
constexpr unsigned kBindingCount = 0x40;
constexpr unsigned kThirdBinding = 0x44;
constexpr unsigned kSharedRecords = 0x5c;
constexpr unsigned kRecordStride = 0x60;
constexpr unsigned kGeneration = 0x3c;

auto& Word(unsigned base, unsigned offset) {
    return *reinterpret_cast<volatile unsigned*>(base + offset);
}

void AdvanceRecordGeneration(unsigned owner, unsigned count) {
    const unsigned shared = Word(owner, kSharedRecords);
    Word(shared, kGeneration) = Word(shared, kGeneration) + 1u;
    if (__builtin_bit_cast(int, count) <= 0) return;

    unsigned offset = 0;
    do {
        // A publication may alias the shared-record pointer or generation.
        const unsigned base = Word(owner, kSharedRecords);
        const unsigned generation = Word(base, kGeneration);
        Word(base + offset, kGeneration) = generation;
        offset += kRecordStride;
    } while (--count != 0);
}
}  // namespace

// The native entry borrows its original four argument words. Later words can
// change when an earlier binding publication aliases the incoming packet.
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL ConfigureRecordBindingsIncoming(
    NFSMixMapState* self, volatile unsigned* incoming) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned first = incoming[0];
    const unsigned second = incoming[1];
    Word(owner, kFirstBinding) = first;
    const unsigned third = incoming[2];
    Word(owner, kThirdBinding) = third;
    const unsigned count = incoming[3];
    Word(owner, kSecondBinding) = second;
    Word(owner, kBindingCount) = count;
    if (count == 0) {
        Word(owner, kReadyMark) = 1;
        return;
    }
    AdvanceRecordGeneration(owner, count);
}

void NFS_THISCALL NFSMixMapState::ConfigureRecordBindings(
    NFSMixMapState* self, void* first, void* second, void* third, int count) {
    volatile unsigned incoming[4] = {
        reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second),
        reinterpret_cast<unsigned>(third), static_cast<unsigned>(count)};
    ConfigureRecordBindingsIncoming(self, incoming);
}

void NFS_THISCALL NFSMixMapState::ClearRecordBindings(NFSMixMapState* self) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned held = Word(owner, 0x34);
    Word(owner, 0x44) = 0;
    Word(owner, 0x48) = 0;
    Word(owner, 0x50) = 0;
    Word(owner, 0x4c) = 0;
    Word(owner, 0x54) = 0;
    Word(owner, 0x58) = 0;
    Word(owner, 0x5c) = 0;
    if (held != 0) Word(owner, 0x34) = 0;
}

// Both original entries preserve ECX. The setup front passes S+4 directly,
// while the incoming helper consumes its one pointer argument with RET4.
__attribute__((naked)) void NFS_THISCALL ConfigureBindingsEntry(
    NFSMixMapState*, void*, void*, void*, int) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tlea 8(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $16"
                 :: "i"(&ConfigureRecordBindingsIncoming));
    __builtin_unreachable();
}

__attribute__((naked)) void NFS_THISCALL ClearBindingsEntry(NFSMixMapState*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tcall %P0\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 1\n\tret"
                 :: "i"(&NFSMixMapState::ClearRecordBindings));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e3210, nfs::audio::ConfigureBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x004e3210, nfs::audio::ConfigureBindingsEntry);
NFS_BIND_CODE(0x004e3280, nfs::audio::ClearBindingsEntry);
NFS_DIAGNOSTIC_CODE(0x004e3280, nfs::audio::ClearBindingsEntry);
