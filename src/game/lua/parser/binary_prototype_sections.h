#pragma once

#include "game/lua/input/binary_chunk_reader.h"
#include "game/lua/memory/function_prototype.h"

namespace nfs::lua {
// Populates the separately allocated sections of a binary function prototype.
class BinaryPrototypeSections {
public:
    static void __attribute__((naked, noipa)) ReadInstructions(
        BinaryChunkLoadState*, FunctionPrototype*);
    static void __attribute__((naked, noipa)) ReadLineNumbers(
        BinaryChunkLoadState*, FunctionPrototype*);
    static void ReadLocals(BinaryChunkLoadState*, FunctionPrototype*);
    static void __attribute__((naked, noipa)) ReadConstants(
        BinaryChunkLoadState*, FunctionPrototype*);

    // The register entry borrows its original prototype argument cell.
    static void __attribute__((noipa)) ReadConstantsIncoming(
        BinaryChunkLoadState*, FunctionPrototype* volatile*);
private:
    struct Arguments;
    static void ReadInstructionArguments(Arguments*);
    static void ReadLineArguments(Arguments*);
    static void ReadWordVector(Arguments*, bool instructions);
    static void* AllocateVector(ValueStack*, unsigned bytes, int kind);
};
}  // namespace nfs::lua
