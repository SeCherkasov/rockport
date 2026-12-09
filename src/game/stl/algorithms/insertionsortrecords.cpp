#include "game/containers/key_partition.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep03 {
}  // namespace nfs::sweep03



namespace nfs::stl {

namespace {

// Eight-byte entries keyed as one unsigned 64-bit number: high word at +4
// compared first (`ja`/`jb`), then the low word (`jae`).
struct Key6e2560 {
    unsigned low;
    unsigned high;
};

bool Less_6e2560(const Key6e2560& left, const Key6e2560& right) {
    if (left.high != right.high) {
        return left.high < right.high;
    }
    return left.low < right.low;
}

// 0x006CED90, the eight-byte rotate (stl/rotate.cpp): cdecl, the original
// pushes two trailing zeros at both sites.
using Rotate6e2560Fn = void(void* first, void* middle, void* last,
                            unsigned zero1, unsigned zero2);

}  // namespace

// 0x006E2560, 140 bytes. _Insertion_sort over eight-byte entries with a
// 64-bit unsigned key; the rotate at 0x006CED90 moves each entry into
// place. The inner walk is unguarded: the first test has just shown
// `*first <= *next`. Both `first != hole` tests (0x006E2591, 0x006E25C2)
// and `next != next+1` are kept. cdecl, bare `ret`.
__attribute__((always_inline)) static inline void InsertionSortKeys_6e2560(Key6e2560* first, Key6e2560* last) {
    if (first == last) {
        return;
    }
    Key6e2560* next = first + 1;
    if (next == last) {
        return;
    }
    do {
        Key6e2560* const after = next + 1;
        const Key6e2560 key = *next;
        if (Less_6e2560(key, *first)) {
            if (first != next && next != after) {
                ::nfs::CodeAt<Rotate6e2560Fn>(0x006ced90u)(first, next, after,
                                                           0u, 0u);
            }
        } else if (Less_6e2560(key, *(next - 1))) {
            Key6e2560* hole = next - 1;
            while (Less_6e2560(key, *(hole - 1))) {
                --hole;
            }
            if (hole != next && next != after) {
                ::nfs::CodeAt<Rotate6e2560Fn>(0x006ced90u)(hole, next, after,
                                                           0u, 0u);
            }
        }
        next = after;
    } while (next != last);
}
namespace {

// A 0x2C-byte record keyed on the unsigned word at +0x24.
struct Record7097b0 {
    unsigned words[11];
};

unsigned KeyOf_7097b0(const Record7097b0& record) {
    return record.words[9];
}

// 0x00707320 (InsertSortedRecord): cdecl, base, hole,
// top and the record by value (eleven words).
using Push7097b0Fn = void(Record7097b0* base, int hole, int top,
                          Record7097b0 value);

}  // namespace

// 0x007097B0, 147 bytes. _Adjust_heap over 0x2C-byte records: the hole
// sinks to the larger child (`jae` keeps the right one on equal keys,
// 0x007097E1), a last lone child is taken when the walk ends exactly at
// `bottom` (0x00709803), and the value is pushed back up from there by
// 0x00707320 with the original hole as the top. Each move is an
// eleven-word `rep movs`. cdecl, bare `ret`.
void AdjustHeapRecords_7097b0(Record7097b0* base, int hole, int bottom,
                              Record7097b0 value) {
    const int top = hole;
    int child = hole * 2 + 2;
    while (child < bottom) {
        if (KeyOf_7097b0(base[child]) < KeyOf_7097b0(base[child - 1])) {
            --child;
        }
        ::nfs::CopyWords(&base[hole], &base[child], 11u);
        hole = child;
        child = child * 2 + 2;
    }
    if (child == bottom) {
        ::nfs::CopyWords(&base[hole], &base[bottom - 1], 11u);
        hole = bottom - 1;
    }
    ::nfs::CodeAt<Push7097b0Fn>(0x00707320u)(base, hole, top, value);
}
namespace {

// 0x00707380, the 0x2C-byte rotate (stl/rotate.cpp RotateChunks): cdecl,
// two trailing zeros pushed at every site.
using Rotate70e1a0Fn = void(void* first, void* middle, void* last,
                            unsigned zero1, unsigned zero2);
// 0x007097B0 (above): cdecl, base, hole, bottom and the record by value.
using Adjust70f070Fn = void(Record7097b0* base, int hole, int bottom,
                            Record7097b0 value);

}  // namespace

// 0x0070E1A0, 114 bytes. _Insertion_sort over 0x2C-byte records keyed on
// the unsigned word at +0x24, moving each through the rotate at 0x00707380.
// The inner walk is unguarded, as in every copy of this template. cdecl,
// bare `ret`.
void InsertionSortRecords_70e1a0(Record7097b0* first, Record7097b0* last) {
    if (first == last) {
        return;
    }
    Record7097b0* next = first + 1;
    if (next == last) {
        return;
    }
    do {
        const unsigned key = KeyOf_7097b0(*next);
        if (key < KeyOf_7097b0(*first)) {
            if (first != next && next != next + 1) {
                ::nfs::CodeAt<Rotate70e1a0Fn>(0x00707380u)(first, next,
                                                           next + 1, 0u, 0u);
            }
        } else if (key < KeyOf_7097b0(*(next - 1))) {
            Record7097b0* hole = next - 1;
            while (key < KeyOf_7097b0(*(hole - 1))) {
                --hole;
            }
            if (hole != next && next != next + 1) {
                ::nfs::CodeAt<Rotate70e1a0Fn>(0x00707380u)(hole, next,
                                                           next + 1, 0u, 0u);
            }
        }
        ++next;
    } while (next != last);
}

// 0x0070F070, 148 bytes. _Sort_heap over 0x2C-byte records: while more
// than one record remains, the last is copied aside, the first moved into
// its place, and the heap re-adjusted from hole 0 over one record fewer
// (0x007097B0). The counts are the signed byte distance over 0x2C
// (`imul 0x2E8BA2E9; sar 3`). cdecl, bare `ret`.
void SortHeapRecords_70f070(Record7097b0* first, Record7097b0* last) {
    int bytes = static_cast<int>(reinterpret_cast<unsigned char*>(last) -
                                 reinterpret_cast<unsigned char*>(first));
    while (bytes / 0x2c > 1) {
        Record7097b0* const back = reinterpret_cast<Record7097b0*>(
            reinterpret_cast<unsigned char*>(first) + bytes - 0x2c);
        Record7097b0 value;
        ::nfs::CopyWords(&value, back, 11u);
        ::nfs::CopyWords(back, first, 11u);
        ::nfs::Named<Adjust70f070Fn>(&::nfs::stl::AdjustHeapRecords_7097b0)(first, 0,
                                                   (bytes - 0x2c) / 0x2c,
                                                   value);
        bytes -= 0x2c;
    }
}

}  // namespace nfs::stl

namespace nfs::containers {
void KeyPartition::InsertEffectDrawRecords(unsigned char* first, unsigned char* last) {
    stl::InsertionSortKeys_6e2560(reinterpret_cast<stl::Key6e2560*>(first), reinterpret_cast<stl::Key6e2560*>(last));
}
}  // namespace nfs::containers


NFS_BIND_CODE(0x0070e1a0, nfs::stl::InsertionSortRecords_70e1a0);
NFS_DIAGNOSTIC_CODE(0x0070e1a0, nfs::stl::InsertionSortRecords_70e1a0);
NFS_BIND_CODE(0x0070f070, nfs::stl::SortHeapRecords_70f070);
NFS_DIAGNOSTIC_CODE(0x0070f070, nfs::stl::SortHeapRecords_70f070);
NFS_BIND_CODE(0x006e2560, nfs::containers::KeyPartition::InsertEffectDrawRecords);
NFS_DIAGNOSTIC_CODE(0x006e2560, nfs::containers::KeyPartition::InsertEffectDrawRecords);
NFS_BIND_CODE(0x007097b0, nfs::stl::AdjustHeapRecords_7097b0);
NFS_DIAGNOSTIC_CODE(0x007097b0, nfs::stl::AdjustHeapRecords_7097b0);
