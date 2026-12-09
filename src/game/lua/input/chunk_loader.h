#pragma once
#include "game/lua/input/chunk_input.h"
#include "game/lua/state/value_stack.h"

namespace nfs::lua {
// Adapts borrowed input chunks, files and buffers to the protected parser.
class ChunkLoader {
public:
    // The first reader borrows the original name argument as its size cell.
    static int __attribute__((naked, noipa)) Load(
        ValueStack*, ChunkReader*, void* context, const char* name);
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls"))) LoadBuffer(ValueStack*, const unsigned char*, unsigned, const char* name);
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls"))) LoadFile(ValueStack*, const char* name);
    static int ReportFileError(ValueStack*, int nameIndex);
private:
    static int __attribute__((noipa, optimize("no-optimize-sibling-calls"))) LoadIncoming(unsigned volatile* arguments);
};
}  // namespace nfs::lua
