#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/stl/algorithms/fillrecords.h"
#include "platform/win32/collidewatch.h"

#include <cstdint>

namespace nfs::stl {

namespace {

// std::fill_n over a record of `Words` four-byte words. One value, written
// `count` times; the source is read afresh every iteration and never advanced,
// which is what makes this fill rather than copy.
//
// Two things are the original's and neither is academic. The null test sits
// INSIDE the loop and the destination advances whether or not it wrote, so a
// null destination does not stop the walk -- the second iteration already
// holds `Words * 4` and writes there. And an empty count answers null rather
// than the destination it was given, because the original tests the count in
// the register it returns in.
template <unsigned Words>
void* FillN(void* dest, unsigned count, const void* value) {
    if (count == 0u) {
        return nullptr;
    }
    std::uintptr_t out = reinterpret_cast<std::uintptr_t>(dest);
    const unsigned* const from = static_cast<const unsigned*>(value);
    do {
        if (out != 0u) {
            unsigned* const row = reinterpret_cast<unsigned*>(out);
            for (unsigned word = 0u; word < Words; ++word) {
                row[word] = from[word];
            }
        }
        out += Words * 4u;
        --count;
    } while (count != 0u);
    return reinterpret_cast<void*>(out);
}

}  // namespace

// 0x0041DD00, and byte for byte the same body at 0x0041DDA0 and 0x006DD990.
// Three words, stride 0x0C. The eight-byte sibling of this instantiation is
// already ours as stl::FillNPairs, and it sits at 0x0041DCD0 and 0x0041DDE0 --
// on either side of these two.
void* FillThreeWordRecords(void* dest, unsigned count, const void* value) {
    return FillN<3u>(dest, count, value);
}

// 0x006EC150. std::copy over sixteen-byte elements, and the only member of
// the family here with no null test on the destination: the original walks
// [first, last) and writes four words a step without ever looking at dest.
//
// The four words go read-write, read-write: that is the original's order and
// it is the order that matters when the ranges overlap.
void* AssignFourWordRecords(const void* first, const void* last, void* dest) {
    const unsigned* from = static_cast<const unsigned*>(first);
    const unsigned* const end = static_cast<const unsigned*>(last);
    unsigned* out = static_cast<unsigned*>(dest);
    while (from != end) {
        out[0] = from[0];
        out[1] = from[1];
        out[2] = from[2];
        out[3] = from[3];
        from += 4;
        out += 4;
    }
    return out;
}

// 0x00706BD0. Eleven words, stride 0x2C.
void* FillElevenWordRecords(void* dest, unsigned count, const void* value) {
    return FillN<11u>(dest, count, value);
}

// 0x00772610. Ten words, stride 0x28.
void* FillTenWordRecords(void* dest, unsigned count, const void* value) {
    return FillN<10u>(dest, count, value);
}

// 0x00772640. Twelve words, stride 0x30.
void* FillTwelveWordRecords(void* dest, unsigned count, const void* value) {
    return FillN<12u>(dest, count, value);
}


// 0x00425B50. Fill `count` consecutive records of thirty-two bytes with one
// and the same source record.
//
// The null check inside the loop is not a guard: the destination pointer is
// raised by 0x20 on every turn, so a null destination skips exactly the first
// record and then writes to address 0x20, 0x40 and onward. Hoisting it out of
// the loop would be a different function, and so the check stays where the
// original put it.
//
// The count is compared with `jbe`, unsigned, so it is a count and not a
// signed length. Advance an unsigned address word so wraparound can reach
// zero on a later turn and still take that turn's null branch.
void* FillRecords_425b50(void* dest, unsigned count, const void* source) {
    if (count == 0u) {
        return nullptr;
    }
    std::uintptr_t out = reinterpret_cast<std::uintptr_t>(dest);
    const unsigned* const in = static_cast<const unsigned*>(source);
    for (unsigned left = count; left != 0u; --left) {
        if (out != 0u) {
            unsigned* const row = reinterpret_cast<unsigned*>(out);
            row[0] = in[0];
            row[1] = in[1];
            row[2] = in[2];
            row[3] = in[3];
            row[4] = in[4];
            row[5] = in[5];
            row[6] = in[6];
            row[7] = in[7];
        }
        out += 0x20u;
    }
    return reinterpret_cast<void*>(out);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0041dd00, nfs::stl::FillThreeWordRecords);
NFS_DIAGNOSTIC_CODE(0x0041dd00, nfs::stl::FillThreeWordRecords);
NFS_BIND_CODE(0x0041dda0, nfs::stl::FillThreeWordRecords);
NFS_DIAGNOSTIC_CODE(0x0041dda0, nfs::stl::FillThreeWordRecords);
NFS_BIND_CODE(0x00425b50, nfs::stl::FillRecords_425b50);
NFS_DIAGNOSTIC_CODE(0x00425b50, nfs::stl::FillRecords_425b50);
NFS_BIND_CODE(0x006dd990, nfs::stl::FillThreeWordRecords);
NFS_DIAGNOSTIC_CODE(0x006dd990, nfs::stl::FillThreeWordRecords);
NFS_BIND_CODE(0x006ec150, nfs::stl::AssignFourWordRecords);
NFS_DIAGNOSTIC_CODE(0x006ec150, nfs::stl::AssignFourWordRecords);
NFS_BIND_CODE(0x00706bd0, nfs::stl::FillElevenWordRecords);
NFS_DIAGNOSTIC_CODE(0x00706bd0, nfs::stl::FillElevenWordRecords);
NFS_BIND_CODE(0x00772610, nfs::stl::FillTenWordRecords);
NFS_DIAGNOSTIC_CODE(0x00772610, nfs::stl::FillTenWordRecords);
NFS_BIND_CODE(0x00772640, nfs::stl::FillTwelveWordRecords);
NFS_DIAGNOSTIC_CODE(0x00772640, nfs::stl::FillTwelveWordRecords);
