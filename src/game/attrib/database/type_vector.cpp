#include "game/attrib/database/database.h"

#include "game/containers/word_range.h"
#include "game/memory/byte_memory.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/legacy/xlen.h"
#include "platform/runtime_cleanup.h"

namespace nfs::attrib {
namespace {

constexpr unsigned kMaxCount = 0x3fffffffu;

unsigned BytesOf(unsigned count) {
    return count * 4u;
}

// The native ranges use a wrapped address subtraction followed by SAR 2.
unsigned Distance(ValueType** first, ValueType** last) {
    const unsigned bytes = reinterpret_cast<unsigned>(last) -
                           reinterpret_cast<unsigned>(first);
    return (bytes >> 2) | ((bytes & 0x80000000u) != 0 ? 0xc0000000u : 0u);
}

ValueType** Offset(ValueType** first, unsigned count) {
    return reinterpret_cast<ValueType**>(reinterpret_cast<unsigned>(first) + BytesOf(count));
}

unsigned SizeOf(const Vector* vector) {
    return vector->first != nullptr ? Distance(vector->first, vector->last) : 0u;
}

unsigned CapacityOf(const Vector* vector) {
    return vector->first != nullptr ? Distance(vector->first, vector->end) : 0u;
}

[[noreturn]] void TooLong() {
    stl::ThrowVectorTooLong();
    __builtin_unreachable();
}

struct BufferCopy {
    Vector* vector;
    ValueType** sourceFirst;
    ValueType** sourceLast;
    ValueType** where;
    ValueType** block;
    ValueType* value;
    unsigned count;
    unsigned bytes;
    ValueType** volatile oldFirst;
    volatile bool armed;
};

void ReleaseFailedCopy(void* payload) {
    auto& copy = *static_cast<BufferCopy*>(payload);
    if (copy.armed && copy.block != nullptr) {
        copy.armed = false;
        memory::FastMem::Global().Free(copy.block, copy.bytes, memory::kStlTag);
    }
}

void CopyReservedBuffer(void* payload) {
    auto& copy = *static_cast<BufferCopy*>(payload);
    containers::CopyWords(reinterpret_cast<unsigned*>(copy.sourceFirst),
                          reinterpret_cast<unsigned*>(copy.sourceLast),
                          reinterpret_cast<unsigned*>(copy.block));
    copy.oldFirst = copy.vector->first;
    // 45b394 reads first before state -1; size and old-buffer free follow it.
    copy.armed = false;
}

void CopyInsertedBuffer(void* payload) {
    auto& copy = *static_cast<BufferCopy*>(payload);
    ValueType** const headEnd =
        Vector::CopyBlockRange(copy.sourceFirst, copy.where, copy.block);
    ValueType** fill = headEnd;
    for (unsigned left = copy.count; left != 0; --left) {
        *fill = copy.value;
        fill = Offset(fill, 1);
    }
    Vector::CopyBlockRange(copy.where, copy.vector->last, Offset(headEnd, copy.count));
    copy.oldFirst = copy.vector->first;
    // 45b6fb reads first before disarming the allocation catch at 45b703.
    copy.armed = false;
}

}  // namespace

bool Vector::Buy(unsigned count) {
    first = nullptr;
    last = nullptr;
    end = nullptr;
    if (count == 0) {
        return false;
    }
    if (count > kMaxCount) {
        TooLong();
    }
    auto* const block = static_cast<ValueType**>(
        memory::FastMem::Global().Allocate(BytesOf(count), memory::kStlTag));
    end = Offset(block, count);
    first = block;
    last = block;
    return true;
}

void Vector::Reserve(unsigned count) {
    if (count > kMaxCount) {
        TooLong();
    }
    if (CapacityOf(this) >= count) {
        return;
    }

    const unsigned bytes = BytesOf(count);
    auto* const block = static_cast<ValueType**>(
        memory::FastMem::Global().Allocate(bytes, memory::kStlTag));
    BufferCopy copy{this, first, last, nullptr, block, nullptr, 0, bytes, nullptr, true};
    // Original catch-all 45b3f1 frees this block and rethrows; the common
    // native unwind continues the same exception after running the cleanup.
    platform::RunWithRuntimeCleanup(CopyReservedBuffer, ReleaseFailedCopy, &copy);

    ValueType** const oldFirst = copy.oldFirst;
    const unsigned size = oldFirst != nullptr ? Distance(oldFirst, last) : 0u;
    if (oldFirst != nullptr) {
        memory::FastMem::Global().Free(oldFirst, BytesOf(Distance(oldFirst, end)),
                                       memory::kStlTag);
    }
    first = block;
    end = Offset(block, count);
    last = Offset(block, size);
}

ValueType** Vector::CopyBlockRange(ValueType** sourceFirst, ValueType** sourceLast,
                                    ValueType** destination) {
    const unsigned bytes = BytesOf(Distance(sourceFirst, sourceLast));
    memory::Copy(destination, sourceFirst, bytes);
    return reinterpret_cast<ValueType**>(reinterpret_cast<unsigned>(destination) + bytes);
}

void Vector::InsertCopies(ValueType** where, unsigned count, ValueType* const* valuePointer) {
    // 45b5e2..45b604 consumes both inputs even when count is zero.
    ValueType* const volatile* const capturedValue = valuePointer;
    ValueType* const value = *capturedValue;
    const volatile Vector* const header = this;
    ValueType** const capacityFirst = header->first;
    const unsigned capacity = capacityFirst != nullptr
        ? Distance(capacityFirst, header->end) : 0u;
    if (count == 0) {
        return;
    }
    if (kMaxCount - SizeOf(this) < count) {
        TooLong();
    }

    if (capacity < SizeOf(this) + count) {
        unsigned grown = kMaxCount - capacity / 2u < capacity
            ? 0u : capacity + capacity / 2u;
        if (grown < SizeOf(this) + count) {
            grown = SizeOf(this) + count;
        }
        const unsigned bytes = BytesOf(grown);
        auto* const block = static_cast<ValueType**>(
            memory::FastMem::Global().Allocate(bytes, memory::kStlTag));
        BufferCopy copy{this, first, nullptr, where, block, value, count, bytes, nullptr, true};
        // Only head-copy/fill/tail-copy belong to native catch-all 45b765.
        platform::RunWithRuntimeCleanup(CopyInsertedBuffer, ReleaseFailedCopy, &copy);

        ValueType** const oldFirst = copy.oldFirst;
        const unsigned size = oldFirst != nullptr ? Distance(oldFirst, last) : 0u;
        const unsigned newSize = count + size;
        if (oldFirst != nullptr) {
            memory::FastMem::Global().Free(oldFirst, BytesOf(Distance(oldFirst, end)),
                                           memory::kStlTag);
        }
        end = Offset(block, grown);
        last = Offset(block, newSize);
        first = block;
        return;
    }

    ValueType** const oldLast = last;
    if (Distance(where, oldLast) < count) {
        memory::Copy(Offset(where, count), where, BytesOf(Distance(where, oldLast)));
        unsigned pastEnd = count - Distance(where, last);
        ValueType** fill = last;
        while (pastEnd != 0) {
            *fill = value;
            --pastEnd;
            fill = Offset(fill, 1);
        }
        last = Offset(last, count);
        ValueType** const previousLast = Offset(last, 0u - count);
        for (ValueType** slot = where; slot != previousLast; slot = Offset(slot, 1)) {
            *slot = value;
        }
        return;
    }

    memory::Copy(oldLast, Offset(oldLast, 0u - count), BytesOf(count));
    last = Offset(oldLast, count);
    memory::Copy(Offset(where, count), where,
                 BytesOf(Distance(where, Offset(oldLast, 0u - count))));
    ValueType** const fillEnd = Offset(where, count);
    for (ValueType** slot = where; slot != fillEnd; slot = Offset(slot, 1)) {
        *slot = value;
    }
}

ValueType*** Vector::Insert(ValueType*** result, ValueType** where, ValueType* const* value) {
    unsigned offset = 0;
    if (first != nullptr && SizeOf(this) != 0) {
        offset = Distance(first, where);
    }
    InsertCopies(where, 1, value);
    *result = Offset(first, offset);
    return result;
}

void Vector::PushBack(ValueType* const* value) {
    if (first != nullptr && SizeOf(this) < CapacityOf(this)) {
        *last = *value;
        last = Offset(last, 1);
        return;
    }
    ValueType** discarded = nullptr;
    Insert(&discarded, last, value);
}

}  // namespace nfs::attrib
