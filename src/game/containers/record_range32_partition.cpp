#include "game/containers/record_range32.h"

namespace nfs::containers {
namespace {
struct __attribute__((may_alias)) PartitionKey32 { float volatile key; };
RawRecord32* RecordAt(std::uintptr_t address) {
    return reinterpret_cast<RawRecord32*>(address);
}
bool Less(std::uintptr_t left, std::uintptr_t right) {
    const float leftKey = reinterpret_cast<PartitionKey32*>(left)->key;
    const float rightKey = reinterpret_cast<PartitionKey32*>(right)->key;
    return leftKey < rightKey;
}

// The equal partition grows between the two scanning ranges.
struct PartitionScan32 {
    std::uintptr_t equalFirst;
    std::uintptr_t equalLast;
    std::uintptr_t scanRight;
    std::uintptr_t scanLeft;

    void ExpandEqual(std::uintptr_t first, std::uintptr_t last) {
        while (first < equalFirst && !Less(equalFirst - 32u, equalFirst) &&
               !Less(equalFirst, equalFirst - 32u)) {
            equalFirst -= 32u;
        }
        while (equalLast < last && !Less(equalLast, equalFirst) &&
               !Less(equalFirst, equalLast)) {
            equalLast += 32u;
        }
        scanRight = equalLast;
        scanLeft = equalFirst;
    }

    void ScanRight(volatile RecordPartition32Arguments& incoming) {
        std::uintptr_t last = incoming.last;
        while (scanRight < last) {
            if (!Less(equalFirst, scanRight)) {
                if (Less(scanRight, equalFirst)) {
                    break;
                }
                const std::uintptr_t destination = equalLast;
                equalLast += 32u;
                RecordRange32::Exchange(RecordAt(destination), RecordAt(scanRight));
            }
            last = incoming.last;
            scanRight += 32u;
        }
    }

    std::uintptr_t ScanLeft(volatile RecordPartition32Arguments& incoming) {
        std::uintptr_t first = incoming.first;
        if (scanLeft > first) {
            std::uintptr_t previous = scanLeft - 32u;
            for (;;) {
                if (!Less(previous, equalFirst)) {
                    if (Less(equalFirst, previous)) {
                        break;
                    }
                    equalFirst -= 32u;
                    RecordRange32::Exchange(RecordAt(equalFirst), RecordAt(previous));
                }
                first = incoming.first;
                scanLeft -= 32u;
                previous -= 32u;
                if (!(first < scanLeft)) {
                    break;
                }
            }
        }
        return first;
    }

    void AdvanceRightEdge() {
        if (equalLast != scanRight) {
            RecordRange32::Exchange(RecordAt(equalFirst), RecordAt(equalLast));
        }
        equalLast += 32u;
        RecordRange32::Exchange(RecordAt(equalFirst), RecordAt(scanRight));
        scanRight += 32u;
        equalFirst += 32u;
    }

    void AdvanceLeftEdge() {
        equalFirst -= 32u;
        if (scanLeft != equalFirst) {
            RecordRange32::Exchange(RecordAt(scanLeft), RecordAt(equalFirst));
        }
        equalLast -= 32u;
        RecordRange32::Exchange(RecordAt(equalFirst), RecordAt(equalLast));
    }
};
}  // namespace

__attribute__((noipa))
RecordPartition32* RecordRange32::PartitionIncoming(
    volatile RecordPartition32Arguments* incoming) {
    std::uintptr_t last = incoming->last;
    std::uintptr_t first = incoming->first;
    const int count = static_cast<int>(last - first) >> 5;
    std::uintptr_t middle = first + (static_cast<unsigned>(count / 2) << 5);
    // These native cursor values survive sampling even if records alias cells.
    asm volatile("" : "+r"(first), "+r"(last), "+r"(middle) : : "memory");
    SamplePivot(RecordAt(first), RecordAt(middle), RecordAt(last - 32u));

    PartitionScan32 scan{middle, middle + 32u, 0, 0};
    scan.ExpandEqual(first, last);
    for (;;) {
        scan.ScanRight(*incoming);
        const std::uintptr_t firstNow = scan.ScanLeft(*incoming);
        const std::uintptr_t lastNow = incoming->last;
        if (scan.scanLeft == firstNow) {
            if (scan.scanRight == lastNow) {
                auto* const result = reinterpret_cast<RecordPartition32*>(incoming->result);
                const std::uintptr_t equalLast = scan.equalLast;
                result->first = scan.equalFirst;
                result->last = equalLast;
                return result;
            }
            scan.AdvanceRightEdge();
        } else {
            scan.scanLeft -= 32u;
            if (scan.scanRight == lastNow) {
                scan.AdvanceLeftEdge();
            } else {
                RecordRange32::Exchange(RecordAt(scan.scanRight), RecordAt(scan.scanLeft));
                scan.scanRight += 32u;
            }
        }
    }
}

RecordPartition32* RecordRange32::Partition(RecordPartition32* result,
    RawRecord32* first, RawRecord32* last) {
    RecordPartition32Arguments incoming{reinterpret_cast<std::uintptr_t>(result),
        reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last)};
    return PartitionIncoming(&incoming);
}
}  // namespace nfs::containers
