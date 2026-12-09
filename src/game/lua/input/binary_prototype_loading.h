#pragma once

namespace nfs::lua {
struct ValueStack;
struct ChunkInputStream;
struct BinaryChunkLoadState;
struct FunctionPrototype;
struct PrototypeName;

// Builds and validates one prototype, recursively through the section reader,
// or starts that process with a binary chunk's own load context.
class BinaryPrototypeLoading {
public:
    static FunctionPrototype* __attribute__((naked, noipa)) LoadPrototype(
        BinaryChunkLoadState*, PrototypeName* parentSource);
    static FunctionPrototype* LoadChunk(ValueStack*, ChunkInputStream*, void* buffer);

private:
    static FunctionPrototype* LoadPrototypeIncoming(volatile unsigned* cells);
};
}  // namespace nfs::lua
