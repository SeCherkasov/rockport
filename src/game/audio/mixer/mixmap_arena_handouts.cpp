#include "game/audio/mixer/nfsmixmap.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
constexpr unsigned kClearedUsed = 0x68;
constexpr unsigned kClearedStorage = 0x128;
constexpr unsigned kWordUsed = 0x11c;
constexpr unsigned kWordStorage = 0x144;
constexpr unsigned kSeededUsed = 0x120;
constexpr unsigned kSeededStorage = 0x148;
constexpr unsigned kControlUsed = 0xf8;
constexpr unsigned kControlStorage = 0x158;
constexpr unsigned kStateBytesUsed = 0x1b8;
constexpr unsigned kStateStorage = 0x60;
constexpr unsigned kWorkUnitsUsed = 0x1d4;
constexpr unsigned kWorkStorage = 0x124;

auto& Word(unsigned base, unsigned offset = 0) {
    return *reinterpret_cast<volatile unsigned*>(base + offset);
}

struct IndexedRecord {
    unsigned address;
    unsigned index;
};

IndexedRecord LocateIndexedRecord(unsigned owner, unsigned usedOffset,
                                  unsigned storageOffset, unsigned stride) {
    const unsigned index = Word(owner, usedOffset);
    const unsigned storage = Word(owner, storageOffset);
    return {storage + index * stride, index};
}

void CommitHeldIndex(unsigned owner, unsigned usedOffset,
                     unsigned index, unsigned char bump) {
    if (bump != 0) Word(owner, usedOffset) = index + 1u;
}

void ClearRecord64(unsigned record) {
    // These are sixteen ordered DWORD publications, including aliased arenas.
    Word(record, 0x00) = 0;
    Word(record, 0x04) = 0;
    Word(record, 0x08) = 0;
    Word(record, 0x0c) = 0;
    Word(record, 0x10) = 0;
    Word(record, 0x14) = 0;
    Word(record, 0x18) = 0;
    Word(record, 0x1c) = 0;
    Word(record, 0x20) = 0;
    Word(record, 0x24) = 0;
    Word(record, 0x28) = 0;
    Word(record, 0x2c) = 0;
    Word(record, 0x30) = 0;
    Word(record, 0x34) = 0;
    Word(record, 0x38) = 0;
    Word(record, 0x3c) = 0;
}

void SeedRecord32(unsigned record) {
    Word(record, 0x18) = 0;
    Word(record, 0x1c) = 0x7fff;
    Word(record, 0x08) = 0;
    Word(record, 0x0c) = 0xffffd8f0u;
}
}  // namespace

void* NFS_THISCALL NFSMixMap::AcquireClearedRecord64(
    NFSMixMap* self, unsigned char bump) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const IndexedRecord record = LocateIndexedRecord(
        owner, kClearedUsed, kClearedStorage, 0x40);
    CommitHeldIndex(owner, kClearedUsed, record.index, bump);
    ClearRecord64(record.address);
    return reinterpret_cast<void*>(record.address);
}

void* NFS_THISCALL NFSMixMap::AcquireWordSlot(
    NFSMixMap* self, unsigned char bump) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const IndexedRecord record = LocateIndexedRecord(
        owner, kWordUsed, kWordStorage, 4);
    CommitHeldIndex(owner, kWordUsed, record.index, bump);
    return reinterpret_cast<void*>(record.address);
}

void* NFS_THISCALL NFSMixMap::AcquireSeededRecord32(
    NFSMixMap* self, unsigned char bump) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const IndexedRecord record = LocateIndexedRecord(
        owner, kSeededUsed, kSeededStorage, 0x20);
    SeedRecord32(record.address);
    // Seeding can alias the owner's index: native INC reloads the fresh word.
    if (bump != 0) Word(owner, kSeededUsed) = Word(owner, kSeededUsed) + 1u;
    return reinterpret_cast<void*>(record.address);
}

void* NFS_THISCALL NFSMixMap::AcquireControlRecord12(
    NFSMixMap* self, unsigned char bump) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const IndexedRecord record = LocateIndexedRecord(
        owner, kControlUsed, kControlStorage, 12);
    CommitHeldIndex(owner, kControlUsed, record.index, bump);
    return reinterpret_cast<void*>(record.address);
}

void* NFS_THISCALL NFSMixMap::AcquireStateRecord96(
    NFSMixMap* self, unsigned char bump) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned offset = Word(owner, kStateBytesUsed);
    const unsigned storage = Word(owner, kStateStorage);
    const unsigned record = storage + offset;
    if (bump != 0) Word(owner, kStateBytesUsed) = offset + 0x60u;
    return reinterpret_cast<void*>(record);
}

void* NFS_THISCALL NFSMixMap::ReserveWorkWords(NFSMixMap* self, unsigned count) {
    const unsigned owner = reinterpret_cast<unsigned>(self);
    const unsigned offset = Word(owner, kWorkUnitsUsed);
    const unsigned storage = Word(owner, kWorkStorage);
    Word(owner, kWorkUnitsUsed) = offset + (count << 4);
    return reinterpret_cast<void*>(storage + offset * 4u);
}

// Native callers retain ECX through five entries, while the cleared-record
// entry explicitly returns ECX=0. All six consume exactly one stack word.
__attribute__((naked)) void* NFS_THISCALL ClearedRecordEntry(
    NFSMixMap*, unsigned char) {
    asm volatile("push 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "xor %%ecx,%%ecx\n\tret $4"
                 :: "i"(&NFSMixMap::AcquireClearedRecord64));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL WordSlotEntry(NFSMixMap*, unsigned char) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush 8(%%esp)\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 :: "i"(&NFSMixMap::AcquireWordSlot));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL SeededRecordEntry(NFSMixMap*, unsigned char) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush 8(%%esp)\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 :: "i"(&NFSMixMap::AcquireSeededRecord32));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL ControlRecordEntry(NFSMixMap*, unsigned char) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush 8(%%esp)\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 :: "i"(&NFSMixMap::AcquireControlRecord12));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL StateRecordEntry(NFSMixMap*, unsigned char) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush 8(%%esp)\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 :: "i"(&NFSMixMap::AcquireStateRecord96));
    __builtin_unreachable();
}

__attribute__((naked)) void* NFS_THISCALL WorkWordsEntry(NFSMixMap*, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_rel_offset 1,0\n\tpush 8(%%esp)\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tpop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret $4"
                 :: "i"(&NFSMixMap::ReserveWorkWords));
    __builtin_unreachable();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e2950, nfs::audio::ClearedRecordEntry);
NFS_DIAGNOSTIC_CODE(0x004e2950, nfs::audio::ClearedRecordEntry);
NFS_BIND_CODE(0x004e29e0, nfs::audio::WordSlotEntry);
NFS_DIAGNOSTIC_CODE(0x004e29e0, nfs::audio::WordSlotEntry);
NFS_BIND_CODE(0x004e2a10, nfs::audio::SeededRecordEntry);
NFS_DIAGNOSTIC_CODE(0x004e2a10, nfs::audio::SeededRecordEntry);
NFS_BIND_CODE(0x004e2bd0, nfs::audio::ControlRecordEntry);
NFS_DIAGNOSTIC_CODE(0x004e2bd0, nfs::audio::ControlRecordEntry);
NFS_BIND_CODE(0x004e2c00, nfs::audio::StateRecordEntry);
NFS_DIAGNOSTIC_CODE(0x004e2c00, nfs::audio::StateRecordEntry);
NFS_BIND_CODE(0x004e2ff0, nfs::audio::WorkWordsEntry);
NFS_DIAGNOSTIC_CODE(0x004e2ff0, nfs::audio::WorkWordsEntry);
