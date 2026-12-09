#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// InsertionSort, zPhysics.obj.

namespace nfs::stl {
// 0x0067E430, 150 bytes. std::_Insertion_sort with a predicate over the
// 24-byte elements of 0x00681020: each element that the predicate (cdecl,
// answers in al) puts before the first is rotated to the front with
// 0x0066F8A0 (cdecl of five, the last two pushed as zero); otherwise the
// run is scanned down, unguarded, while the predicate holds and the element
// is rotated into place when it moved at all. Cdecl, bare `ret`.
using Pred67e430Fn = bool(unsigned char* left, unsigned char* right);
using Rotate67e430Fn = void(unsigned char* first, unsigned char* middle,
                            unsigned char* last, int, int);

void InsertionSort_67e430(unsigned char* first, unsigned char* last,
                          Pred67e430Fn* pred) {
    if (first == last) {
        return;
    }
    for (unsigned char* cur = first + 0x18; cur != last; cur += 0x18) {
        unsigned char* const next = cur + 0x18;
        if (pred(cur, first)) {
            if (first != cur && cur != next) {
                ::nfs::CodeAt<Rotate67e430Fn>(0x0066f8a0u)(first, cur, next,
                                                           0, 0);
            }
            continue;
        }
        unsigned char* hole = cur - 0x18;
        if (pred(cur, hole)) {
            unsigned char* place;
            do {
                place = hole;
                hole -= 0x18;
            } while (pred(cur, hole));
            if (place != cur && cur != next) {
                ::nfs::CodeAt<Rotate67e430Fn>(0x0066f8a0u)(place, cur, next,
                                                           0, 0);
            }
        }
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0067e430, nfs::stl::InsertionSort_67e430);
NFS_DIAGNOSTIC_CODE(0x0067e430, nfs::stl::InsertionSort_67e430);
