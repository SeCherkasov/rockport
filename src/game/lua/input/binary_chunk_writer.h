#pragma once
#include "game/lua/input/binary_prototype_writer.h"

namespace nfs::lua {
// Emits the binary-chunk envelope and delegates its prototype to the writer.
class BinaryChunkWriter {
public:
    static void __attribute__((naked, noipa)) WriteChunk(
        ValueStack*, FunctionPrototype*, BinaryChunkWrite*, void* context);
    static void WriteHeader(BinaryPrototypeOutput*);
    // Returns one only for a serializable Lua closure at the current top.
    static int WriteTop(ValueStack*, BinaryChunkWrite*, void* context);
    // Native scalar boundaries borrow the caller's original argument cell.
    static int WriteBlock(BinaryPrototypeOutput*, unsigned size,
                          const void* const volatile* block);
    static int WriteByte(BinaryPrototypeOutput*, volatile unsigned* value);
private:
    static void __attribute__((noipa, optimize("no-optimize-sibling-calls")))
        WriteChunkIncoming(volatile unsigned* arguments);
};
}  // namespace nfs::lua
