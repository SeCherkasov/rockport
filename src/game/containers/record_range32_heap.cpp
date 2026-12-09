#include "game/containers/record_range32.h"

namespace nfs::containers {
namespace {
struct __attribute__((may_alias)) HeapKey32 { float volatile key; };
RawRecord32* RecordAt(std::uintptr_t address) {
    return reinterpret_cast<RawRecord32*>(address);
}
std::uintptr_t Slot(std::uintptr_t first, int index) {
    return first + (static_cast<unsigned>(index) << 5);
}
int Parent(int hole) {
    return static_cast<int>(static_cast<unsigned>(hole) - 1u) / 2;
}
int RightChild(int hole) {
    return static_cast<int>(static_cast<unsigned>(hole) * 2u + 2u);
}
void CopyRecord(RawRecord32* destination, const RawRecord32* source) {
    for (unsigned word = 0; word != 8; ++word) {
        destination->words[word] = source->words[word];
    }
}
bool Less(std::uintptr_t left, std::uintptr_t right) {
    const float leftKey = reinterpret_cast<HeapKey32*>(left)->key;
    const float rightKey = reinterpret_cast<HeapKey32*>(right)->key;
    return leftKey < rightKey;
}
void PrepareValue(RecordHeap32Arguments& incoming, RawRecord32* first,
                  int hole, int limit, const RawRecord32& value) {
    CopyRecord(&incoming.value, &value);
    incoming.first = reinterpret_cast<std::uintptr_t>(first);
    incoming.hole = hole;
    incoming.limit = limit;
}
}  // namespace

__attribute__((noipa))
void RecordRange32::SiftUpIncoming(volatile RecordHeap32Arguments* incoming) {
    const std::uintptr_t first = incoming->first;
    const int top = incoming->limit;
    int hole = incoming->hole;
    int parent = Parent(hole);
    while (top < hole) {
        if (!Less(Slot(first, parent), reinterpret_cast<std::uintptr_t>(&incoming->value))) {
            break;
        }
        CopyRecord(RecordAt(Slot(first, hole)), RecordAt(Slot(first, parent)));
        hole = parent;
        parent = Parent(hole);
    }
    CopyRecord(RecordAt(Slot(first, hole)),
        const_cast<const RawRecord32*>(&incoming->value));
}

__attribute__((noipa))
void RecordRange32::AdjustHeapIncoming(volatile RecordHeap32Arguments* incoming) {
    int limit = incoming->limit;
    const std::uintptr_t first = incoming->first;
    int hole = incoming->hole;
    int child = RightChild(hole);
    incoming->hole = hole;
    while (child < limit) {
        if (Less(Slot(first, child), Slot(first,
            static_cast<int>(static_cast<unsigned>(child) - 1u)))) {
            child = static_cast<int>(static_cast<unsigned>(child) - 1u);
        }
        // The native comparison with the next child uses this pre-copy limit.
        limit = incoming->limit;
        CopyRecord(RecordAt(Slot(first, hole)), RecordAt(Slot(first, child)));
        hole = child;
        child = RightChild(child);
    }
    if (child == limit) {
        const int left = static_cast<int>(static_cast<unsigned>(limit) - 1u);
        // Equality reloads the formal limit before copying the left child.
        const int limitNow = incoming->limit;
        CopyRecord(RecordAt(Slot(first, hole)), RecordAt(Slot(first, left)));
        hole = static_cast<int>(static_cast<unsigned>(limitNow) - 1u);
    }
    RecordHeap32Arguments restore;
    CopyRecord(&restore.value, const_cast<const RawRecord32*>(&incoming->value));
    restore.limit = incoming->hole;
    restore.hole = hole;
    restore.first = first;
    SiftUpIncoming(&restore);
}

__attribute__((noipa))
void RecordRange32::MakeHeapIncoming(volatile RecordHeapRange32Arguments* incoming) {
    const std::uintptr_t last = incoming->last;
    const std::uintptr_t first = incoming->first;
    const int count = static_cast<int>(last - first) >> 5;
    incoming->last = static_cast<unsigned>(count);
    int hole = count / 2;
    if (hole <= 0) {
        return;
    }
    std::uintptr_t source = Slot(first, hole);
    do {
        const int limit = static_cast<int>(incoming->last);
        source -= 32u;
        --hole;
        RecordHeap32Arguments adjust;
        CopyRecord(&adjust.value, RecordAt(source));
        adjust.first = incoming->first;
        adjust.hole = hole;
        adjust.limit = limit;
        AdjustHeapIncoming(&adjust);
    } while (hole > 0);
}

void RecordRange32::SiftUp(RawRecord32* first, int hole, int top,
                           const RawRecord32& value) {
    RecordHeap32Arguments incoming;
    PrepareValue(incoming, first, hole, top, value);
    SiftUpIncoming(&incoming);
}
void RecordRange32::AdjustHeap(RawRecord32* first, int hole, int limit,
                               const RawRecord32& value) {
    RecordHeap32Arguments incoming;
    PrepareValue(incoming, first, hole, limit, value);
    AdjustHeapIncoming(&incoming);
}
void RecordRange32::MakeHeap(RawRecord32* first, RawRecord32* last) {
    RecordHeapRange32Arguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last)};
    MakeHeapIncoming(&incoming);
}

__attribute__((noipa))
void RecordRange32::PopHeap(RawRecord32* firstRecord, RawRecord32* lastRecord) {
    std::uintptr_t last = reinterpret_cast<std::uintptr_t>(lastRecord);
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(firstRecord);
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    const std::uintptr_t back = last - 32u;
    RecordHeap32Arguments adjust;
    CopyRecord(&adjust.value, RecordAt(back));
    CopyRecord(RecordAt(back), RecordAt(first));
    adjust.first = first;
    adjust.hole = 0;
    adjust.limit = static_cast<int>(back - first) >> 5;
    AdjustHeapIncoming(&adjust);
}

__attribute__((noipa))
void RecordRange32::SortHeap(RawRecord32* firstRecord, RawRecord32* lastRecord) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(firstRecord);
    unsigned bytes = reinterpret_cast<std::uintptr_t>(lastRecord) - first;
    asm volatile("" : "+r"(first), "+r"(bytes) : : "memory");
    while ((static_cast<int>(bytes) >> 5) > 1) {
        const std::uintptr_t back = first + bytes - 32u;
        RecordHeap32Arguments adjust;
        CopyRecord(&adjust.value, RecordAt(back));
        CopyRecord(RecordAt(back), RecordAt(first));
        adjust.first = first;
        adjust.hole = 0;
        adjust.limit = static_cast<int>(bytes - 32u) >> 5;
        AdjustHeapIncoming(&adjust);
        bytes -= 32u;
    }
}
}  // namespace nfs::containers
