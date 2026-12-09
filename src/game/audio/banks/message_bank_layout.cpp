#include "game/audio/banks/message_bank_layout.h"
#include <cstddef>

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) BankHeader {
    unsigned char unk_00[4];
    unsigned char rowCountAndFlags;
    unsigned char entryCount;
    unsigned char rowLength;
    unsigned char bitmapBitCount;
    unsigned char maskShape;
    unsigned char unk_09;
    unsigned char sectionFlags;
};
struct __attribute__((may_alias)) TaggedRow {
    unsigned char marker;
    unsigned char unk_01;
    unsigned char tag;
    unsigned char unk_03[5];
};
typedef unsigned AliasWord __attribute__((may_alias));
typedef unsigned short AliasHalf __attribute__((may_alias));
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(offsetof(BankHeader, rowCountAndFlags) == 4);
static_assert(offsetof(BankHeader, entryCount) == 5);
static_assert(offsetof(BankHeader, rowLength) == 6);
static_assert(offsetof(BankHeader, maskShape) == 8);
static_assert(offsetof(BankHeader, bitmapBitCount) == 7);
static_assert(offsetof(BankHeader, sectionFlags) == 10);
static_assert(sizeof(MessageBankLayout::OptionalSection) == 8);
static_assert(offsetof(MessageBankLayout::OptionalSection, count) == 0);
static_assert(offsetof(MessageBankLayout::OptionalSection, data) == 4);
static_assert(sizeof(TaggedRow) == 8 && offsetof(TaggedRow, tag) == 2);
volatile BankHeader& Header(void* record) {
    return *static_cast<volatile BankHeader*>(record);
}
unsigned char* Advance(void* base, unsigned distance) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(base) + distance);
}
unsigned MaskTablePadding(void* record) {
    return (((Header(record).maskShape >> 4) + 1u) * 3u) & ~3u;
}
} // namespace

// 831C0C: hold the record across the accepted header-end provider, then
// fetch the bitmap dimensions from that same record. All address sums wrap32.
__attribute__((noipa)) unsigned char* MessageBankLayout::BitmapEnd(void* record) {
    unsigned char* const base = PackedData(record);
    unsigned bits = Header(record).bitmapBitCount;
    asm volatile("" : "+r"(bits) : : "memory");
    const int bytesPerRow = (static_cast<int>(bits) + 7) / 8;
    const unsigned rows = Header(record).rowLength;
    return Advance(base, ((static_cast<unsigned>(bytesPerRow) * rows) * 2u + 3u) & ~3u);
}
// 831C3B: flags and record stay held; dimensions and the caller's output
// word are deliberately fetched later, at their original publication stages.
__attribute__((noipa)) int MessageBankLayout::ReadOptionalSectionIncoming(volatile Word* input) {
    void* const record = reinterpret_cast<void*>(input[0]);
    const unsigned flags = Header(record).sectionFlags;
    if ((flags & 0x10u) == 0) return 0;
    unsigned char* const bitmapEnd = BitmapEnd(record);
    unsigned char* cursor = Advance(bitmapEnd, MaskTablePadding(record));
    if ((flags & 0x08u) != 0) {
        const unsigned rows = Header(record).rowLength;
        cursor = Advance(cursor, (rows * 2u + 7u) & ~3u);
    }
    unsigned count = *static_cast<volatile unsigned char*>(cursor);
    asm volatile("" : "+r"(count) : : "memory");
    auto* const output = reinterpret_cast<volatile OptionalSection*>(input[1]);
    output->count = count;
    output->data = Advance(cursor, 2u);
    return 1;
}

__attribute__((noipa)) unsigned char* MessageBankLayout::HeaderEnd(void* record) {
    unsigned entries = Header(record).entryCount;
    asm volatile("" : "+r"(entries) : : "memory");
    const unsigned rows = Header(record).rowCountAndFlags & 0x7fu;
    return Advance(record, ((rows + 2u) * entries + 15u) & ~3u);
}
__attribute__((noipa)) unsigned char* MessageBankLayout::RowBase(void* record) {
    unsigned char* const base = HeaderEnd(record);
    const unsigned rows = Header(record).rowCountAndFlags & 0x7fu;
    return Advance(base, rows * 4u);
}
__attribute__((noipa)) unsigned char* MessageBankLayout::Rows(void* record) {
    unsigned char* const base = RowBase(record);
    if ((Header(record).rowCountAndFlags & 0x80u) == 0) return base;
    const int entries = Header(record).entryCount;
    return Advance(base, static_cast<unsigned>((entries + 7) / 8 + 1));
}
__attribute__((noipa)) unsigned char* MessageBankLayout::RowEnd(void* record) {
    unsigned char* const base = Rows(record);
    const unsigned count = Header(record).rowLength;
    return count == 0 ? base : Advance(base, count + 1u);
}
__attribute__((noipa)) unsigned MessageBankLayout::ReadWordIncoming(volatile Word* input) {
    void* const record = reinterpret_cast<void*>(input[0]);
    void* const blockEnd = BitmapEnd(record);
    unsigned padding = MaskTablePadding(record);
    asm volatile("" : "+r"(padding) : : "memory");
    unsigned char* const table = Advance(blockEnd, padding);
    const unsigned index = input[1];
    const unsigned low = *reinterpret_cast<volatile AliasHalf*>(Advance(table, index * 2u + 4u));
    return (index & 0xffff0000u) | low;
}
__attribute__((noipa)) unsigned MessageBankLayout::ReadMask(void* record) {
    void* const blockEnd = BitmapEnd(record);
    return *reinterpret_cast<volatile AliasWord*>(Advance(blockEnd, MaskTablePadding(record)));
}
__attribute__((noipa)) void MessageBankLayout::ApplyTaggedFlagsIncoming(
    void* header, volatile Word* input) {
    void* const record = reinterpret_cast<void*>(input[0]);
    auto* const table = static_cast<volatile AliasWord*>(MessageBankLayout::RecordTail(record));
    const int count = static_cast<signed char>(Header(header).rowCountAndFlags);
    if (count <= 0) return;
    auto* row = reinterpret_cast<volatile TaggedRow*>(Advance(header, 12u));
    for (int index = 0; index < count; ++index) {
        if (row->marker == 0xfeu) {
            const unsigned tag = row->tag;
            if ((tag & 0x80u) != 0) {
                const auto* const order = reinterpret_cast<volatile unsigned char*>(input[1]);
                unsigned bit = order[index];
                asm volatile("" : "+r"(bit) : : "memory");
                const unsigned prior = table[tag & 0x7fu];
                table[tag & 0x7fu] = prior | (1u << (bit & 31u));
            }
        }
        row = reinterpret_cast<volatile TaggedRow*>(
            Advance(const_cast<TaggedRow*>(row), sizeof(TaggedRow)));
    }
}
__attribute__((noipa)) void MessageBankLayout::ClearFlag(void* record, int bit) {
    const int byte = bit / 8;
    const int shift = bit % 8;
    unsigned char* const row = RowBase(record);
    const unsigned char mask = static_cast<unsigned char>(1u << (static_cast<unsigned>(shift) & 31u));
    volatile unsigned char* const destination = Advance(row, static_cast<unsigned>(byte) + 1u);
    const unsigned char prior = *destination;
    *destination = static_cast<unsigned char>(prior & static_cast<unsigned char>(~mask));
}
} // namespace nfs::audio
