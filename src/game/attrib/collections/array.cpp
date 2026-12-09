#include "game/attrib/collections/array.h"

#include "core/fill.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"

namespace nfs::attrib {
namespace {

using CreateFn = void* NFS_THISCALL(void* handler, const void* source);
using DestroyFn = void NFS_THISCALL(void* handler, void* value);

void* const* VtableOf(void* handler) {
    return *static_cast<void* const* const*>(handler);
}

unsigned ElementBase(const Array* array) {
    return kArrayHeaderSize + ((array->flags >> 12) & 8u);
}

void** PointerSlots(Array* array) {
    return reinterpret_cast<void**>(reinterpret_cast<char*>(array) +
                                    ElementBase(array));
}

void* ElementHandler(const Array* array) {
    return database::ValueTypeAt(database::Root(),
        array->flags & kArrayTypeIndexMask)->handler;
}

}  // namespace

void Array::SetElement(unsigned index, const void* source) {
    const unsigned stride = element_size;
    if (stride == 0) {
        void* const handler = ElementHandler(this);
        void* const* const destroyVtable = VtableOf(handler);
        void* const old = ElementPointer(index);
        reinterpret_cast<DestroyFn*>(destroyVtable[3])(handler, old);

        // The handler may alter the header. Original 457af4 captures the
        // destination after destruction, before the create callback runs.
        void* const* const createVtable = VtableOf(handler);
        void** const destination = PointerSlots(this) + index;
        void* const built =
            reinterpret_cast<CreateFn*>(createVtable[0])(handler, source);
        *destination = built;
        return;
    }

    void* const destination = ElementPointer(index);
    if (source != nullptr) {
        CopyBlock(destination, source, stride);
    } else {
        FillBlock(destination, 0, stride);
    }
}

Array* Array::Construct(unsigned elementSize, unsigned elementCount,
                        unsigned elementCapacity, unsigned typeFlags,
                        bool shiftData) {
    capacity = static_cast<unsigned short>(elementCapacity);
    count = static_cast<unsigned short>(elementCount);
    element_size = static_cast<unsigned short>(elementSize);
    unsigned shape = 0;
    if (shiftData && elementSize != 0) {
        shape = kArrayFlagShiftData;
    }
    flags = static_cast<unsigned short>(shape | typeFlags);
    // The full incoming count is the loop bound, before WORD truncation.
    for (unsigned index = 0; index < elementCount; ++index) {
        SetElement(index, nullptr);
    }
    return this;
}

void Array::DestroyElements() {
    if (element_size != 0) {
        return;
    }
    void* const handler = ElementHandler(this);
    void** const slots = PointerSlots(this);
    // Slot storage is captured once; count and handler vtable stay fresh.
    for (unsigned index = 0; index < count; ++index) {
        reinterpret_cast<DestroyFn*>(VtableOf(handler)[3])(handler, slots[index]);
    }
}

void Array::ReleaseStorage(Array* array) {
    const unsigned stride = array->element_size != 0 ? array->element_size : 4u;
    const unsigned elementCapacity = array->capacity;
    const unsigned bytes = ElementBase(array) + elementCapacity * stride;
    array->DestroyElements();
    memory::AttributeAllocation::AdjustAccountedBytes(bytes, 0);
    if (bytes != 0) {
        memory::Free(array, bytes, nullptr);
    }
}

Array* Array::AssignFrom(const Array* source) {
    for (unsigned index = 0; index < count; ++index) {
        SetElement(index, nullptr);
    }
    capacity = source->capacity;
    count = source->count;
    element_size = source->element_size;
    flags = source->flags;

    auto* const from = const_cast<Array*>(source);
    for (unsigned index = 0; index < count; ++index) {
        SetElement(index, from->ElementPointer(index));
    }
    return this;
}

bool Array::Resize(unsigned elementCount) {
    if (elementCount > capacity) {
        return false;
    }
    if (element_size == 0) {
        for (unsigned index = count; index < elementCount; ++index) {
            SetElement(index, nullptr);
        }
    }
    count = static_cast<unsigned short>(elementCount);
    return true;
}

Array* Array::Delete(Array* array, unsigned deleteFlags) {
    array->DestroyElements();
    if ((deleteFlags & 1u) != 0) {
        memory::runtime::Release(array);
    }
    return array;
}

}  // namespace nfs::attrib
