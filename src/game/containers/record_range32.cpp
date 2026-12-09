#include "game/containers/record_range32.h"

namespace nfs::containers {
namespace {
struct __attribute__((may_alias)) RecordKey32 { float volatile key; };
RawRecord32* Record(std::uintptr_t address) {
    return reinterpret_cast<RawRecord32*>(address);
}
float Key(RawRecord32* record) {
    return reinterpret_cast<RecordKey32*>(record)->key;
}
void Copy(RawRecord32* destination, const RawRecord32* source) {
    destination->words[0] = source->words[0];
    destination->words[1] = source->words[1];
    destination->words[2] = source->words[2];
    destination->words[3] = source->words[3];
    destination->words[4] = source->words[4];
    destination->words[5] = source->words[5];
    destination->words[6] = source->words[6];
    destination->words[7] = source->words[7];
}
int RecordCount(std::uintptr_t end, std::uintptr_t first) {
    return static_cast<int>(end - first) >> 5;
}
}  // namespace

__attribute__((noipa))
void RecordRange32::OrderThreeIncoming(volatile RecordRange32Arguments* arguments) {
    RawRecord32* const second = Record(arguments->middle);
    const float secondKey = Key(second);
    RawRecord32* const first = Record(arguments->first);
    const float firstKey = Key(first);
    if (secondKey < firstKey) {
        RecordRange32::Exchange(second, first);
    }
    RawRecord32* const third = Record(arguments->last);
    const float thirdKey = Key(third);
    const float middleKey = Key(second);
    if (thirdKey < middleKey) {
        RecordRange32::Exchange(third, second);
    }
    const float reorderedMiddleKey = Key(second);
    const float reorderedFirstKey = Key(first);
    if (reorderedMiddleKey < reorderedFirstKey) {
        RecordRange32::Exchange(second, first);
    }
}

void RecordRange32::OrderThree(RawRecord32* first, RawRecord32* second,
                                RawRecord32* third) {
    RecordRange32Arguments arguments{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(second), reinterpret_cast<std::uintptr_t>(third)};
    OrderThreeIncoming(&arguments);
}

__attribute__((noipa))
void RecordRange32::RotateIncoming(volatile RecordRange32Arguments* arguments) {
    const std::uintptr_t middle = arguments->middle;
    const std::uintptr_t last = arguments->last;
    const std::uintptr_t first = arguments->first;
    const int shift = RecordCount(middle, first);
    const int length = RecordCount(last, first);
    int cycles = length;
    for (int factor = shift; factor != 0;) {
        const int rest = cycles % factor;
        cycles = factor;
        factor = rest;
    }
    if (cycles >= length || cycles <= 0) {
        return;
    }
    const std::uintptr_t initialStride = static_cast<unsigned>(shift) << 5;
    arguments->middle = initialStride;
    std::uintptr_t hole = first + (static_cast<unsigned>(cycles) << 5);
    std::uintptr_t stride = initialStride;
    for (;;) {
        RawRecord32 held;
        Copy(&held, Record(hole));
        std::uintptr_t next = hole + stride;
        if (next == arguments->last) {
            next = arguments->first;
        }
        std::uintptr_t place = hole;
        while (next != hole) {
            const int behind = RecordCount(arguments->last, next);
            Copy(Record(place), Record(next));
            place = next;
            if (shift < behind) {
                next += arguments->middle;
            } else {
                const std::uintptr_t firstNow = arguments->first;
                const unsigned wrapped = static_cast<unsigned>(behind) * 0x07ffffffu
                                       + static_cast<unsigned>(shift);
                next = firstNow + (wrapped << 5);
            }
        }
        hole -= 32u;
        --cycles;
        Copy(Record(place), &held);
        if (cycles == 0) {
            return;
        }
        stride = arguments->middle;
    }
}

void RecordRange32::Rotate(RawRecord32* first, RawRecord32* middle, RawRecord32* last) {
    RecordRange32Arguments arguments{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(middle), reinterpret_cast<std::uintptr_t>(last)};
    RotateIncoming(&arguments);
}
}  // namespace nfs::containers
