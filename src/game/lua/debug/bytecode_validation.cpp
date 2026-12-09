#include "game/lua/debug/bytecode_validation.h"
#include "game/lua/debug/call_inspection.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
constexpr int kRegisterLimit = 0xfa;
constexpr int kNoRegister = 0xff;

int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
int Add(int first, int second) {
    return Signed(static_cast<unsigned>(first) + static_cast<unsigned>(second));
}
template<class T> T Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}
unsigned CodeWord(const unsigned* code, int position) {
    return Read<unsigned>(code, static_cast<unsigned>(position) * 4u);
}
unsigned Mode(unsigned opcode) {
    return Read<unsigned char>(reinterpret_cast<const void*>(NFS_AT_INT(rdata_008A3C64)), opcode);
}
}

struct BytecodeValidation::Instruction {
    unsigned opcode;
    int destination;
    int first;
    int second;
    unsigned mode;
};
struct BytecodeValidation::Cursor {
    const FunctionPrototype* prototype;
    const unsigned* code;
    int count;
    int registers;
    int span;
    int tracked;
    int position;
    int lastWrite;
};

bool BytecodeValidation::DecodeOperands(const Cursor& cursor, unsigned word,
                                         Instruction& instruction) {
    instruction.opcode = word & 0x3fu;
    instruction.destination = static_cast<int>(word >> 24);
    instruction.first = 0;
    instruction.second = 0;
    if (instruction.destination >= cursor.registers) return false;
    instruction.mode = Mode(instruction.opcode);
    switch (instruction.mode & 3u) {
    case 0:
        instruction.first = static_cast<int>((word >> 15) & 0x1ffu);
        instruction.second = static_cast<int>((word >> 6) & 0x1ffu);
        if ((instruction.mode & 4u) != 0) {
            if (instruction.first >= cursor.registers) return false;
        } else if ((instruction.mode & 8u) != 0 &&
                   CallInspection::IsOperandValid(cursor.prototype, instruction.first) == 0) {
            return false;
        }
        if ((instruction.mode & 0x10u) != 0 && instruction.second >= cursor.registers) {
            if (instruction.second < kRegisterLimit) return false;
            if (instruction.second - kRegisterLimit >= Signed(cursor.prototype->constantCount)) return false;
        }
        break;
    case 1:
        instruction.first = static_cast<int>((word >> 6) & 0x3ffffu);
        if ((instruction.mode & 0x40u) != 0 &&
            instruction.first >= Signed(cursor.prototype->constantCount)) return false;
        break;
    case 2:
        instruction.first = static_cast<int>((word >> 6) & 0x3ffffu) - 0x1ffff;
        break;
    default:
        break;
    }
    return true;
}

bool BytecodeValidation::CheckFollowingJump(const Cursor& cursor, const Instruction& instruction) {
    if ((instruction.mode & 0x80u) == 0) return true;
    if (Add(cursor.position, 2) >= cursor.count) return false;
    return (CodeWord(cursor.code, Add(cursor.position, 1)) & 0x3fu) == 0x14u;
}

bool BytecodeValidation::CheckClosure(const Cursor& cursor, int prototypeIndex) {
    if (prototypeIndex >= Signed(cursor.prototype->nestedCount)) return false;
    FunctionPrototype** const nested = cursor.prototype->nested;
    const FunctionPrototype* const child = Read<FunctionPrototype*>(nested,
        static_cast<unsigned>(prototypeIndex) * 4u);
    const int upvalues = Read<unsigned char>(child, 0x44);
    if (Add(upvalues, cursor.position) >= cursor.count) return false;
    // The native walk checks these binding instructions in reverse order.
    for (int left = upvalues; left > 0; --left) {
        const unsigned opcode = CodeWord(cursor.code, Add(cursor.position, left)) & 0x3fu;
        if (opcode != 4u && opcode != 0u) return false;
    }
    return true;
}

bool BytecodeValidation::CheckInstruction(Cursor& cursor, const Instruction& instruction) {
    const int destination = instruction.destination;
    int first = instruction.first;
    int second = instruction.second;
    switch (instruction.opcode) {
    case 0x02:
        if (second != 0 && Add(cursor.position, 2) >= cursor.count) return false;
        break;
    case 0x03:
        if (destination <= cursor.tracked && cursor.tracked <= first) cursor.lastWrite = cursor.position;
        break;
    case 0x04:
    case 0x08:
        if (first >= static_cast<int>(Read<unsigned char>(cursor.prototype, 0x44))) return false;
        break;
    case 0x05:
    case 0x07:
        if (Read<unsigned>(cursor.prototype->constants, static_cast<unsigned>(first) * 8u) != 4u) return false;
        break;
    case 0x0b:
        if (destination + 1 >= cursor.registers) return false;
        if (cursor.tracked == destination + 1) cursor.lastWrite = cursor.position;
        break;
    case 0x13:
        if (second >= kRegisterLimit || first >= second) return false;
        break;
    case 0x1d:
        if (destination + second + 5 >= cursor.registers) return false;
        if (cursor.tracked >= destination) cursor.lastWrite = cursor.position;
        [[fallthrough]];
    case 0x1c:
        if (destination + 2 >= cursor.registers) return false;
        [[fallthrough]];
    case 0x14: {
        const int target = Add(Add(cursor.position, 1), first);
        if (target < 0 || target >= cursor.count) return false;
        if (cursor.tracked != kNoRegister && cursor.position < target && target <= cursor.span)
            cursor.position = Add(cursor.position, first);
        break;
    }
    case 0x19:
    case 0x1a:
        if (first != 0 && destination + first - 1 >= cursor.registers) return false;
        --second;
        if (second == -1) {
            if (CallInspection::HasOpenResult(cursor.prototype, cursor.position) == 0) return false;
        } else if (second != 0 && destination + second - 1 >= cursor.registers) {
            return false;
        }
        if (cursor.tracked >= destination) cursor.lastWrite = cursor.position;
        break;
    case 0x1b:
        --first;
        if (first > 0 && destination + first - 1 >= cursor.registers) return false;
        break;
    case 0x1f:
        if (destination + (first & 0x1f) + 1 >= cursor.registers) return false;
        break;
    case 0x22:
        return CheckClosure(cursor, first);
    default:
        break;
    }
    return true;
}

unsigned BytecodeValidation::Inspect(const FunctionPrototype* prototype, int span, int slot) {
    const int count = Signed(prototype->instructionCount);
    const int registers = Read<unsigned char>(prototype, 0x47);
    const int last = Add(count, -1);
    if (registers > kRegisterLimit) return 0;
    const int lines = Signed(prototype->lineNumberCount);
    if (lines != count && lines != 0) return 0;
    const unsigned* const code = prototype->instructions;
    if ((CodeWord(code, last) & 0x3fu) != 0x1bu) return 0;

    Cursor cursor{prototype, code, count, registers, span, slot, 0, last};
    while (cursor.position < cursor.span) {
        Instruction instruction;
        if (!DecodeOperands(cursor, CodeWord(code, cursor.position), instruction)) return 0;
        if ((instruction.mode & 0x20u) != 0 && instruction.destination == cursor.tracked)
            cursor.lastWrite = cursor.position;
        if (!CheckFollowingJump(cursor, instruction) || !CheckInstruction(cursor, instruction)) return 0;
        cursor.position = Add(cursor.position, 1);
    }
    return CodeWord(code, cursor.lastWrite);
}

} // namespace nfs::lua
