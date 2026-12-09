#include "game/math/geometry/convex_hull_sweep.h"

#include "game/math/calculation.h"
#if defined(__i386__)
#include "game/stl/algorithms/byte_record_sort.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#endif

// 0x007385E0 -- the hull pass over an array of pointers to two-word points.
//
// The array is sorted first by the comparator the caller hands over -- the
// four pushes at 0x007385F0 are `qsort(points, count, 4, compare)` at
// 0x007C5250 -- and then walked once, keeping a stack of accepted points in
// the front of the same array. The test at every step is the sign of the plain
// two-dimensional cross product
//
//     (b.y - a.y) * (c.x - a.x) - (c.y - a.y) * (b.x - a.x)
//
// against the zero at 0x00890968, and what the body does with the answer is
// pop the stack while the product is not positive. `test ah,0x41` with `jp`
// past the pop is `!(x <= y)`, so an unordered product stops the peeling along
// with a positive one.
//
// MSVC unrolled the peel four deep: while the stack top is at least four, the
// four `(top-k, top-k-1)` pairs are tried in one straight run and the arm that
// stops names how far back to go (`dec esi`, `sub esi,2`, `sub esi,3`), while
// falling off the end takes four off and walks the cursor back sixteen bytes.
// The remainder is the one-at-a-time loop at 0x007386ED, and both spellings
// compute exactly the same product -- iterations B and D only swap the two
// factors of the second term, which a multiply does not notice.
//
// What is committed is a swap rather than a store: `mov ecx,[edi+ebp*4]; mov
// eax,[edi+esi*4+4]; inc esi; mov [edi+esi*4],ecx; mov [edi+ebp*4],eax`. The
// answer is the index of the last accepted point, left in esi and moved to eax
// at 0x00738752.

namespace nfs::math {
namespace {

// Both callers store native point pointers, with different pointed-to types.
typedef const float* HullPointSlot __attribute__((may_alias));

#if !defined(__i386__)
// Preserve the original sort's equal-key permutation and comparator order.
// A library qsort can choose a different point from an equal-key run.
class HullPointerSort {
    struct Range { int first, last; bool HasPair() const { return first < last; } };
    struct Partition { Range left, right; };
    HullPointSlot* points_;
    HullPointComparison* compare_;
    int Compare(int left, int right) const { return compare_(points_ + left, points_ + right); }
    void Swap(int left, int right) const {
        const float* value = points_[left]; points_[left] = points_[right]; points_[right] = value;
    }
    void ShortRun(Range range) const {
        while (range.HasPair()) {
            int largest = range.first;
            for (int current = range.first + 1; current <= range.last; ++current)
                if (Compare(current, largest) > 0) largest = current;
            Swap(largest, range.last--);
        }
    }
    int Pivot(Range range, int size) const {
        const int middle = range.first + (size >> 1);
        if (Compare(range.first, middle) > 0) Swap(range.first, middle);
        if (Compare(range.first, range.last) > 0) Swap(range.first, range.last);
        if (Compare(middle, range.last) > 0) Swap(middle, range.last);
        return middle;
    }
    Partition Split(Range range, int pivot) const {
        int lower = range.first, upper = range.last;
        for (;;) {
            if (pivot > lower) {
                do { ++lower; } while (lower < pivot && Compare(lower, pivot) <= 0);
            }
            if (pivot <= lower) {
                do { ++lower; } while (lower <= range.last && Compare(lower, pivot) <= 0);
            }
            do { --upper; } while (upper > pivot && Compare(upper, pivot) > 0);
            if (upper < lower) break;
            Swap(lower, upper);
            if (pivot == upper) pivot = lower;
        }
        ++upper;
        if (pivot < upper) {
            do { --upper; } while (upper > pivot && Compare(upper, pivot) == 0);
        }
        if (pivot >= upper) {
            do { --upper; } while (upper > range.first && Compare(upper, pivot) == 0);
        }
        return {{range.first, upper}, {lower, range.last}};
    }
public:
    HullPointerSort(HullPointSlot* points, HullPointComparison* compare) : points_(points), compare_(compare) {}
    void Run(int count) const {
        if (count < 2) return;
        Range pending[30];
        unsigned pendingCount = 0;
        Range range{0, count - 1};
        for (;;) {
            const int size = range.last - range.first + 1;
            if (size <= 8) ShortRun(range);
            else {
                const Partition halves = Split(range, Pivot(range, size));
                const bool leftLarger = halves.left.last - halves.left.first >= halves.right.last - halves.right.first;
                const Range deferred = leftLarger ? halves.left : halves.right;
                const Range next = leftLarger ? halves.right : halves.left;
                if (deferred.HasPair()) pending[pendingCount++] = deferred;
                if (next.HasPair()) { range = next; continue; }
            }
            if (pendingCount == 0) return;
            range = pending[--pendingCount];
        }
    }
};
#endif

template<class Real> inline Real Wide(float value) { return value; }


// The product is built and compared eighty bits wide: nothing between the
// `fsub` pairs and the `fcomp` at 0x00738640 goes to memory.
template<class Real> inline Real CrossSign(const float* anchor, const float* previous,
                             const float* probe) {
    return (Wide<Real>(previous[1]) - anchor[1]) * (Wide<Real>(probe[0]) - anchor[0]) -
           (Wide<Real>(probe[1]) - anchor[1]) * (Wide<Real>(previous[0]) - anchor[0]);
}

// How far the stack is walked back before the probe is accepted. The two loops
// are the two the original has, and the bound of each is the one it tests:
// four for the unrolled run, one for the tail.
template<class Real> inline int PeelBack(const HullPointSlot* points, int top, const float* probe) {
    while (top >= 4) {
        if (!(CrossSign<Real>(points[top], points[top - 1], probe) <=
              0.0f)) {
            return top;
        }
        if (!(CrossSign<Real>(points[top - 1], points[top - 2], probe) <=
              0.0f)) {
            return top - 1;
        }
        if (!(CrossSign<Real>(points[top - 2], points[top - 3], probe) <=
              0.0f)) {
            return top - 2;
        }
        if (!(CrossSign<Real>(points[top - 3], points[top - 4], probe) <=
              0.0f)) {
            return top - 3;
        }
        top -= 4;
    }
    while (top >= 1) {
        if (!(CrossSign<Real>(points[top], points[top - 1], probe) <=
              0.0f)) {
            return top;
        }
        --top;
    }
    return top;
}

}  // namespace

// 0x007385E0, 376 bytes. cdecl, bare `ret`; three stack arguments, read as
// [esp+0x14], [esp+0xc] and [esp+0xc] across the four pushes of the prologue.
int SweepConvexHull2D(void* pointSlots, int count, HullPointComparison* compare) {
    auto* const points = static_cast<HullPointSlot*>(pointSlots);
#if defined(__i386__)
    ::nfs::stl::ByteRecordSort::Sort(pointSlots, static_cast<unsigned>(count), sizeof(HullPointSlot), compare);
#else
    HullPointerSort(points, compare).Run(count);
#endif

    return WithPrecision([&]<class Real>() -> int {
    int top = 1;
    if (count <= 2) {
        return top;
    }

    for (int index = 2; index < count; ++index) {
        const float* const probe = points[index];
        top = PeelBack<Real>(points, top, probe);

        const float* const carried = points[top + 1];
        ++top;
        points[top] = probe;
        points[index] = carried;
    }
    return top;
    });
}

}  // namespace nfs::math

#if defined(__i386__)
NFS_BIND_CODE(0x007385e0, nfs::math::SweepConvexHull2D);
NFS_DIAGNOSTIC_CODE(0x007385e0, nfs::math::SweepConvexHull2D);

#endif
