#include "game/attrib/collections/ugroup.h"

namespace nfs::attrib {
namespace {
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
UGroupRecord* Record(unsigned address) { return reinterpret_cast<UGroupRecord*>(address); }
unsigned Base(const UGroup* self, unsigned flags, unsigned offset) {
    return (flags & 2u) ? Address(self) + (offset << 4) : offset;
}
UGroupRecord* LinearLookup(UGroupRecord* cursor, unsigned end,
                          const volatile unsigned& key) {
    if (Address(cursor) >= end) return cursor;
    const unsigned wanted = key;
    do {
        if (static_cast<volatile UGroupRecord*>(cursor)->key == wanted) return cursor;
        cursor = Record(Address(cursor) + 0x10u);
    } while (Address(cursor) < end);
    return cursor;
}
}  // namespace

UGroupRecord* UGroup::LocateFirst(unsigned key) const { return LocateFirstBorrowed(key); }
UGroupRecord* UGroup::LocateSecond(unsigned key) const { return LocateSecondBorrowed(key); }

// 5CED30/5CF0D0 select the appropriate sorted bit. The three-argument
// FindFirst/FindSecond operations always search sorted ranges and therefore
// cannot replace these one-key lookups used while packages are being loaded.
UGroupRecord* UGroup::LocateFirstBorrowed(const volatile unsigned& key) const {
    const volatile UGroup& fields = *this;
    const unsigned flags = fields.packed;
    const unsigned offset = fields.recordBase;
    UGroupRecord* volatile cursor = Record(Base(this, flags, offset));
    if (cursor == nullptr) return nullptr;
    const unsigned count = flags >> 5;
    if ((flags & 0x10u) != 0) {
        const unsigned wanted = key;
        const unsigned answer = UGroupRecordRange{cursor, count}.LowerBound(cursor, wanted);
        // Read the borrowed incoming key again after the search publishes its
        // cursor. Its raw range may overlap the native argument frame.
        if (answer == key) return cursor;
        return Record(Base(this, flags, offset) + (count << 4));
    }
    return LinearLookup(cursor, Base(this, flags, offset) + (count << 4), key);
}

UGroupRecord* UGroup::LocateSecondBorrowed(const volatile unsigned& key) const {
    const volatile UGroup& fields = *this;
    const unsigned flags = fields.packed;
    const unsigned offset = fields.recordBase;
    const unsigned firstCount = flags >> 5;
    UGroupRecord* volatile cursor = Record(Base(this, flags, offset) + (firstCount << 4));
    if (cursor == nullptr) return nullptr;
    if ((flags & 8u) != 0) {
        const unsigned wanted = key;
        const unsigned count = fields.secondCount;
        const unsigned answer = UGroupRecordRange{cursor, count}.LowerBound(cursor, wanted);
        if (answer == key) return cursor;
        return Record(Base(this, flags, offset) + ((firstCount + count) << 4));
    }
    const unsigned count = fields.secondCount;
    return LinearLookup(cursor, Base(this, flags, offset) + ((firstCount + count) << 4), key);
}
}  // namespace nfs::attrib
