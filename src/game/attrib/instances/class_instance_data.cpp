#include "game/attrib/database/attribute_class.h"
#include "game/attrib/collections/array.h"
#include "core/fill.h"
#include "game/memory/legacy/memory.h"

namespace nfs::attrib {

unsigned Class::AllocateInstanceData() {
    const unsigned size = self->instance_size;
    if (size == 0) {
        return 0;
    }
    memory::AttributeAllocation::AdjustAccountedBytes(size, 1);
    void* const block = size != 0 ? memory::Alloc(size, nullptr) : nullptr;
    FillBlock(block, 0, self->instance_size);
    ClassFieldDesc* const fields = self->fields;
    for (unsigned index = 0; index < self->field_count; ++index) {
        const ClassFieldDesc* const field = fields + index;
        const unsigned char flags = field->flags;
        if ((flags & kFieldFlagArray) == 0 ||
            (flags & kFieldFlagDefaultWanted) == 0) {
            continue;
        }
        Array::InitializeByType(reinterpret_cast<Array*>(
            static_cast<char*>(block) + field->offset),
            field->type_key, 0, field->capacity);
    }
    return reinterpret_cast<unsigned>(block);
}

unsigned Class::CopyInstanceData(unsigned source) {
    const unsigned size = self->instance_size;
    if (size == 0) {
        return 0;
    }
    if (source == 0) {
        return AllocateInstanceData();
    }
    memory::AttributeAllocation::AdjustAccountedBytes(size, 1);
    void* const block = size != 0 ? memory::Alloc(size, nullptr) : nullptr;
    const unsigned bytes = self->instance_size;
    if (bytes != 0) {
        CopyBlock(block, reinterpret_cast<const void*>(source), bytes);
    }
    return reinterpret_cast<unsigned>(block);
}

ClassFieldDesc* ClassFieldDesc::LowerBound(ClassFieldDesc* first,
        ClassFieldDesc* last, const unsigned* key) {
    // The original subtracts addresses and arithmetic-shifts by four. This
    // also permits the empty null range without undefined pointer subtraction.
    int count = static_cast<int>(reinterpret_cast<unsigned>(last) -
                                 reinterpret_cast<unsigned>(first)) >> 4;
    if (count > 0) {
        const unsigned wanted = *key;
        do {
            const int half = count / 2;
            ClassFieldDesc* const middle = first + half;
            if (middle->key < wanted) {
                first = middle + 1;
                count -= half + 1;
            } else {
                count = half;
            }
        } while (count > 0);
    }
    return first;
}

}  // namespace nfs::attrib
