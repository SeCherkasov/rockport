#pragma once

#include "game/lua/memory/function_prototype.h"

namespace nfs::lua {
using BinaryChunkWrite = int(ValueStack*, const void*, unsigned, void*);
struct __attribute__((may_alias)) BinaryPrototypeOutput {
    ValueStack* volatile state;
    BinaryChunkWrite* volatile write;
    void* volatile context;
};
static_assert(offsetof(BinaryPrototypeOutput, write) == 4);
static_assert(offsetof(BinaryPrototypeOutput, context) == 8);
static_assert(sizeof(BinaryPrototypeOutput) == 12);

// Serializes one prototype and its nested prototypes in the native byte format.
class BinaryPrototypeWriter {
public:
    // The original first argument cell is reused as the callback's scratch word.
    static void __attribute__((naked, noipa)) WriteFunction(
        FunctionPrototype*, PrototypeName* parent, BinaryPrototypeOutput*);
    static void WriteString(BinaryPrototypeOutput*, PrototypeName*);
    static void WriteInstructions(BinaryPrototypeOutput*, FunctionPrototype*);
    static void WriteLines(BinaryPrototypeOutput*, FunctionPrototype*);

    // Native section boundaries carry output in ESI and borrow the first cell.
    static void __attribute__((naked, noipa)) WriteLocals(FunctionPrototype*);
    static void __attribute__((naked, noipa)) WriteUpvalues(FunctionPrototype*);
    static void __attribute__((naked, noipa)) WriteConstants(FunctionPrototype*);
private:
    static void __attribute__((noipa)) WriteFunctionIncoming(
        FunctionPrototype*, PrototypeName*, BinaryPrototypeOutput*, volatile unsigned*);
    static void __attribute__((noipa)) WriteLocalsIncoming(
        BinaryPrototypeOutput*, volatile unsigned*);
    static void __attribute__((noipa)) WriteUpvaluesIncoming(
        BinaryPrototypeOutput*, FunctionPrototype* volatile*);
    static void __attribute__((noipa)) WriteConstantsIncoming(
        BinaryPrototypeOutput*, volatile unsigned*);
};
}  // namespace nfs::lua
