// 0x00424110 -- split a whole across a table of attribute records, writing the
// chosen ones into a caller-supplied array.
//
// The caller (0x0042B820) lays eight records of 0x18 bytes on its own stack,
// presets the +0x0C word of each to the address 0x00890978 (the constructor
// at 0x0040AE10 writes it there, `mov DWORD PTR [eax+0xc],0x890978`), and hands the
// first of them together with the address of a counter. This body fills as
// many of the eight as it decides to and leaves the count behind; nothing here
// bounds the writing, so the eight is the caller's promise, not ours.
//
// Two kinds of record travel through it, told apart by the +0x08 word:
//
//   equal to the word at 0x0090D8C8 -- copied through unchanged, and the
//   proportional arithmetic is not even reached;
//   anything else -- given a share of what is left, rounded to nearest, and
//   dropped entirely when that share rounds to zero.
//
// The share is `amount * remaining / total`, computed by the coprocessor from
// two integers and rounded by adding the 0.5 at 0x00890634 before the
// truncation _ftol performs. Both running totals are then reduced -- the
// remaining by what was granted, the total by the record's own weight -- so
// the divisor tracks the records still to come.
//
// What the head decides, in order:
//
//   0x00424121  the source object; a null one is the refusal, and the counter
//               has already been zeroed by then
//   0x00424141  a ceiling: 0x7FFFFFFD unless the sub-object at +0x48 says
//               otherwise, in which case a global object picks 2 or 3
//   0x0042415F  a budget, by one of two routes depending on the mode at +0x260
//   0x004241DA  the sum of the weights of the records that are not of the
//               distinguished kind
//   0x0042422F  the whole to divide: min(ceiling, max(budget, sum))
//
// The budget slot is only written on the first route (0x0042419B and
// 0x004241A1); on the second it keeps the zero put there at 0x00424166, which
// is why the max at 0x00424233 lets the sum through untouched there.
//
// Convention: `this` arrives in ecx (`mov esi,ecx` at 0x00424119) and the body
// ends on `ret 0x8` at 0x00424374 -- thiscall with two stack arguments. The
// destination is the first (read as `[esp+0x24]` at 0x00424261, once the four
// registers are down) and the counter the second (read as `[esp+0x20]` at
// 0x00424115, with two down). Nothing is returned.
//
// Both argument slots double as scratch once their values are in registers:
// the counter's at 0x004241D4 holds the running total, and the destination's
// at 0x004242DC holds the numerator handed to `fild`. The slot being written
// is not the argument being read.

#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/hook.h"
#include "game/attrib/vehicle/pursuit_car_kind.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/pursuit/aipursuit.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* GetGlobalPursuitLevelAttrib();
}  // namespace nfs::attrib



namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

// One entry of the table, and of the destination as well -- the copy is
// element for element, and the destination stride is the same 0x18
// (`lea edx,[eax+eax*2]` then a scale of eight, at 0x004242A8).
struct Record {
    unsigned first;   // +0x00
    unsigned second;  // +0x04
    void*    kind;    // +0x08  what the compare at 0x0042429B looks at
    unsigned fourth;  // +0x0c
    int      amount;  // +0x10  the weight going in, the share coming out
    unsigned sixth;   // +0x14
};
static_assert(sizeof(Record) == 0x18, "the table's stride is 0x18");

// The array header, and the record the lookup falls back on when the index is
// past the end. Both sizes are the original's own: 0x18 for a record and 0x04
// for the plain integer the head reads.
constexpr unsigned kArrayHeaderSize = 0x8u;
constexpr unsigned kRecordSize = 0x18u;
constexpr unsigned kScalarSize = 0x4u;

// The attribute the first route asks for, at 0x0042417D. Its name is not in
// the image -- the hash is all there is.
constexpr unsigned kBudgetKey = 0x24f7a1bcu;

// 0.5, added before the truncation so that the division rounds to nearest.
constexpr auto kHalf = NFS_DATA_LOCATION(earlySharedFloatHalf);

// The kind that is copied through rather than scaled, and the object the
// ceiling is asked about when the sub-object declines.
constexpr auto kVerbatimKind = ::nfs::attrib::UnrankedPursuitCarKindAddress;
constexpr auto kCeilingOwner = NFS_DATA_LOCATION(bss_0092C67C);

// The unbounded ceiling. Not 0x7FFFFFFF: the head leaves two below the top so
// that the compares below it cannot overflow.
constexpr int kNoCeiling = 0x7ffffffd;

using SourceFn   = void*();
using AskFn      = bool NFS_THISCALL(void*);
using HandleFn   = void* NFS_THISCALL(void*);

// The table the whole body walks, re-read from the source every single turn --
// the original never caches either the pointer or the count, and the helpers
// it calls in between are free to move both.
void* Table(void* source) { return At<void*>(source, 0x8); }

unsigned TableCount(void* source) {
    return static_cast<const Array*>(Table(source))->Count();
}

// The record at `index`, or the fallback when the index has run past the end.
// 0x004241E3 and 0x00424270 are the same shape; the byte offset is carried
// alongside the index rather than multiplied out.
Record* RecordAt(void* source, unsigned index, unsigned offset) {
    unsigned char* const table = static_cast<unsigned char*>(Table(source));
    if (index < reinterpret_cast<const Array*>(table)->Count()) {
        return reinterpret_cast<Record*>(table + kArrayHeaderSize + offset);
    }
    return static_cast<Record*>(
        DefaultValuePtr(kRecordSize));
}

// The six words, in the order the original writes them: the fourth first, then
// the rest from the front. 0x004242A5 and 0x004242F9 are the same sequence.
void CopyRecord(Record* destination, const Record* source) {
    destination->fourth = source->fourth;
    destination->first = source->first;
    destination->second = source->second;
    destination->kind = source->kind;
    destination->amount = source->amount;
    destination->sixth = source->sixth;
}

}  // namespace

void NFS_THISCALL SplitAcrossRecords_424110(void* self, void* out,
                                            int* count) {
    auto* const pursuit = static_cast<::nfs::ai::AIPursuit*>(self);
    Record* const destination = static_cast<Record*>(out);
    *count = 0;

    void* const source = ::nfs::Named<SourceFn>(&::nfs::attrib::GetGlobalPursuitLevelAttrib)();
    if (source == nullptr) {
        return;
    }

    // 0x00424132. The sub-object is asked first; only when it says no does the
    // global one get to lower the ceiling to two or three.
    void* const sub = static_cast<unsigned char*>(self) + 0x48;
    int ceiling = kNoCeiling;
    if (!reinterpret_cast<AskFn*>(VtableOf(sub)[0x8c / 4])(sub)) {
        void* const owner = Global<void*>(NFS_LOCATION_ADDRESS(kCeilingOwner));
        ceiling = reinterpret_cast<AskFn*>(VtableOf(owner)[0x28 / 4])(owner)
                      ? 2
                      : 3;
    }

    int budget = 0;
    int allowed = 0;
    if (At<int>(self, 0x260) == 2) {
        // 0x00424170. The sub-object hands over a bound handle and the budget
        // comes out of it as a plain integer.
        void* const bound =
            reinterpret_cast<HandleFn*>(VtableOf(sub)[0x140 / 4])(sub);
        void* value =
            static_cast<const CollectionHandle*>(bound)->ValuePointer(kBudgetKey, 0);
        if (value == nullptr) {
            value = DefaultValuePtr(kScalarSize);
        }
        allowed = *static_cast<const int*>(value);
        budget = allowed;
        if (ceiling < allowed) {
            budget = ceiling;
            allowed = ceiling;
        }
    } else {
        // 0x004241A9. A difference of two of our own fields, floored at zero
        // by the setle/dec/and at 0x004241B7, and the budget stays at nought.
        const int spread = pursuit->field_18c - pursuit->field_194;
        allowed = spread > 0 ? spread : 0;
        if (ceiling < allowed) {
            allowed = ceiling;
        }
    }

    // 0x004241CE. The weight of everything that is not of the distinguished
    // kind. A table with no records leaves the sum at nought.
    int total = 0;
    if (TableCount(source) != 0) {
        unsigned index = 0;
        unsigned offset = 0;
        do {
            const Record* const record = RecordAt(source, index, offset);
            if (record->kind != Global<void*>(NFS_LOCATION_ADDRESS(kVerbatimKind))) {
                total += record->amount;
            }
            ++index;
            offset += kRecordSize;
        } while (index < TableCount(source));
    }

    // 0x0042422F. The whole to divide, pinched between the two limits.
    int whole = budget;
    if (total > whole) {
        whole = total;
    }
    if (allowed < whole) {
        whole = allowed;
    }

    // 0x00424243. A second walk of the same table, this one handing out the
    // shares. The count is re-read once more before the first turn, so an
    // emptied table returns without touching the destination.
    if (TableCount(source) == 0) {
        return;
    }
    int remaining = whole;
    unsigned index = 0;
    unsigned offset = 0;
    do {
        Record* const record = RecordAt(source, index, offset);
        if (record->kind == Global<void*>(NFS_LOCATION_ADDRESS(kVerbatimKind))) {
            CopyRecord(&destination[*count], record);
            ++*count;
            ++index;
            offset += kRecordSize;
            continue;
        }

        // 0x004242D2. The numerator is a plain product of two integers -- it
        // is allowed to overflow, and the original lets it. The divisor is the
        // running total, taken by `fidiv` as an integer; a zero one gives the
        // coprocessor's infinity, exactly as it does in the original.
        const int weight = record->amount;
        const int numerator = weight * remaining;
        const long double scaled = static_cast<long double>(numerator) /
                                       static_cast<long double>(total) +
                                   *::nfs::OpaqueAt<const float>(NFS_LOCATION_ADDRESS(kHalf));
        const int share = static_cast<int>(static_cast<long long>(scaled));
        if (share != 0) {
            Record* const slot = &destination[*count];
            CopyRecord(slot, record);
            slot->amount = share;
            ++*count;
            remaining -= share;
            total -= weight;
        }
        ++index;
        offset += kRecordSize;
    } while (index < TableCount(source));
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00424110, nfs::attrib::SplitAcrossRecords_424110);
NFS_DIAGNOSTIC_CODE(0x00424110, nfs::attrib::SplitAcrossRecords_424110);
