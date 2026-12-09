#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

constexpr unsigned kNoReferenceKind = 0x100u;

// The stock compare reads a full word but its requested kind is one byte.
// Preserve the matchable words outside the mode table without depending on
// the order of the neighbouring rank, mask and coefficient tables.
constexpr unsigned AdjacentReferenceKind(int tag) {
    constexpr unsigned char firstRankWords[] = {1, 2, 3, 4, 5, 7, 11, 19, 35, 67, 0};
    if (tag >= -109 && tag <= -99) return firstRankWords[tag + 109];
    if (tag == -128 || tag == -127 || (tag >= -93 && tag <= -88)) return 2;
    if (tag >= -96 && tag <= -94) return 1;
    if (tag >= -87 && tag <= -34) return 3;
    if ((tag >= -126 && tag <= -110) || tag == -97 || tag == -33 || tag == 49) return 0;
    if (tag >= 16 && tag <= 24) return (1u << (tag - 16)) - 1u;
    return kNoReferenceKind;
}

bool MatchesReferenceKind(signed char tag, unsigned char wanted) {
    const auto& modeKinds = ::nfs::copy::rdata_008C4D50;
    if (static_cast<unsigned>(tag) < sizeof(modeKinds) / sizeof(modeKinds[0])) {
        return modeKinds[tag] == wanted;
    }
    return AdjacentReferenceKind(tag) == wanted;
}

}  // namespace

// 0x008075aa. Looks along the twelve offsets at self+0x6ac from one cell and
// picks out up to two neighbours of the kind asked for, leaving the answer in
// one of two triples of the object -- 0x3c/0x40/0x44 when the kind is 1, and
// 0x48/0x4c/0x50 otherwise.
//
// The cell is `self[0x230] * row + column`, and each of the twelve offsets is
// added to it in turn. Two parallel arrays are read at the result: the bytes
// at self+0x6f4 give a tag, signed, and the words at self+0x6f8 give the value
// that is being looked for. A tag counts when the original word at
// 0x008c4d50 + tag*4 equals the kind, including signed tags outside the
// normal mode table.
//
// The first pass stops at the first non-zero value; the second carries on from
// the offset after it, looking for a value that is neither zero nor the first
// one. What the caller is told through `count_out` -- and only when the kind
// is 1 -- is 1 for nothing found, 2 for one, and 0 for two, which is a count of
// how many ways are still open rather than of what was found.
//
// The second value is zero unless the second pass found one: the original
// keeps it in a slot it writes once at the top and never again, and reaches
// the store from the second pass by jumping past the read.
//
// Both passes leave the offset they stopped at, twelve when they ran out, and
// it is that offset -- not the one after -- that goes into the triple.
void PickNeighbourPair_8075aa(void* self, int row, int column,
                              unsigned char kind, int* count_out) {
    const int cell = At<int>(self, 0x230) * row + column;
    const signed char* const tags = At<const signed char*>(self, 0x6f4);
    const int* const values = At<const int*>(self, 0x6f8);

    int first = 0;
    int second = 0;
    int open = 1;

    int i = 0;
    for (; i < 12; ++i) {
        const int index = At<int>(self, 0x6ac + i * 4) + cell;
        const signed char tag = tags[index];
        if (MatchesReferenceKind(tag, kind)) {
            const int value = values[index];
            if (value != 0) {
                first = value;
                open = 2;
                break;
            }
        }
    }

    const int stopped = i;

    for (++i; i < 12; ++i) {
        const int index = At<int>(self, 0x6ac + i * 4) + cell;
        const signed char tag = tags[index];
        if (MatchesReferenceKind(tag, kind)) {
            const int value = values[index];
            if (value != first && value != 0) {
                second = value;
                open = 0;
                break;
            }
        }
    }

    if (kind == 1) {
        *count_out = open;
        At<int>(self, 0x44) = stopped;
        At<int>(self, 0x3c) = first;
        At<int>(self, 0x40) = second;
    } else {
        At<int>(self, 0x50) = stopped;
        At<int>(self, 0x48) = first;
        At<int>(self, 0x4c) = second;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008075aa, nfs::video::PickNeighbourPair_8075aa);
NFS_DIAGNOSTIC_CODE(0x008075aa, nfs::video::PickNeighbourPair_8075aa);
