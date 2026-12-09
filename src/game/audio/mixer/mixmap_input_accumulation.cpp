#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kBoundedPairs = 0x160;
constexpr unsigned kEnabledPairs = 0x16c;
constexpr unsigned kBoundedCount = 0x184;
constexpr unsigned kEnabledCount = 0x188;
constexpr unsigned kBoundedTotal = 4;
constexpr unsigned kEnabledTotal = 8;
constexpr unsigned kDisabledLevel = 0xffffd8f0u;

template <class T = unsigned>
volatile T& Field(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(address + offset);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

void AccumulateWords(unsigned target, unsigned totalOffset, unsigned cursor,
                     unsigned remaining) {
    do {
        const unsigned input = Field(cursor);
        const unsigned contribution = Field(input);
        Field(target, totalOffset) = Field(target, totalOffset) + contribution;
        cursor += 4u;
    } while (--remaining != 0);
}

void ClampPackedBounds(unsigned source, unsigned target) {
    const unsigned record = Field(source);
    const unsigned bounds = Field(record, 4);
    const unsigned total = Field(target, kBoundedTotal);
    const unsigned highest = (bounds >> 16) & 0x7fffu;
    const unsigned lowest = bounds | 0xffff0000u;
    if (Signed(total) > Signed(highest)) {
        Field(target, kBoundedTotal) = highest;
    }
    // The upper-bound publication can alias the current total.
    if (Signed(Field(target, kBoundedTotal)) < Signed(lowest)) {
        Field(target, kBoundedTotal) = lowest;
    }
}

void AccumulateBoundedPair(unsigned pair) {
    const unsigned target = Field(pair, 4);
    const bool hasInputs = Field(target) != 0;
    const unsigned source = Field(pair);
    if (!hasInputs) return;
    const unsigned remaining = Field(source, 8) & 0xffu;
    Field(target, kBoundedTotal) = 0;
    if (remaining != 0) {
        // Clearing the total may change the list pointer through an alias.
        const unsigned cursor = Field(target);
        AccumulateWords(target, kBoundedTotal, cursor, remaining);
    }
    ClampPackedBounds(source, target);
}

void AccumulateEnabledPair(unsigned pair) {
    const unsigned target = Field(pair, 4);
    const unsigned gateRecord = Field(target, 0x10);
    const bool enabled = (Field<unsigned char>(gateRecord, 0x3c) & 1u) != 0;
    const unsigned source = Field(pair);
    if (!enabled) {
        Field(target, kEnabledTotal) = kDisabledLevel;
        return;
    }

    const unsigned record = Field(source);
    const unsigned seed = Field<unsigned short>(record, 6);
    Field(target, kEnabledTotal) = seed;
    if ((seed & 0x8000u) != 0) {
        Field(target, kEnabledTotal) = seed | 0xffff0000u;
    }

    // The gate reacquires pair.target after the seed stores, but the later
    // contribution cursor still comes from the original held target.
    const unsigned freshTarget = Field(pair, 4);
    if (Field(freshTarget, 4) == 0) return;
    const unsigned remaining = Field(source, 8) & 0xffu;
    if (remaining != 0) {
        const unsigned cursor = Field(target, 4);
        AccumulateWords(target, kEnabledTotal, cursor, remaining);
    }
}
}  // namespace

void NFS_THISCALL NFSMixMap::AccumulateBoundedInputs(NFSMixMap* self) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned count = Field(owner, kBoundedCount);
    unsigned pair = Field(owner, kBoundedPairs);
    if (Signed(count) <= 0) return;
    unsigned index = 0;
    do {
        AccumulateBoundedPair(pair);
        const unsigned bound = Field(owner, kBoundedCount);
        pair += 8u;
        ++index;
        if (Signed(index) >= Signed(bound)) break;
    } while (true);
}

void NFS_THISCALL NFSMixMap::AccumulateEnabledInputs(NFSMixMap* self) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned count = Field(owner, kEnabledCount);
    unsigned pair = Field(owner, kEnabledPairs);
    if (Signed(count) <= 0) return;
    unsigned index = 0;
    do {
        AccumulateEnabledPair(pair);
        const unsigned bound = Field(owner, kEnabledCount);
        pair += 8u;
        ++index;
        if (Signed(index) >= Signed(bound)) break;
    } while (true);
}

// Only 4E30D0 preserves ECX in addition to the ordinary thiscall contract.
// Describe its saved word so unwinding through the physical front is accurate.
__attribute__((naked)) void NFS_THISCALL BoundedInputsEntry(NFSMixMap*) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tcall %P0\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 1\n\tret"
                 :: "i"(&NFSMixMap::AccumulateBoundedInputs));
    __builtin_unreachable();
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e30d0, nfs::audio::BoundedInputsEntry);
NFS_DIAGNOSTIC_CODE(0x004e30d0, nfs::audio::BoundedInputsEntry);
NFS_BIND_CODE(0x004e3160, nfs::audio::NFSMixMap::AccumulateEnabledInputs);
NFS_DIAGNOSTIC_CODE(0x004e3160, nfs::audio::NFSMixMap::AccumulateEnabledInputs);
