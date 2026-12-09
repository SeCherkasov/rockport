#include "game/lua/input/parser_scratch_buffer.h"
#include "game/lua/memory/block_allocator.h"

namespace nfs::lua {
void* ParserScratchBuffer::Reserve(ValueStack* state, ParserScratchBuffer* buffer,
                                   unsigned wanted) {
    const unsigned previousCapacity = buffer->capacity;
    if (wanted > previousCapacity) {
        const unsigned nextCapacity = wanted < 32u ? 32u : wanted;
        void* const previousData = buffer->data;
        void* const replacement = BlockAllocator::Resize(
            state, previousData, previousCapacity, nextCapacity, 1);
        buffer->data = replacement;
        buffer->capacity = nextCapacity;
    }
    // Return the current pointer after publishing the new capacity.
    return buffer->data;
}

InlineParserScratchBuffer* InlineParserScratchBuffer::Initialize(
    ValueStack* state, InlineParserScratchBuffer* storage) {
    storage->owner = state;
    storage->buffer.data = reinterpret_cast<unsigned char*>(storage) + 0xc;
    storage->buffer.capacity = 0;
    return storage;
}
} // namespace nfs::lua
