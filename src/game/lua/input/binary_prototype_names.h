#pragma once

namespace nfs::lua {
struct BinaryChunkLoadState;
struct FunctionPrototype;
struct PrototypeName;
struct ValueStack;

// Interns serialized names and attaches the separately allocated upvalue list.
class BinaryPrototypeNames {
public:
    static PrototypeName* ReadString(BinaryChunkLoadState*);
    static void __attribute__((naked, noipa)) ReadUpvalues(
        BinaryChunkLoadState*, FunctionPrototype*);

private:
    static void ReadUpvalueArguments(volatile unsigned* cells);
    static PrototypeName** AllocateNames(ValueStack*, unsigned bytes);
};
}  // namespace nfs::lua
