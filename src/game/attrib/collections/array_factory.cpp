#include "game/attrib/database/current_database.h"
#include "game/attrib/collections/array.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {

Array* Array::InitializeByType(Array* destination, unsigned typeKey,
                               unsigned count, unsigned capacity) {
    ValueType* const type = CurrentDatabase()->FindValueType(typeKey);
    const unsigned short index = type->index;
    const unsigned size = type->size;
    const bool shiftData = size >= 16;
    if (destination == nullptr) {
        return nullptr;
    }
    // Original 458860's placement-delete cleanup (4511a0) is a no-op.
    return destination->Construct(size, count, capacity, index, shiftData);
}

Array* Array::Create(unsigned typeKey, unsigned count) {
    ValueType* const type = CurrentDatabase()->FindValueType(typeKey);
    const unsigned size = type->size;
    const unsigned short index = type->index;
    const bool shiftData = size >= 16;
    const unsigned stride = size != 0 ? size : 4u;
    const unsigned header = kArrayHeaderSize + (shiftData ? 8u : 0u);
    const unsigned capacity =
        (((count * stride + header + 0x3f) & ~0x3fu) - header) / stride;
    const unsigned bytes = capacity * stride + header;
    memory::AttributeAllocation::AdjustAccountedBytes(bytes, 1);
    auto* const block = bytes != 0
        ? static_cast<Array*>(memory::Alloc(bytes, nullptr)) : nullptr;
    if (block == nullptr) {
        return nullptr;
    }
    // FuncInfo 8cbbb0 also targets the no-op placement delete, not a free.
    return block->Construct(size, count, capacity, index, shiftData);
}

}  // namespace nfs::attrib
