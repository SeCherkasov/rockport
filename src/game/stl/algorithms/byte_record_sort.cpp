#include "game/stl/algorithms/byte_record_sort.h"
#include "game/stl/algorithms/byte_record_operations.h"
#include <bit>
#include <cstdint>


namespace nfs::stl {
namespace {
std::uintptr_t Address(const void* value) { return reinterpret_cast<std::uintptr_t>(value); }
unsigned char* Bytes(std::uintptr_t value) { return reinterpret_cast<unsigned char*>(value); }
struct RecordRange {
    std::uintptr_t first;
    std::uintptr_t last;
    bool HasPair() const { return first < last; }
};
struct Partition {
    RecordRange left;
    RecordRange right;
};

class SortExecution {
public:
    explicit SortExecution(const volatile RecordSortArguments& arguments) : arguments_(arguments) {}
    void Run() {
        RecordRange range;
        range.first = Address(arguments_.base);
        const unsigned count = arguments_.count;
        const unsigned width = arguments_.width;
        range.last = Address(arguments_.base) + (count - 1u) * width;
        for (;;) {
            const unsigned size = (range.last - range.first) / arguments_.width + 1u;
            if (size <= kShortRun) {
                // The comparator cell is read before the width cell in 7C52AD.
                RecordComparison* const comparison = arguments_.comparison;
                const unsigned stride = arguments_.width;
                ByteRecordOperations::SortShortRun(Bytes(range.first), Bytes(range.last), stride, comparison);
            } else {
                const std::uintptr_t pivot = SelectPivot(range, size);
                const Partition halves = Split(range, pivot);
                // Native compares signed, wrapped byte differences. Retain that
                // decision even if callbacks have changed width while sorting.
                const int leftBytes = std::bit_cast<int>(static_cast<unsigned>(halves.left.last - halves.left.first));
                const int rightBytes = std::bit_cast<int>(static_cast<unsigned>(halves.right.last - halves.right.first));
                const bool leftLarger = leftBytes >= rightBytes;
                const RecordRange deferred = leftLarger ? halves.left : halves.right;
                const RecordRange next = leftLarger ? halves.right : halves.left;
                if (deferred.HasPair()) pending_[pendingCount_++] = deferred;
                if (next.HasPair()) { range = next; continue; }
            }
            if (pendingCount_ == 0) return;
            range = pending_[--pendingCount_];
        }
    }
private:
    // Thirty pending runs bound the original smaller-half traversal on 32-bit
    // records. No recursion, allocation, or extra comparator calls are added.
    static constexpr unsigned kPendingRuns = 30;
    static constexpr unsigned kShortRun = 8;
    const volatile RecordSortArguments& arguments_;
    RecordRange pending_[kPendingRuns];
    unsigned pendingCount_ = 0;

    int Compare(std::uintptr_t left, std::uintptr_t right) const {
        RecordComparison* const comparison = arguments_.comparison;
        return comparison(Bytes(left), Bytes(right));
    }
    void Swap(std::uintptr_t left, std::uintptr_t right) const {
        const unsigned width = arguments_.width;
        ByteRecordOperations::Swap(Bytes(left), Bytes(right), width);
    }
    std::uintptr_t SelectPivot(RecordRange range, unsigned size) const {
        const std::uintptr_t middle = range.first + (size >> 1) * arguments_.width;
        if (Compare(range.first, middle) > 0) Swap(range.first, middle);
        if (Compare(range.first, range.last) > 0) Swap(range.first, range.last);
        if (Compare(middle, range.last) > 0) Swap(middle, range.last);
        return middle;
    }
    Partition Split(RecordRange range, std::uintptr_t pivot) const {
        std::uintptr_t lower = range.first;
        std::uintptr_t upper = range.last;
        for (;;) {
            if (pivot > lower) {
                do { lower += arguments_.width; }
                while (lower < pivot && Compare(lower, pivot) <= 0);
            }
            if (pivot <= lower) {
                do { lower += arguments_.width; }
                while (lower <= range.last && Compare(lower, pivot) <= 0);
            }
            do { upper -= arguments_.width; }
            while (upper > pivot && Compare(upper, pivot) > 0);
            if (upper < lower) break;
            Swap(lower, upper);
            if (pivot == upper) pivot = lower;
        }
        // Remove the equal-pivot run before deciding which half to defer.
        upper += arguments_.width;
        if (pivot < upper) {
            do { upper -= arguments_.width; }
            while (upper > pivot && Compare(upper, pivot) == 0);
        }
        if (pivot >= upper) {
            do { upper -= arguments_.width; }
            while (upper > range.first && Compare(upper, pivot) == 0);
        }
        return {{range.first, upper}, {lower, range.last}};
    }
};
}

void ByteRecordSort::Sort(void* base, unsigned count, unsigned width, RecordComparison* comparison) {
    RecordSortArguments arguments{base, count, width, comparison};
    SortBorrowed(&arguments);
}
void ByteRecordSort::SortBorrowed(const volatile RecordSortArguments* arguments) {
    if (arguments->count < 2u) return;
    if (arguments->width == 0) return;
    RunBorrowed(arguments);
}
void ByteRecordSort::RunBorrowed(const volatile RecordSortArguments* arguments) {
    SortExecution(*arguments).Run();
}
}
