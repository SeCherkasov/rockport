#include "game/stl/algorithms/byte_record_sort.h"
#include "game/attrib/collections/ugroup.h"
#include "game/memory/byte_memory.h"
#include "game/memory/legacy/memory.h"
#include "core/original.h"

namespace nfs::message {
void NFS_THISCALL DestroyNode_5d1f90(void*);
}
namespace nfs::shape27 {
int CompareFirstWord(const void*, const void*);
}

namespace nfs::attrib {
namespace {
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
UGroupRecord* Record(unsigned address) { return reinterpret_cast<UGroupRecord*>(address); }
UGroupRecord* Step(UGroupRecord* value, unsigned count) {
    return Record(Address(value) + (count << 4));
}
const volatile UGroup& Fields(const UGroup* self) { return *self; }
volatile UGroup& Fields(UGroup* self) { return *self; }
const volatile UGroupRecord& Fields(const UGroupRecord* self) { return *self; }
unsigned Base(const UGroup* self, unsigned flags, unsigned base) {
    return (flags & 2) ? Address(self) + (base << 4) : base;
}
unsigned SignedSteps(unsigned difference) {
    return static_cast<unsigned>(static_cast<int>(difference) >> 4);
}
UGroupRecord* Accept(UGroupRecord* found, UGroupRecord* end) {
    if (found == end) return end;
    return (Fields(found).flags & 4) ? found : nullptr;
}
}  // namespace

unsigned UGroupRecord::ComparisonKey() const {
    // Native tests the flag before reading the key, including overlapping
    // record/header storage. Both reads remain raw and freshly ordered.
    const unsigned flags = Fields(this).flags;
    const unsigned value = Fields(this).key;
    return (flags & 1) ? (value & 0xffff2020u) | 0x2020u : value;
}

UGroupRecord* UGroupRecordRange::End() const { return Step(begin, count); }

// 5C79A0: no provider callbacks; cursor is borrowed and remains untouched on
// the empty-range refusal. Address subtraction uses native signed SAR16,
// followed by unsigned count comparisons, rather than pointer subtraction.
unsigned UGroupRecordRange::LowerBound(UGroupRecord* volatile& cursor, unsigned key) const {
    if (count == 0) return 0;
    UGroupRecord* base = cursor;
    unsigned remaining = count;
    while (remaining != 0) {
        const unsigned half = remaining >> 1;
        UGroupRecord* const middle = Step(base, half);
        const unsigned found = Fields(middle).key;
        if (found > key) {
            remaining = half;
        } else if (found == key) {
            unsigned back = half;
            if (back != 0) {
                UGroupRecord* walk = Step(middle, 0xffffffffu);
                while (Fields(walk).key == key) {
                    --back;
                    walk = Step(walk, 0xffffffffu);
                    if (back == 0) break;
                }
            }
            UGroupRecord* const at = Step(base, back);
            cursor = at;
            return Fields(at).key;
        } else {
            base = Step(middle, 1);
            remaining -= half + 1;
        }
    }
    unsigned index = SignedSteps(Address(base) - Address(cursor));
    if (index >= count) {
        cursor = base;
        return 0;
    }
    if (Fields(base).key < key) ++index;
    UGroupRecord* const at = Step(cursor, index);
    cursor = at;
    return index >= count ? 0 : Fields(at).key;
}

UGroupRecord* UGroup::FirstEnd() const {
    const unsigned flags = Fields(this).packed;
    const unsigned base = Fields(this).recordBase;
    return Record(Base(this, flags, base) + ((flags >> 5) << 4));
}
UGroupRecord* UGroup::SecondEnd() const {
    const unsigned flags = Fields(this).packed;
    const unsigned base = Fields(this).recordBase;
    const unsigned second = Fields(this).secondCount;
    return Record(Base(this, flags, base) + (((flags >> 5) + second) << 4));
}

unsigned UGroup::CountFirst(const volatile unsigned& keyWord) const {
    const unsigned flags = Fields(this).packed;
    const unsigned base = Fields(this).recordBase;
    UGroupRecordRange range{Record(Base(this, flags, base)), flags >> 5};
    unsigned found = 0;
    for (UGroupRecord* item = range.begin; item != range.End(); item = Step(item, 1)) {
        const unsigned comparison = item->ComparisonKey();
        if (comparison == keyWord) ++found;
    }
    return found;
}
unsigned UGroup::CountSecond(const volatile unsigned& keyWord) const {
    const unsigned flags = Fields(this).packed;
    const unsigned base = Fields(this).recordBase;
    const unsigned second = Fields(this).secondCount;
    UGroupRecord* const start = Record(Base(this, flags, base) + ((flags >> 5) << 4));
    UGroupRecord* const end = Record(Base(this, flags, base) + (((flags >> 5) + second) << 4));
    unsigned found = 0;
    for (UGroupRecord* item = start; item != end; item = Step(item, 1)) {
        const unsigned comparison = item->ComparisonKey();
        if (comparison == keyWord) ++found;
    }
    return found;
}

UGroupRecord* UGroup::FindFirst(unsigned key, unsigned index, unsigned bound) const {
    const unsigned flags = Fields(this).packed;
    const unsigned base = Fields(this).recordBase;
    UGroupRecord* volatile cursor = Record(Base(this, flags, base));
    if (cursor == nullptr) return nullptr;
    UGroupRecordRange range{cursor, flags >> 5};
    const unsigned answer = range.LowerBound(cursor,
        index == 0xffffffffu ? key : (key & 0xffff0000u) | index);
    if (index == 0xffffffffu ? answer == key :
        ((answer & 0xffff2020u) | 0x2020u) == key && bound >= (answer & 0xffffu)) {
        return cursor;
    }
    return range.End();
}
UGroupRecord* UGroup::FindSecond(unsigned key, unsigned index, unsigned bound) const {
    const unsigned flags = Fields(this).packed;
    const unsigned base = Fields(this).recordBase;
    const unsigned first = flags >> 5;
    UGroupRecord* volatile cursor = Record(Base(this, flags, base) + (first << 4));
    if (cursor == nullptr) return nullptr;
    const unsigned second = Fields(this).secondCount;
    UGroupRecordRange range{cursor, second};
    const unsigned answer = range.LowerBound(cursor,
        index == 0xffffffffu ? key : (key & 0xffff0000u) | index);
    if (index == 0xffffffffu ? answer == key :
        ((answer & 0xffff2020u) | 0x2020u) == key && bound >= (answer & 0xffffu)) {
        return cursor;
    }
    return Record(Base(this, flags, base) + ((first + second) << 4));
}
UGroupRecord* UGroup::ResolveFirst(unsigned key, unsigned index, unsigned bound) const {
    UGroupRecord* const found = FindFirst(key, index, bound);
    return Accept(found, FirstEnd());
}
UGroupRecord* UGroup::ResolveSecond(unsigned key, unsigned index, unsigned bound) const {
    UGroupRecord* const found = FindSecond(key, index, bound);
    return Accept(found, SecondEnd());
}

UGroup* UGroup::CopyHeader(const UGroup* source) {
    Fields(this).key = Fields(source).key;
    // Each source read follows the preceding destination publication. In
    // particular source==this loses its relative flag before base resolution.
    unsigned from = Fields(source).packed;
    unsigned merged = (Fields(this).packed & ~3u) | (from & 1u);
    Fields(this).packed = merged;
    from = Fields(source).packed;
    merged ^= (from ^ merged) & 4u;
    Fields(this).packed = merged;
    from = Fields(source).packed;
    merged ^= (from ^ merged) & 8u;
    Fields(this).packed = merged;
    from = Fields(source).packed;
    merged ^= (from ^ merged) & 0x10u;
    Fields(this).packed = merged;
    from = Fields(source).packed;
    const unsigned high = Fields(source).packed;
    merged = ((from ^ merged) & 0x1fu) ^ high;
    Fields(this).packed = merged;
    Fields(this).secondCount = Fields(source).secondCount;
    Fields(this).recordBase = 0;
    // The native flag test precedes this final base read.
    const unsigned relative = Fields(source).packed & 2u;
    const unsigned base = Fields(source).recordBase;
    Fields(this).recordBase = relative ? Address(source) + (base << 4) : base;
    return this;
}
UGroup* UGroup::Create(void* allocator, const volatile unsigned* words) {
    auto* const result = reinterpret_cast<UGroup*>(static_cast<UGroup*>(allocator)->AppendFirstSlot());
    if (result == nullptr) return nullptr;
    const unsigned index = words[1];
    const unsigned key = words[0];
    Fields(result).key = index == 0xffffffffu ? key : (key & 0xffff0000u) | index;
    Fields(result).secondCount = 0;
    Fields(result).recordBase = 0;
    Fields(result).packed = 0x1cu | (index != 0xffffffffu ? 1u : 0u);
    return result;
}
UGroup* UGroup::Clone(void* allocator, const volatile unsigned& sourceWord) {
    auto* const result = reinterpret_cast<UGroup*>(static_cast<UGroup*>(allocator)->AppendFirstSlot());
    if (result == nullptr) return nullptr;
    return result->CopyHeader(reinterpret_cast<const UGroup*>(sourceWord));
}

void UGroup::SortFirst() {
    const unsigned flags = Fields(this).packed;
    if (flags & 0x10u) return;
    const unsigned count = flags >> 5;
    if (count > 1) {
        const unsigned base = Fields(this).recordBase;
        stl::ByteRecordSort::Sort(Record(Base(this, flags, base)), count, 0x10,
            &shape27::CompareFirstWord);
    }
    Fields(this).packed = Fields(this).packed | 0x10u;
}
void UGroup::SortSecond() {
    const unsigned flags = Fields(this).packed;
    if (flags & 8u) return;
    const unsigned count = Fields(this).secondCount;
    if (count > 1) {
        const unsigned base = Fields(this).recordBase;
        UGroupRecord* const start = Record(Base(this, flags, base) + ((flags >> 5) << 4));
        stl::ByteRecordSort::Sort(start, count, 0x10,
            &shape27::CompareFirstWord);
    }
    Fields(this).packed = Fields(this).packed | 8u;
}
bool UGroup::SortBoth() {
    if (Fields(this).packed & 4u) {
        SortFirst();
        SortSecond();
    }
    return true;
}

void UGroup::EraseFirst(UGroupRecord* first, UGroupRecord* last) {
    if (first != nullptr) {
        for (UGroupRecord* item = first; Address(item) < Address(last); item = Step(item, 1)) {
            message::DestroyNode_5d1f90(item);
        }
        const unsigned tail = Address(SecondEnd()) - Address(last);
        if (tail != 0) memory::MoveBytes(first, last, tail);
        const unsigned flags = Fields(this).packed;
        const unsigned removed = SignedSteps(Address(last) - Address(first));
        Fields(this).packed = flags - (removed << 5);
    }
    ShrinkStorage();
}
void UGroup::EraseSecond(const volatile unsigned& firstWord, UGroupRecord* last) {
    UGroupRecord* first = Record(firstWord);
    if (first != nullptr) {
        if (Address(first) < Address(last)) {
            unsigned steps = ((Address(last) - Address(first) - 1u) >> 4) + 1u;
            UGroupRecord* item = first;
            do {
                if (Fields(item).flags & 4u) {
                    void* const held = reinterpret_cast<void*>(Fields(item).payload);
                    if (held != nullptr) {
                        memory::HeapFree(held);
                        // 5CF424 reloads the actual first argument after Free.
                        first = Record(firstWord);
                    }
                }
                item = Step(item, 1);
            } while (--steps != 0);
        }
        const unsigned tail = Address(SecondEnd()) - Address(last);
        if (tail != 0) {
            // Native forward move is DWORDs then its byte remainder.
            void* destination = first;
            const void* source = last;
            unsigned words = tail >> 2;
            asm volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) :: "memory");
            unsigned bytes = tail & 3u;
            asm volatile("rep movsb" : "+D"(destination), "+S"(source), "+c"(bytes) :: "memory");
        }
        const unsigned count = Fields(this).secondCount;
        Fields(this).secondCount = count - SignedSteps(Address(last) - Address(first));
    }
    ShrinkStorage();
}
}  // namespace nfs::attrib
