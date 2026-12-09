#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// SortWithPredicate, zPhysics.obj.

// std::sort's introsort loop again, this time the overload that carries a
// comparator. stl/sort.cpp holds twelve instantiations of the three-argument
// form; 0x00681020 is a fourth argument wider and its element is twenty-four
// bytes, so it shares nothing with them but the shape:
//
//     while (_Last - _First > 32 && _Ideal > 0) {
//         _Pair _Mid = _Unguarded_partition(_First, _Last, _Pred);
//         _Ideal /= 2, _Ideal += _Ideal / 2;
//         if (_Mid.first - _First < _Last - _Mid.second)
//             _Sort(_First, _Mid.first, _Ideal, _Pred), _First = _Mid.second;
//         else
//             _Sort(_Mid.second, _Last, _Ideal, _Pred), _Last = _Mid.first;
//     }
//     if (_Ideal <= 0 && _Last - _First > 32) {
//         make_heap(_First, _Last, _Pred); sort_heap(_First, _Last, _Pred);
//     } else if (_Last - _First > 1) _Insertion_sort(_First, _Last, _Pred);
//
// The element size is read off the three identical `imul 0x2AAAAAAB; sar 2`
// sequences that turn a byte distance into a count: 0x2AAAAAAB over 2^32 is a
// sixth, and the shift another quarter, so the divisor is twenty-four. Unlike
// the twelve in stl/sort.cpp this one divides rather than shifts, so there is
// no mask to write out.
//
// One branch is not reproduced, and it is the same one stl/sort.cpp leaves
// out: on the way into the heap sort the original tests the count against 32 a
// second time (0x0068111C) and that test cannot fire, because the only way in
// is through a test that has just found the count larger.

namespace nfs::stl {
namespace {

// What _Unguarded_partition answers: the two ends of the run equal to the
// pivot, handed back through a hidden first argument.
struct PredPivot {
    unsigned char* first;   // +0x00
    unsigned char* second;  // +0x04
};

// 0x0067DE60 -- cdecl of four, bare `ret`.
using PartitionFn = void(PredPivot* result, unsigned char* first,
                         unsigned char* last, void* pred);
// 0x0067E430 and 0x006805C0 -- cdecl of three, bare `ret`.
using RangeFn = void(unsigned char* first, unsigned char* last, void* pred);
// 0x0067B110 -- cdecl of five; the last two are pushed as zero at the one
// call site there is.
using HeapFn = void(unsigned char* first, unsigned char* last, void* pred,
                    int, int);

constexpr int kElement = 24;

int Count(const unsigned char* first, const unsigned char* last) {
    return static_cast<int>(last - first) / kElement;
}

}  // namespace

// 0x00681020, 325 bytes. cdecl, bare `ret`, four arguments.
void SortWithPredicate_681020(unsigned char* first, unsigned char* last,
                              int ideal, void* pred) {
    int count = Count(first, last);
    while (count > 32) {
        if (ideal <= 0) {
            if (Count(first, last) > 1) {
                ::nfs::CodeAt<HeapFn>(0x0067b110u)(first, last, pred, 0, 0);
            }
            ::nfs::CodeAt<RangeFn>(0x006805c0u)(first, last, pred);
            return;
        }

        PredPivot pivot;
        ::nfs::CodeAt<PartitionFn>(0x0067de60u)(&pivot, first, last, pred);

        // _Ideal / 2 + _Ideal / 4, computed the way the original computes it:
        // the halving first, and the quarter as a half of that.
        const int half = ideal / 2;
        ideal = half + half / 2;

        if (Count(first, pivot.first) < Count(pivot.second, last)) {
            SortWithPredicate_681020(first, pivot.first, ideal, pred);
            first = pivot.second;
        } else {
            SortWithPredicate_681020(pivot.second, last, ideal, pred);
            last = pivot.first;
        }
        count = Count(first, last);
    }

    if (count > 1) {
        ::nfs::CodeAt<RangeFn>(0x0067e430u)(first, last, pred);
    }
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00681020, nfs::stl::SortWithPredicate_681020);
NFS_DIAGNOSTIC_CODE(0x00681020, nfs::stl::SortWithPredicate_681020);
