#pragma once
#include "game/lua/input/chunk_input.h"
namespace nfs::lua {
struct __attribute__((may_alias)) BinaryChunkLoadState {
    ValueStack* volatile state;
    ChunkInputStream* volatile stream;
    void* volatile buffer;
    unsigned volatile swap;
    const char* volatile name;
};
static_assert(offsetof(BinaryChunkLoadState, name) == 0x10);
static_assert(sizeof(BinaryChunkLoadState) == 0x14);

// Decodes the byte order and scalar representation of a binary chunk.
class BinaryChunkReader {
public:
    // Consume one byte or raise the chunk EOF diagnostic; load is held by value.
    static int __attribute__((noipa)) ReadByte(BinaryChunkLoadState*);
    // Unswapped exact read used by the native register-only LoadBlock entry.
    static void ReadExact(BinaryChunkLoadState*, void* destination, unsigned bytes);
    static unsigned ReadBlock(BinaryChunkLoadState*, void* destination, unsigned bytes);
    static unsigned ReadVector(BinaryChunkLoadState*, void* destination, unsigned count, unsigned itemSize);
    static int ReadInteger(BinaryChunkLoadState*);
    static unsigned ReadSize(BinaryChunkLoadState*);
    // The native FLD32 result is transported at its x87 register width.
    static long double ReadNumber(BinaryChunkLoadState*);
private:
    static void ReadFourBytes(BinaryChunkLoadState*, volatile unsigned* destination);
    [[noreturn]] static void UnexpectedEnd(BinaryChunkLoadState*);
};
}  // namespace nfs::lua
