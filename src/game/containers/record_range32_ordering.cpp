#include "game/containers/record_range32.h"

namespace nfs::containers {
namespace {
RawRecord32* Records(std::uintptr_t address) {
    return reinterpret_cast<RawRecord32*>(address);
}
int Count(std::uintptr_t first, std::uintptr_t last) {
    return static_cast<int>(last - first) >> 5;
}
int AlignedDistance(std::uintptr_t first, std::uintptr_t last) {
    return static_cast<int>((last - first) & ~31u);
}
void FinishSmallRange(std::uintptr_t first, std::uintptr_t last, int count) {
    if (count > 1) {
        RecordRange32::InsertionSort(Records(first), Records(last));
    }
}
}  // namespace

__attribute__((noipa))
void RecordRange32::SortIncoming(volatile RecordSort32Arguments* incoming) {
    std::uintptr_t first = incoming->first;
    std::uintptr_t last = incoming->last;
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    int count = Count(first, last);
    if (count <= 32) {
        FinishSmallRange(first, last, count);
        return;
    }
    // The original does not read the budget cell for a small range.
    int ideal = incoming->ideal;
    do {
        if (ideal <= 0) {
            if (AlignedDistance(first, last) > 32) {
                MakeHeap(Records(first), Records(last));
            }
            SortHeap(Records(first), Records(last));
            return;
        }

        RecordPartition32 split;
        Partition(&split, Records(first), Records(last));
        const std::uintptr_t rightFirst = split.last;
        const int half = ideal / 2;
        ideal = half + half / 2;
        const std::uintptr_t leftLast = split.first;
        if (AlignedDistance(first, leftLast) <
            AlignedDistance(rightFirst, last)) {
            Sort(Records(first), Records(leftLast), ideal);
            first = rightFirst;
        } else {
            Sort(Records(rightFirst), Records(last), ideal);
            last = split.first;
        }
        count = Count(first, last);
    } while (count > 32);
    FinishSmallRange(first, last, count);
}

void RecordRange32::Sort(RawRecord32* first, RawRecord32* last, int ideal) {
    RecordSort32Arguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming);
}
}  // namespace nfs::containers
