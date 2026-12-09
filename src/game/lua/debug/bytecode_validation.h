#pragma once

#include "game/lua/memory/function_prototype.h"

namespace nfs::lua {

// Checks the prototype's instruction constraints while tracking the last
// instruction that writes a register. The raw instruction is returned; zero
// means invalid code. Register 0xff disables following forward jumps.
class BytecodeValidation final {
public:
    static unsigned Inspect(const FunctionPrototype* prototype, int span, int slot);

private:
    struct Cursor;
    struct Instruction;
    static bool DecodeOperands(const Cursor&, unsigned word, Instruction&);
    static bool CheckFollowingJump(const Cursor&, const Instruction&);
    static bool CheckInstruction(Cursor&, const Instruction&);
    static bool CheckClosure(const Cursor&, int prototypeIndex);
};

} // namespace nfs::lua
