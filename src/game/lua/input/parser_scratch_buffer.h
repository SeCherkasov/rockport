#pragma once

#include <cstddef>

namespace nfs::lua {
struct ValueStack;
struct InlineParserScratchBuffer;

// The parser's byte workspace owns only its reallocatable pointer/capacity.
// Inline construction records a borrowed state in the following prefix.
struct __attribute__((may_alias)) ParserScratchBuffer {
    void* volatile data;
    unsigned volatile capacity;

    static void* Reserve(ValueStack* state, ParserScratchBuffer* buffer,
                         unsigned wanted);
};
static_assert(sizeof(ParserScratchBuffer) == 8);
static_assert(offsetof(ParserScratchBuffer, capacity) == 4);

// The caller supplies storage after this prefix. Its byte extent is unknown;
// initialization points data at that tail without claiming a usable capacity.
struct __attribute__((may_alias)) InlineParserScratchBuffer {
    ParserScratchBuffer buffer;
    ValueStack* volatile owner;

    static InlineParserScratchBuffer* Initialize(
        ValueStack* owner, InlineParserScratchBuffer* storage);
};
static_assert(sizeof(InlineParserScratchBuffer) == 0xc);
static_assert(offsetof(InlineParserScratchBuffer, owner) == 8);
} // namespace nfs::lua
