#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car



namespace nfs::stl {

// The forty-eight byte element the heap helpers at 0x006B1770 / 0x006B1810
// move by value.
struct Element6b1770 {
    unsigned words[12];
};

using Adjust6b1770Fn = void(Element6b1770* first, int hole, int count,
                            Element6b1770 value);

// 0x006B1770, 108 bytes. make_heap over 48-byte elements: count is
// (last - first) / 48 (`imul 0x2AAAAAAB; sar 3`), and for every index from
// count/2 - 1 down to 0 the adjust-heap 0x006A6C00 (cdecl, `add esp,0x3c`)
// gets (first, index, count, copy of first[index]). Cdecl, bare `ret`.
void MakeHeap_6b1770(Element6b1770* first, Element6b1770* last) {
    const int count = static_cast<int>(last - first);
    int hole = count / 2;
    while (hole > 0) {
        --hole;
        ::nfs::CodeAt<Adjust6b1770Fn>(0x006a6c00u)(first, hole, count,
                                                   first[hole]);
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006b1770, nfs::stl::MakeHeap_6b1770);
NFS_DIAGNOSTIC_CODE(0x006b1770, nfs::stl::MakeHeap_6b1770);
