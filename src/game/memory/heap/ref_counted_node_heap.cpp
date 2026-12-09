#include "game/memory/heap/ref_counted_node_heap.h"
#include "game/memory/runtime_memory.h"
#include <cstdint>

namespace nfs::memory {
namespace {
using Word = unsigned __attribute__((may_alias));
typedef RefNode* NodeSlot __attribute__((may_alias));
using Address = std::uintptr_t;
Address AddressOf(const volatile void* value) { return reinterpret_cast<Address>(value); }
void* Pointer(Address value) { return reinterpret_cast<void*>(value); }
unsigned ReadWord(Address address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void WriteWord(Address address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
RefNode* ReadSlot(Address address) {
    return *reinterpret_cast<NodeSlot const volatile*>(address);
}
void WriteSlot(Address address, RefNode* value) {
    *reinterpret_cast<NodeSlot volatile*>(address) = value;
}
Address Slot(Address first, int index) {
    return first + static_cast<unsigned>(index) * 4u;
}
int Count(Address first, Address last) {
    return static_cast<std::int32_t>(last - first) >> 2;
}
int Parent(int hole) {
    return static_cast<std::int32_t>(static_cast<unsigned>(hole) - 1u) / 2;
}
int RightChild(int hole) {
    return static_cast<std::int32_t>(static_cast<unsigned>(hole) * 2u + 2u);
}
int LowerHole(Address first, int hole, int count) {
    int child = RightChild(hole);
    while (child < count) {
        const unsigned right = ReadSlot(Slot(first, child))->OrderingKey();
        const unsigned left = ReadSlot(Slot(first, static_cast<std::int32_t>(static_cast<unsigned>(child) - 1u)))->OrderingKey();
        if (right < left) {
            child = static_cast<std::int32_t>(static_cast<unsigned>(child) - 1u);
        }
        // Reload after the comparison, as slot and node storage may alias.
        WriteSlot(Slot(first, hole), ReadSlot(Slot(first, child)));
        hole = child;
        child = RightChild(child);
    }
    if (child == count) {
        WriteSlot(Slot(first, hole), ReadSlot(Slot(first, static_cast<std::int32_t>(static_cast<unsigned>(count) - 1u))));
        hole = static_cast<std::int32_t>(static_cast<unsigned>(count) - 1u);
    }
    return hole;
}
}  // namespace

void RefNode::Retain() {
    const Address address = AddressOf(this);
    WriteWord(address, ReadWord(address) + 1u);
}
void RefNode::Release() {
    const Address address = AddressOf(this);
    const unsigned remaining = ReadWord(address) - 1u;
    WriteWord(address, remaining);
    if (remaining == 0u) runtime::Release(this);
}
unsigned RefNode::OrderingKey() const {
    return 0xff8u - ReadWord(AddressOf(this) + 4u);
}
void RefCountedNodeHeap::Swap(void* first, void* second) {
    RefHeapSwapArguments arguments{first, second};
    SwapIncoming(&arguments);
}
void RefCountedNodeHeap::SwapIncoming(const volatile RefHeapSwapArguments* arguments) {
    const Address first = AddressOf(arguments->first);
    RefNode* const held = ReadSlot(first);
    held->Retain();
    const Address second = AddressOf(arguments->second);
    WriteSlot(first, ReadSlot(second));
    WriteSlot(second, held);
    held->Release();
}
void RefCountedNodeHeap::OrderMedian(void* first, void* middle, void* last) {
    RefHeapMedianArguments arguments{first, middle, last};
    OrderMedianIncoming(&arguments);
}
void RefCountedNodeHeap::OrderMedianIncoming(const volatile RefHeapMedianArguments* arguments) {
    const Address middle = AddressOf(arguments->middle);
    const Address first = AddressOf(arguments->first);
    unsigned firstKey = ReadSlot(first)->OrderingKey();
    unsigned middleKey = ReadSlot(middle)->OrderingKey();
    if (middleKey < firstKey) Swap(Pointer(middle), Pointer(first));
    middleKey = ReadSlot(middle)->OrderingKey();
    const Address last = AddressOf(arguments->last);
    const unsigned lastKey = ReadSlot(last)->OrderingKey();
    if (lastKey < middleKey) Swap(Pointer(last), Pointer(middle));
    firstKey = ReadSlot(first)->OrderingKey();
    middleKey = ReadSlot(middle)->OrderingKey();
    if (middleKey < firstKey) Swap(Pointer(middle), Pointer(first));
}
void RefCountedNodeHeap::Lift(void* first, int hole, int top, RefNode* value) {
    RefHeapLiftArguments arguments{first, hole, top, value};
    LiftIncoming(&arguments);
}
void RefCountedNodeHeap::LiftIncoming(const volatile RefHeapLiftArguments* arguments) {
    int hole = arguments->hole;
    const int top = arguments->top;
    Address first = AddressOf(arguments->first);
    RefNode* value = arguments->value;
    asm volatile("" : "+r"(first), "+r"(value) : : "memory");
    int parent = Parent(hole);
    while (top < hole) {
        const unsigned parentKey = ReadSlot(Slot(first, parent))->OrderingKey();
        const unsigned valueKey = value->OrderingKey();
        if (parentKey >= valueKey) break;
        WriteSlot(Slot(first, hole), ReadSlot(Slot(first, parent)));
        hole = parent;
        parent = Parent(hole);
    }
    WriteSlot(Slot(first, hole), value);
    value->Release();
}
void RefCountedNodeHeap::Restore(void* first, int hole, int count, RefNode* value) {
    RefHeapRestoreArguments arguments{first, hole, count, value};
    RestoreIncoming(&arguments);
}
__attribute__((noipa))
void RefCountedNodeHeap::RestoreIncoming(volatile RefHeapRestoreArguments* arguments) {
    int hole = arguments->hole;
    Address first = AddressOf(arguments->first);
    const int count = arguments->count;
    arguments->hole = hole;
    asm volatile("" : "+r"(first) : : "memory");
    hole = LowerHole(first, hole, count);
    // 0x005D3A9A: value is fetched after the downward publications.
    RefNode* const value = arguments->value;
    value->Retain();
    volatile RefHeapLiftArguments outgoing;
    outgoing.value = value;
    // The original rereads its saved top after retaining the node.
    const int top = arguments->hole;
    // 0x005D3AAC: the original count argument becomes a pointer to the
    // outgoing by-value node cell. Keep that write to the borrowed cell.
    arguments->count = static_cast<int>(AddressOf(&outgoing.value));
    outgoing.first = Pointer(first);
    outgoing.hole = hole;
    outgoing.top = top;
    LiftIncoming(&outgoing);
    value->Release();
}
void RefCountedNodeHeap::ExtractTo(void* first, void* last, void* result, RefNode* value) {
    RefHeapExtractArguments arguments{first, last, result, value};
    ExtractToIncoming(&arguments);
}
__attribute__((noipa))
void RefCountedNodeHeap::ExtractToIncoming(volatile RefHeapExtractArguments* arguments) {
    Address first = AddressOf(arguments->first);
    RefNode* const root = ReadSlot(first);
    const Address result = AddressOf(arguments->result);
    WriteSlot(result, root);
    RefNode* const value = arguments->value;
    value->Retain();
    const Address last = AddressOf(arguments->last);
    asm volatile("" : "+r"(first) : : "memory");
    volatile RefHeapRestoreArguments outgoing;
    outgoing.value = value;
    // 0x005D3B91: first's incoming cell is reused for the outgoing copy.
    arguments->first = Pointer(AddressOf(&outgoing.value));
    outgoing.first = Pointer(first);
    outgoing.hole = 0;
    outgoing.count = Count(first, last);
    RestoreIncoming(&outgoing);
    value->Release();
}
void RefCountedNodeHeap::Build(void* first, void* last) {
    RefHeapRangeArguments arguments{first, last};
    BuildIncoming(&arguments);
}
__attribute__((noipa))
void RefCountedNodeHeap::BuildIncoming(volatile RefHeapRangeArguments* arguments) {
    Address first = AddressOf(arguments->first);
    const int count = Count(first, AddressOf(arguments->last));
    asm volatile("" : "+r"(first) : : "memory");
    int hole = count / 2;
    while (hole > 0) {
        RefNode* const value = ReadSlot(Slot(first, hole - 1));
        // 0x005D50A4 precedes the write to the borrowed last cell.
        const unsigned references = ReadWord(AddressOf(value));
        --hole;
        volatile RefHeapRestoreArguments outgoing;
        // 0x005D50AA: original S+08 holds the outgoing by-value cell.
        arguments->last = Pointer(AddressOf(&outgoing.value));
        outgoing.count = count;
        outgoing.hole = hole;
        WriteWord(AddressOf(value), references + 1u);
        outgoing.first = Pointer(first);
        outgoing.value = value;
        RestoreIncoming(&outgoing);
    }
}
void RefCountedNodeHeap::Pop(void* first, void* last, unsigned unused) {
    RefHeapPopArguments arguments{first, last, unused};
    PopIncoming(&arguments);
}
__attribute__((noipa))
void RefCountedNodeHeap::PopIncoming(volatile RefHeapPopArguments* arguments) {
    Address last = AddressOf(arguments->last);
    Address first = AddressOf(arguments->first);
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    const Address back = last - 4u;
    RefNode* const value = ReadSlot(back);
    value->Retain();
    WriteSlot(back, ReadSlot(first));
    // 0x005D5196 reads the count before the scratch-cell publication;
    // 0x005D51A8 writes the incremented count afterwards.
    const unsigned references = ReadWord(AddressOf(value));
    volatile RefHeapRestoreArguments outgoing;
    arguments->last = Pointer(AddressOf(&outgoing.value));  // 0x005D519D: incoming last cell.
    WriteWord(AddressOf(value), references + 1u);
    outgoing.first = Pointer(first);
    outgoing.hole = 0;
    outgoing.count = Count(first, back);
    outgoing.value = value;
    RestoreIncoming(&outgoing);
    value->Release();
}
void RefCountedNodeHeap::Sort(void* first, void* last) {
    RefHeapRangeArguments arguments{first, last};
    SortIncoming(&arguments);
}
void RefCountedNodeHeap::SortIncoming(const volatile RefHeapRangeArguments* arguments) {
    Address last = AddressOf(arguments->last);
    Address first = AddressOf(arguments->first);
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    while (Count(first, last) > 1) {
        Pop(Pointer(first), Pointer(last), 0u);
        last -= 4u;
    }
}
}  // namespace nfs::memory
