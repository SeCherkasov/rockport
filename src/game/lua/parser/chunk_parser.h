#pragma once

#include "game/lua/input/chunk_input.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {

// The undumper borrows these two cells, including their original addresses.
struct __attribute__((may_alias)) ParserScratch {
    void* volatile buffer;
    unsigned volatile bytes;
};
static_assert(offsetof(ParserScratch, bytes) == 4);
static_assert(sizeof(ParserScratch) == 8);

struct __attribute__((may_alias)) ChunkParserFrame {
    ChunkInputStream* volatile stream;
    ParserScratch scratch;
    int volatile binary;
};
static_assert(offsetof(ChunkParserFrame, scratch) == 4);
static_assert(offsetof(ChunkParserFrame, binary) == 0xc);
static_assert(sizeof(ChunkParserFrame) == 0x10);

class ChunkParser {
public:
    static int RunProtected(ValueStack* state, ChunkInputStream* stream, int binary);
    // The callback ignores the reply, but the native entry leaves new top in EAX.
    static Value* Parse(ValueStack* state, ChunkParserFrame* frame);

private:
    static void ReleaseScratch(ValueStack* state, ParserScratch& scratch);
};

}  // namespace nfs::lua
