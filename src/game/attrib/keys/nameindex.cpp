#include "game/attrib/keys/nameindex.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/byte_record_sort.h"
#include "game/attrib/original_data/objects.h"
#include "game/message/original_data/objects.h"

namespace nfs::attrib {
namespace {
struct __attribute__((may_alias)) Word { unsigned volatile value; };

unsigned ReadWord(const void* storage, unsigned offset = 0) {
    return reinterpret_cast<const Word*>(reinterpret_cast<uintptr_t>(storage) + offset)->value;
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
const void* EntryAt(const void* base, int index) {
    // x86 address arithmetic wraps before the record is read, including -1.
    return reinterpret_cast<const void*>(reinterpret_cast<uintptr_t>(base) +
                                         static_cast<unsigned>(index) * 8u);
}
const void* PointerWord(const void* storage, unsigned offset) {
    return reinterpret_cast<const void*>(ReadWord(storage, offset));
}
const char* EntryName(const void* entry) {
    return reinterpret_cast<const char*>(ReadWord(entry, offsetof(NameIndexEntry, name)));
}
} // namespace

// Native 5CA6A0: count/midpoint arithmetic is signed after 32-bit wrapping.
__attribute__((noipa)) int NFS_THISCALL NameIndex::FindIdentifier(const NameIndex* self, int identifier) {
    int lower = 0;
    int upper = Signed(ReadWord(self, offsetof(NameIndex, count)) - 1u);
    int middle = -1;
    if (upper >= 0) {
        const void* const sorted = PointerWord(self, offsetof(NameIndex, by_id));
        do {
            middle = Signed(static_cast<unsigned>(upper) + static_cast<unsigned>(lower)) >> 1;
            const int heldIdentifier = Signed(ReadWord(EntryAt(sorted, middle)));
            if (identifier > heldIdentifier) {
                lower = Signed(static_cast<unsigned>(middle) + 1u);
            } else if (identifier >= heldIdentifier) {
                return middle;
            } else {
                upper = Signed(static_cast<unsigned>(middle) - 1u);
            }
        } while (upper >= lower);
    }
    // Even an empty table reads the predecessor record; do not add a guard.
    const void* const sorted = PointerWord(self, offsetof(NameIndex, by_id));
    return identifier == Signed(ReadWord(EntryAt(sorted, middle))) ? middle : -1;
}

// Native 5D0640 holds the selected array across the search; the reply is raw text bits.
const char* NFS_THISCALL NameIndex::FindName(const NameIndex* self, int identifier) {
    const void* const sorted = PointerWord(self, offsetof(NameIndex, by_id));
    if (sorted != nullptr) {
        const int index = FindIdentifier(self, identifier);
        return index == -1 ? nullptr : EntryName(EntryAt(sorted, index));
    }
    const int heldCount = Signed(ReadWord(self, offsetof(NameIndex, count)));
    if (heldCount > 0) {
        const void* const source = PointerWord(self, offsetof(NameIndex, source));
        for (int index = 0; index < heldCount; ++index) {
            const void* const entry = EntryAt(source, index);
            if (Signed(ReadWord(entry)) == identifier) return EntryName(entry);
        }
    }
    return nullptr;
}

// Native 5CA570 compares unsigned bytes, checking both terminators before continuing.
int NameIndex::CompareNames(const void* first, const void* second) {
    const auto* right = reinterpret_cast<const volatile unsigned char*>(EntryName(second));
    const auto* left = reinterpret_cast<const volatile unsigned char*>(EntryName(first));
    for (;;) {
        const unsigned char leftHead = left[0];
        const unsigned char rightHead = right[0];
        if (leftHead != rightHead) return leftHead < rightHead ? -1 : 1;
        if (leftHead == 0) return 0;
        const unsigned char leftNext = left[1];
        const unsigned char rightNext = right[1];
        if (leftNext != rightNext) return leftNext < rightNext ? -1 : 1;
        left += 2;
        right += 2;
        if (leftNext == 0) return 0;
    }
}

namespace {
// The two-byte native walk reads each next byte only after its predecessor
// matched and was nonzero. Bytes compare unsigned, including 80..FF.
int TextOrder(const char* first, const char* second) {
    const auto* left = reinterpret_cast<const volatile unsigned char*>(first);
    const auto* right = reinterpret_cast<const volatile unsigned char*>(second);
    for (;;) {
        const unsigned char leftHead = left[0];
        const unsigned char rightHead = right[0];
        if (leftHead != rightHead) return leftHead < rightHead ? -1 : 1;
        if (leftHead == 0) return 0;
        const unsigned char leftNext = left[1];
        const unsigned char rightNext = right[1];
        if (leftNext != rightNext) return leftNext < rightNext ? -1 : 1;
        left += 2;
        right += 2;
        if (leftNext == 0) return 0;
    }
}
}  // namespace

// Native 5CA5D0 returns a sorted position, including its final predecessor read.
__attribute__((noipa, force_align_arg_pointer))
int NFS_THISCALL NameIndex::FindNamePosition(const NameIndex* self, const char* name) {
    int lower = 0;
    int upper = Signed(ReadWord(self, offsetof(NameIndex, count)) - 1u);
    int middle = -1;
    if (upper >= 0) {
        const void* const sorted = PointerWord(self, offsetof(NameIndex, by_name));
        do {
            middle = Signed(static_cast<unsigned>(lower) + static_cast<unsigned>(upper)) >> 1;
            const char* const entry = EntryName(EntryAt(sorted, middle));
            const int order = TextOrder(name, entry);
            if (order > 0) {
                lower = Signed(static_cast<unsigned>(middle) + 1u);
            } else if (order == 0) {
                return middle;
            } else {
                upper = Signed(static_cast<unsigned>(middle) - 1u);
            }
        } while (upper >= lower);
    }
    const void* const sorted = PointerWord(self, offsetof(NameIndex, by_name));
    const char* const entry = EntryName(EntryAt(sorted, middle));
    return TextOrder(name, entry) == 0 ? middle : -1;
}

// Native 5D05A0 keeps the selected table across the search, then reads its ID.
__attribute__((noipa, force_align_arg_pointer))
int NFS_THISCALL NameIndex::FindIdentifierByName(const NameIndex* self, const char* name) {
    const void* const sorted = PointerWord(self, offsetof(NameIndex, by_name));
    if (sorted != nullptr) {
        const int index = FindNamePosition(self, name);
        return index == -1 ? -1 : Signed(ReadWord(EntryAt(sorted, index)));
    }
    const int heldCount = Signed(ReadWord(self, offsetof(NameIndex, count)));
    if (heldCount > 0) {
        const void* const source = PointerWord(self, offsetof(NameIndex, source));
        for (int index = 0; index < heldCount; ++index) {
            const void* const entry = EntryAt(source, index);
            const char* const entryName = EntryName(entry);
            if (TextOrder(name, entryName) == 0) return Signed(ReadWord(entry));
        }
    }
    return -1;
}

namespace {
template<class T>
T& At(NameIndex* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}
}

int NameIndex::CompareIdentifiers(const void* first, const void* second) {
    const unsigned left = ReadWord(first, offsetof(NameIndexEntry, identifier));
    const unsigned right = ReadWord(second, offsetof(NameIndexEntry, identifier));
    return Signed(left - right);
}

// A zero name DWORD terminates the source table. For more than thirty entries,
// allocate two contiguous copies: one ordered by name and one by identifier.
// At thirty entries or fewer the source remains the fallback for both lookups.
void* NFS_THISCALL NameIndex::BuildSortedCopies(
    NameIndex* self, ::nfs::copy::Data_008F6728_Row* rows) {
    using Entry = NameIndexEntry;
    using TableRow = ::nfs::copy::Data_008F6728_Row;
    static_assert(sizeof(TableRow) == sizeof(Entry));
    static_assert(offsetof(TableRow, id) == offsetof(Entry, identifier));
    static_assert(offsetof(TableRow, string) == offsetof(Entry, name));
    constexpr unsigned row_word_count = sizeof(TableRow) / sizeof(unsigned);
    constexpr unsigned id_word = offsetof(TableRow, id) / sizeof(unsigned);
    constexpr unsigned name_word = offsetof(TableRow, string) / sizeof(unsigned);
    unsigned* const table = reinterpret_cast<unsigned*>(rows);
    unsigned count = 0;
    const unsigned* probe = table + name_word;
    while (*probe != 0) {
        probe += row_word_count;
        ++count;
    }
    At<unsigned>(self, offsetof(NameIndex, count)) = count;
    At<unsigned*>(self, offsetof(NameIndex, source)) = table;

    if (static_cast<int>(count) <= 0x1e) {
        At<void*>(self, offsetof(NameIndex, by_name)) = nullptr;
        At<void*>(self, offsetof(NameIndex, by_id)) = nullptr;
        return self;
    }

    unsigned* const block = static_cast<unsigned*>(memory::FastMemAlloc(
        memory::kFastMem, count * sizeof(Entry) * 2u,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A354C))));
    ::nfs::StoreWord<unsigned*>(self, offsetof(NameIndex, by_id),
                                block + count * row_word_count);
    ::nfs::StoreWord<unsigned*>(self, offsetof(NameIndex, by_name), block);

    int index = 0;
    while (index < static_cast<int>(At<unsigned>(self, offsetof(NameIndex, count)))) {
        // Both destinations are re-read each turn. Opaque prevents the paired
        // stores from becoming a memcpy call; the native body makes no such call.
        unsigned* const by_first =
            ::nfs::Opaque(At<unsigned*>(self, offsetof(NameIndex, by_name)));
        by_first[index * row_word_count + id_word] =
            table[index * row_word_count + id_word];
        by_first[index * row_word_count + name_word] =
            table[index * row_word_count + name_word];
        unsigned* const by_second =
            ::nfs::Opaque(At<unsigned*>(self, offsetof(NameIndex, by_id)));
        by_second[index * row_word_count + id_word] =
            table[index * row_word_count + id_word];
        by_second[index * row_word_count + name_word] =
            table[index * row_word_count + name_word];
        ++index;
    }

    ::nfs::stl::ByteRecordSort::Sort(
        At<void*>(self, offsetof(NameIndex, by_name)),
        At<unsigned>(self, offsetof(NameIndex, count)), sizeof(TableRow),
        &NameIndex::CompareNames);
    ::nfs::stl::ByteRecordSort::Sort(
        At<void*>(self, offsetof(NameIndex, by_id)),
        At<unsigned>(self, offsetof(NameIndex, count)), sizeof(TableRow),
        &NameIndex::CompareIdentifiers);
    return self;
}
} // namespace nfs::attrib

NFS_BIND_CODE(0x005ca6a0, nfs::attrib::NameIndex::FindIdentifier);
NFS_DIAGNOSTIC_CODE(0x005ca6a0, nfs::attrib::NameIndex::FindIdentifier);
NFS_BIND_CODE(0x005d0640, nfs::attrib::NameIndex::FindName);
NFS_DIAGNOSTIC_CODE(0x005d0640, nfs::attrib::NameIndex::FindName);
NFS_BIND_CODE(0x005ca570, nfs::attrib::NameIndex::CompareNames);
NFS_DIAGNOSTIC_CODE(0x005ca570, nfs::attrib::NameIndex::CompareNames);
NFS_BIND_CODE(0x005ca5c0, nfs::attrib::NameIndex::CompareIdentifiers);
NFS_DIAGNOSTIC_CODE(0x005ca5c0, nfs::attrib::NameIndex::CompareIdentifiers);

NFS_BIND_CODE(0x005ca5d0, nfs::attrib::NameIndex::FindNamePosition);
NFS_DIAGNOSTIC_CODE(0x005ca5d0, nfs::attrib::NameIndex::FindNamePosition);
NFS_BIND_CODE(0x005d05a0, nfs::attrib::NameIndex::FindIdentifierByName);
NFS_DIAGNOSTIC_CODE(0x005d05a0, nfs::attrib::NameIndex::FindIdentifierByName);
NFS_BIND_CODE(0x005d2ac0, nfs::attrib::NameIndex::BuildSortedCopies);
NFS_DIAGNOSTIC_CODE(0x005d2ac0, nfs::attrib::NameIndex::BuildSortedCopies);
