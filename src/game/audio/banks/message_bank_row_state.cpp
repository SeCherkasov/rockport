#include "game/audio/banks/message_bank_row_state.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {
// Accepted proportional-position provider; its arithmetic and ECX front stay owned there.
int Scale_832a3e(unsigned scale, int total, int step);
namespace {
typedef unsigned AliasWord __attribute__((may_alias));
typedef unsigned char AliasByte __attribute__((may_alias));
struct __attribute__((may_alias)) RowHeader {
    unsigned char unk_00[5];
    unsigned char entryCount;
    unsigned char historyCount;
};
static_assert(sizeof(unsigned) == 4 && sizeof(void*) == 4);
static_assert(offsetof(RowHeader, entryCount) == 5);
static_assert(offsetof(RowHeader, historyCount) == 6);
volatile RowHeader& Header(void* record) {
    return *static_cast<volatile RowHeader*>(record);
}
volatile AliasByte* Advance(volatile AliasByte* base, unsigned distance) {
    return reinterpret_cast<volatile AliasByte*>(reinterpret_cast<unsigned>(base) + distance);
}
unsigned CurrentSlice() {
    return *reinterpret_cast<volatile AliasWord*>(NFS_AT(bss_009C2BF4));
}
} // namespace

__attribute__((noipa)) void MessageBankRowState::PushIncoming(volatile Word* input) {
    void* const record = reinterpret_cast<void*>(input[0]);
    const unsigned char count = Header(record).historyCount;
    if (count == 0) return;
    auto* const row = reinterpret_cast<volatile AliasByte*>(MessageBankLayout::Rows(record));
    unsigned char cursor = row[0];
    if (cursor < count) {
        const unsigned char value = *reinterpret_cast<volatile AliasByte*>(input + 1);
        *Advance(row, static_cast<unsigned>(cursor) + 1u) = value;
    }
    cursor = static_cast<unsigned char>(cursor + 1u);
    if (cursor >= Header(record).historyCount) cursor = 0;
    row[0] = cursor;
}

__attribute__((noipa)) unsigned MessageBankRowState::FindRecentIncoming(volatile Word* input) {
    void* const record = reinterpret_cast<void*>(input[0]);
    const int count = Header(record).historyCount;
    if (count <= 0) return 0;
    auto* const row = reinterpret_cast<volatile AliasByte*>(MessageBankLayout::Rows(record));
    int cursor = row[0];
    for (int distance = 1; distance <= count; ++distance) {
        --cursor;
        if (cursor < 0) cursor = count - 1;
        unsigned value = *Advance(row, static_cast<unsigned>(cursor) + 1u);
        asm volatile("" : "+r"(value) : : "memory");
        if (value == input[1]) return static_cast<unsigned>(distance);
    }
    return 0;
}

__attribute__((noipa)) void MessageBankRowState::ClearBitmap(void* record) {
    auto* const row = reinterpret_cast<volatile AliasByte*>(MessageBankLayout::RowBase(record));
    if (row[0] == 0) return;
    const unsigned bytes = (Header(record).entryCount + 7u) / 8u;
    auto* const begin = Advance(row, 1u);
    auto* words = reinterpret_cast<volatile AliasWord*>(begin);
    for (unsigned index = 0; index != bytes / 4u; ++index) words[index] = 0;
    volatile AliasByte* tail = Advance(begin, bytes & ~3u);
    for (unsigned left = bytes & 3u; left != 0; --left) *tail++ = 0;
}

__attribute__((noipa)) void MessageBankRowState::MarkBitmapRange(void* record) {
    auto* const row = reinterpret_cast<volatile AliasByte*>(MessageBankLayout::RowBase(record));
    const unsigned span = row[0];
    if (span == 0) return;
    const unsigned slice = CurrentSlice() % span;
    const int width = Header(record).entryCount;
    const int first = Scale_832a3e(slice, width, static_cast<int>(span));
    const int last = Scale_832a3e(slice + 1u, width, static_cast<int>(span));
    const unsigned difference = static_cast<unsigned>(last) - static_cast<unsigned>(first);
    if (__builtin_bit_cast(int, difference) <= 0) return;
    unsigned bit = static_cast<unsigned>(first) & 7u;
    volatile AliasByte* cursor = Advance(row, (static_cast<unsigned>(first) >> 3) + 1u);
    for (unsigned remaining = difference; remaining != 0; --remaining) {
        const unsigned char prior = *cursor;
        *cursor = static_cast<unsigned char>(prior | (1u << bit));
        if (++bit == 8u) {
            bit = 0;
            ++cursor;
        }
    }
}
} // namespace nfs::audio
