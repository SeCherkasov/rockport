#include "game/containers/record_range32.h"

namespace nfs::containers {
namespace {
struct __attribute__((may_alias)) SortKey32 { float volatile key; };
RawRecord32* At(std::uintptr_t address) {
    return reinterpret_cast<RawRecord32*>(address);
}
float Key(std::uintptr_t address) {
    return reinterpret_cast<SortKey32*>(address)->key;
}
std::uintptr_t InsertionPosition(std::uintptr_t first, std::uintptr_t next) {
    const float nextKey = Key(next);
    const float firstKey = Key(first);
    if (nextKey < firstKey) {
        return first;
    }
    std::uintptr_t place = next;
    std::uintptr_t previous = next;
    for (;;) {
        const float movingKey = Key(next);
        previous -= 32u;
        const float previousKey = Key(previous);
        if (!(movingKey < previousKey)) {
            return place;
        }
        place = previous;
    }
}
}  // namespace

__attribute__((noipa))
void RecordRange32::SamplePivotIncoming(volatile RecordRange32Arguments* arguments) {
    const std::uintptr_t first = arguments->first;
    const std::uintptr_t end = arguments->last;
    const int count = static_cast<int>(end - first) >> 5;
    if (count <= 40) {
        const std::uintptr_t middle = arguments->middle;
        OrderThree(At(first), At(middle), At(end));
        return;
    }
    const unsigned eighth = static_cast<unsigned>((count + 1) / 8);
    const std::uintptr_t step = eighth << 5;
    const std::uintptr_t twoSteps = eighth << 6;
    const std::uintptr_t firstSample = first + step;
    arguments->first = firstSample;
    OrderThree(At(first), At(firstSample), At(first + twoSteps));

    const std::uintptr_t middle = arguments->middle;
    OrderThree(At(middle - step), At(middle), At(middle + step));

    const std::uintptr_t lastNow = arguments->last;
    const std::uintptr_t endSample = end - step;
    OrderThree(At(lastNow - twoSteps), At(endSample), At(lastNow));

    const std::uintptr_t firstNow = arguments->first;
    OrderThree(At(firstNow), At(middle), At(endSample));
}

void RecordRange32::SamplePivot(RawRecord32* first, RawRecord32* middle,
                                RawRecord32* last) {
    RecordRange32Arguments arguments{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(middle), reinterpret_cast<std::uintptr_t>(last)};
    SamplePivotIncoming(&arguments);
}

__attribute__((noipa))
void RecordRange32::InsertionSort(RawRecord32* firstRecord, RawRecord32* lastRecord) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(firstRecord);
    std::uintptr_t last = reinterpret_cast<std::uintptr_t>(lastRecord);
    // Native EDI/EBX retain these values across every record rotation.
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    if (first == last) {
        return;
    }
    for (std::uintptr_t next = first + 32u; next != last; next += 32u) {
        const std::uintptr_t hole = InsertionPosition(first, next);
        if (hole != next) {
            Rotate(At(hole), At(next), At(next + 32u));
        }
    }
}
}  // namespace nfs::containers
