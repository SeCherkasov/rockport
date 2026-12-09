#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

struct PrototypeName;

struct PrototypeLocalVariable {
    unsigned char unk_00[0x0c];
};
static_assert(sizeof(PrototypeLocalVariable) == 0x0c);

// Allocation-facing prototype view. Referenced prototypes and names are
// collected separately; this owner releases only its own arrays and block.
struct __attribute__((may_alias)) FunctionPrototype {
    unsigned char unk_00[8];
    Value* volatile constants;
    unsigned* volatile instructions;
    FunctionPrototype** volatile nested;
    int* volatile lineNumbers;
    PrototypeLocalVariable* volatile locals;
    PrototypeName** volatile upvalueNames;
    unsigned char unk_20[4];
    unsigned volatile upvalueNameCount;
    unsigned volatile constantCount;
    unsigned volatile instructionCount;
    unsigned volatile lineNumberCount;
    unsigned volatile nestedCount;
    unsigned volatile localCount;
    unsigned char unk_3c[0x0c];

    static FunctionPrototype* Create(ValueStack* state);
    unsigned Release(ValueStack* state);
};
static_assert(offsetof(FunctionPrototype, constants) == 0x08);
static_assert(offsetof(FunctionPrototype, instructions) == 0x0c);
static_assert(offsetof(FunctionPrototype, nested) == 0x10);
static_assert(offsetof(FunctionPrototype, lineNumbers) == 0x14);
static_assert(offsetof(FunctionPrototype, locals) == 0x18);
static_assert(offsetof(FunctionPrototype, upvalueNames) == 0x1c);
static_assert(offsetof(FunctionPrototype, upvalueNameCount) == 0x24);
static_assert(offsetof(FunctionPrototype, constantCount) == 0x28);
static_assert(offsetof(FunctionPrototype, instructionCount) == 0x2c);
static_assert(offsetof(FunctionPrototype, lineNumberCount) == 0x30);
static_assert(offsetof(FunctionPrototype, nestedCount) == 0x34);
static_assert(offsetof(FunctionPrototype, localCount) == 0x38);
static_assert(sizeof(FunctionPrototype) == 0x48);

}  // namespace nfs::lua
