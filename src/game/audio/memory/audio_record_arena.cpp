#include "game/audio/memory/audio_record_arena.h"
#include <bit>
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) AllocationRecord {
    unsigned volatile offset;
    unsigned volatile bytes;
};
struct __attribute__((may_alias)) ArenaHeader {
    unsigned volatile data;
    AllocationRecord* volatile lastRecord;
    unsigned volatile bytes;
    unsigned volatile end;
    unsigned volatile lowWater;
    int volatile negativeCount;
};
static_assert(sizeof(AllocationRecord) == 8);
static_assert(__builtin_offsetof(ArenaHeader, lastRecord) == 4);
static_assert(__builtin_offsetof(ArenaHeader, negativeCount) == 0x14);
static_assert(sizeof(ArenaHeader) == 0x18);

ArenaHeader* volatile& ArenaSlot() {
    return *reinterpret_cast<ArenaHeader* volatile*>(NFS_AT(bss_009C21FC));
}
ArenaHeader* Current() { return ArenaSlot(); }
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned word) { return std::bit_cast<int>(word); }
unsigned Word(int value) { return std::bit_cast<unsigned>(value); }
AllocationRecord* Record(ArenaHeader* arena, int index) {
    return reinterpret_cast<AllocationRecord*>(Bits(arena->lastRecord) + Word(index) * 8u);
}

// The scan holds its arena until a native record shift explicitly reloads it.
// Only candidate space borrows the original caller's overwritten size word.
struct AllocationSearch {
    ArenaHeader* arena;
    int slot = 0;
    unsigned offset = 0;
    unsigned wanted;
    volatile unsigned* available;
    bool shiftOlder = false;

    bool Fits() {
        AudioRecordArena::Clamp(&offset, const_cast<unsigned*>(available));
        return Signed(wanted) <= Signed(*available);
    }
    bool FindHole() {
        const int count = arena->negativeCount;
        if (count == 0) {
            *available = arena->end;
            return Fits();
        }
        if (count < 0) {
            for (;;) {
                AllocationRecord* const record = Record(arena, slot);
                if (slot == 0) {
                    *available = record->offset;
                    offset = 0;
                } else {
                    AllocationRecord* const next = reinterpret_cast<AllocationRecord*>(Bits(record) + 8u);
                    const unsigned bytes = next->bytes;
                    const unsigned previousOffset = next->offset;
                    offset = bytes + previousOffset;
                    *available = record->offset - offset;
                }
                if (Fits()) { shiftOlder = true; return true; }
                slot = Signed(Word(slot) - 1u);
                if (slot <= arena->negativeCount) break;
            }
        }
        AllocationRecord* const tail = Record(arena, Signed(Word(slot) + 1u));
        const unsigned bytes = tail->bytes;
        offset = bytes + tail->offset;
        *available = arena->end - offset;
        return Fits();
    }
    void* Insert() {
        int step = 0;
        if (shiftOlder) step = arena->negativeCount;
        while (shiftOlder && step < slot) {
            AllocationRecord* const to = Record(arena, step);
            AllocationRecord* const from = reinterpret_cast<AllocationRecord*>(Bits(to) + 8u);
            to->offset = from->offset;
            to->bytes = from->bytes;
            arena = Current();
            step = Signed(Word(step) + 1u);
        }
        AllocationRecord* const record = Record(arena, slot);
        record->offset = offset;
        record->bytes = wanted;
        ArenaHeader* live = Current();
        live->negativeCount = Signed(Word(live->negativeCount) - 1u);
        live = Current();
        live->end = live->end - 8u;
        live = Current();
        const unsigned end = live->end;
        const unsigned data = live->data;
        const unsigned left = end - offset - wanted;
        void* const result = reinterpret_cast<void*>(data + offset);
        if (Signed(left) < Signed(live->lowWater)) live->lowWater = left;
        return result;
    }
};
} // namespace

void AudioRecordArena::Initialize(void* block, int bytes) {
    auto* const header = static_cast<ArenaHeader*>(block);
    const unsigned size = Word(bytes);
    ArenaSlot() = header;
    header->bytes = size;
    Current()->lastRecord = reinterpret_cast<AllocationRecord*>(Bits(block) + size - 8u);
    Current()->data = Bits(block) + 0x18u;
    ArenaHeader* live = Current();
    live->data = live->data + 0xfu;
    live = Current();
    live->data = live->data & 0xfffffff0u;
    const unsigned room = size - 0xfu;
    Current()->end = room - 0x20u;
    Current()->lowWater = room;
    // Native Initialize does not clear negativeCount: its caller zeroes storage.
}

void AudioRecordArena::Clamp(const unsigned* offset, unsigned* available) {
    const unsigned taken = *static_cast<const volatile unsigned*>(offset);
    const unsigned end = Current()->end;
    const unsigned room = *static_cast<volatile unsigned*>(available);
    if (room + taken > end) *static_cast<volatile unsigned*>(available) = end - taken;
}

__attribute__((noipa))
void* AudioRecordArena::AllocateIncoming(volatile unsigned* available) {
    const unsigned wanted = (*available + 0xfu) & 0xfffffff0u;
    AllocationSearch search{Current(), 0, 0, wanted, available};
    return search.FindHole() ? search.Insert() : nullptr;
}

__attribute__((naked, noipa))
void* AudioRecordArena::Allocate(unsigned) {
    // Native 81EA33/6C republishes candidate room in the physical incoming
    // request cell while EBX retains the original rounded request.
    __asm__ volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [run] "i"(&AudioRecordArena::AllocateIncoming) : "memory");
}

void* AudioRecordArena::Release(unsigned address) {
    ArenaHeader* const owner = Current();
    const unsigned wanted = address - owner->data;
    const int limit = owner->negativeCount;
    if (limit >= 0) return owner;
    int index = 0;
    AllocationRecord* record = owner->lastRecord;
    while (record->offset != wanted) {
        index = Signed(Word(index) - 1u);
        record = reinterpret_cast<AllocationRecord*>(Bits(record) - 8u);
        if (index <= limit) return owner;
    }
    owner->negativeCount = Signed(Word(owner->negativeCount) + 1u);
    ArenaHeader* live = Current();
    live->end = live->end + 8u;
    for (;;) {
        // Native returns this fresh EAX after successful compaction. Record
        // stores can alias the global slot, so the initial owner is insufficient.
        live = Current();
        if (index <= live->negativeCount) return live;
        AllocationRecord* const to = Record(live, index);
        AllocationRecord* const from = reinterpret_cast<AllocationRecord*>(Bits(to) - 8u);
        to->offset = from->offset;
        to->bytes = from->bytes;
        index = Signed(Word(index) - 1u);
    }
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0081e96b, nfs::audio::AudioRecordArena::Clamp);
NFS_DIAGNOSTIC_CODE(0x0081e96b, nfs::audio::AudioRecordArena::Clamp);
NFS_BIND_CODE(0x0081e98c, nfs::audio::AudioRecordArena::Initialize);
NFS_DIAGNOSTIC_CODE(0x0081e98c, nfs::audio::AudioRecordArena::Initialize);
NFS_BIND_CODE(0x0081e9e7, nfs::audio::AudioRecordArena::Allocate);
NFS_DIAGNOSTIC_CODE(0x0081e9e7, nfs::audio::AudioRecordArena::Allocate);
NFS_BIND_CODE(0x0081eae9, nfs::audio::AudioRecordArena::Release);
NFS_DIAGNOSTIC_CODE(0x0081eae9, nfs::audio::AudioRecordArena::Release);
