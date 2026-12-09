#include "game/containers/record_sequence32.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/containers/word_record_range.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/algorithms/fillrecords.h"
#include "game/stl/legacy/xlen.h"

namespace nfs::containers {
namespace {
constexpr unsigned kWidth = 32;
constexpr unsigned kMaxSize = 0x07ffffffu;

unsigned Distance(const unsigned char* first, const unsigned char* last) {
    return static_cast<unsigned>(static_cast<int>(
        reinterpret_cast<unsigned>(last) - reinterpret_cast<unsigned>(first)) >> 5);
}
unsigned Count(const unsigned char* first, const unsigned char* last) {
    return first != nullptr ? Distance(first, last) : 0u;
}
unsigned char* Copy(unsigned char* first, unsigned char* last,
                     unsigned char* destination) {
    return reinterpret_cast<unsigned char*>(WordRecordRange<8>::CopyForward(
        reinterpret_cast<unsigned*>(first), reinterpret_cast<unsigned*>(last),
        reinterpret_cast<unsigned*>(destination)));
}
unsigned char* Address(unsigned address) {
    return reinterpret_cast<unsigned char*>(address);
}
unsigned char* Step(unsigned char* first, unsigned bytes) {
    return Address(reinterpret_cast<unsigned>(first) + bytes);
}
}  // namespace

unsigned RecordSequence32::InsertIncoming(RecordSequence32* receiver,
                                          volatile RecordInsertArguments32* arguments) {
    volatile RecordSequence32* const self = receiver;
    using RawWord = unsigned __attribute__((may_alias));
    const unsigned value = arguments->value;
    unsigned held[8];
    for (unsigned word = 0; word < 8; ++word) {
        held[word] = *reinterpret_cast<const volatile RawWord*>(value + word * 4u);
    }
    unsigned char* const initialFirst = self->first;
    const unsigned capacity = Count(initialFirst, self->end);
    const unsigned count = arguments->count;
    if (count == 0) {
        return reinterpret_cast<unsigned>(initialFirst);
    }
    if (kMaxSize - Count(initialFirst, self->last) < count) {
        stl::ThrowVectorTooLong();
    }
    if (capacity < Count(initialFirst, self->last) + count) {
        unsigned wanted = kMaxSize - capacity / 2u < capacity
                              ? 0u : capacity + capacity / 2u;
        arguments->count = wanted;
        if (wanted < Count(initialFirst, self->last) + count) {
            wanted = Count(initialFirst, self->last) + count;
            arguments->count = wanted;
        }
        auto* const buffer = wanted != 0
            ? static_cast<unsigned char*>(memory::FastMem::Global().Allocate(
                  wanted * kWidth, nullptr))
            : nullptr;
        arguments->value = reinterpret_cast<unsigned>(buffer);
        unsigned char* const hole = Copy(self->first, Address(arguments->where),
                                          Address(arguments->value));
        stl::FillRecords_425b50(hole, count, held);
        Copy(Address(arguments->where), self->last, Step(hole, count * kWidth));

        unsigned char* const oldFirst = self->first;
        const unsigned filled = Count(oldFirst, self->last) + count;
        if (oldFirst != nullptr) {
            memory::FastMem::ArrayStorage<kWidth>::Release(oldFirst, Count(oldFirst, self->end));
        }
        // 434da3 reloads the actual S12 cell after release.
        unsigned char* const published = Address(arguments->value);
        self->end = Step(published, wanted * kWidth);
        self->last = Step(published, filled * kWidth);
        self->first = published;
        return reinterpret_cast<unsigned>(published);
    }
    unsigned char* const oldLast = self->last;
    unsigned char* const where = Address(arguments->where);
    arguments->value = reinterpret_cast<unsigned>(oldLast);
    if (Distance(where, oldLast) < count) {
        arguments->where = count * kWidth;
        Copy(where, oldLast, Step(where, count * kWidth));
        unsigned char* const tail = self->last;
        stl::FillRecords_425b50(tail, count - Distance(where, tail), held);
        unsigned char* const previousLast = self->last;
        self->last = Step(previousLast, arguments->where);
        return reinterpret_cast<unsigned>(WordRecordRange<8>::Fill(where, previousLast, held));
    }
    const unsigned bytes = count * kWidth;
    arguments->where = bytes;
    unsigned char* const movedFirst = Step(oldLast, 0u - bytes);
    self->last = Copy(movedFirst, oldLast, oldLast);
    WordRecordRange<8>::MoveBackward(where, movedFirst, Address(arguments->value));
    return reinterpret_cast<unsigned>(WordRecordRange<8>::Fill(
        where, Step(where, arguments->where), held));
}

unsigned RecordSequence32::Insert(unsigned char* where, unsigned count,
                                   const void* value) {
    RecordInsertArguments32 arguments{reinterpret_cast<unsigned>(where), count,
                                      reinterpret_cast<unsigned>(value)};
    return InsertIncoming(this, &arguments);
}

unsigned RecordSequence32::Append(const void* value) {
    volatile RecordSequence32* const self = this;
    unsigned char* const begin = self->first;
    if (begin != nullptr && Count(begin, self->last) < Count(begin, self->end)) {
        unsigned char* const destination = self->last;
        const unsigned result = reinterpret_cast<unsigned>(
            stl::FillRecords_425b50(destination, 1, value));
        self->last = Step(destination, kWidth);
        return result;
    }
    return Insert(self->last, 1, value);
}

namespace {
unsigned NFS_THISCALL __attribute__((naked, noipa))
InsertRecords(RecordSequence32*, unsigned char*, unsigned, const void*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12\n\t"
        :: [body] "i"(&RecordSequence32::InsertIncoming) : "memory");
}
unsigned NFS_THISCALL AppendRecord(RecordSequence32* self, const void* value) {
    return self->Append(value);
}
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x00434bf0, nfs::containers::InsertRecords);
NFS_DIAGNOSTIC_CODE(0x00434bf0, nfs::containers::InsertRecords);
NFS_BIND_CODE(0x004393f0, nfs::containers::AppendRecord);
NFS_DIAGNOSTIC_CODE(0x004393f0, nfs::containers::AppendRecord);
NFS_BIND_CODE(0x0043c3f0, nfs::containers::AppendRecord);
NFS_DIAGNOSTIC_CODE(0x0043c3f0, nfs::containers::AppendRecord);
