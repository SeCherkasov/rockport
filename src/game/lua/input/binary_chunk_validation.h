#pragma once
#include "game/lua/input/binary_chunk_reader.h"

namespace nfs::lua {
// Validates the binary envelope before handing its body to the prototype loader.
class BinaryChunkValidation {
public:
    // The label is the original caller cell, read only after a mismatch.
    static void CheckSizeIncoming(int expected, BinaryChunkLoadState*,
                                  const char* const volatile& labelCell);
    static void ReadSignature(BinaryChunkLoadState*);
    static void ReadHeader(BinaryChunkLoadState*);
    static void UnexpectedEnd(BinaryChunkLoadState*);
    static void* LoadChunk(BinaryChunkLoadState*);
private:
    static void CheckSize(BinaryChunkLoadState*, const char* name, int expected);
    static unsigned ReadProbe(BinaryChunkLoadState*);
};
}  // namespace nfs::lua
