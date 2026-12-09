#include "core/hook.h"
#include "game/lua/debug/instruction_tracing.h"
#include "game/lua/vm/bytecode_execution_detail.h"
#include "game/lua/state/call_returns.h"

namespace nfs::lua::bytecode {

void Execution::BindFrame() {
    Values().current->activePC = &pc_;
    Values().current->status = 2;
    pc_ = Values().current->savedPC;
    closure_ = At<LuaClosure*>(Values().base - 4, 0);
    constants_ = reinterpret_cast<Byte*>(closure_->prototype->constants);
}

bool Execution::TraceInstruction() {
    const unsigned mask = Values().hookMask;
    if ((mask & 0xcu) == 0) return true;
    const unsigned remaining = static_cast<unsigned>(Values().hookCount) - 1u;
    Values().hookCount = __builtin_bit_cast(int, remaining);
    if (remaining != 0 && (mask & 4u) == 0) return true;
    InstructionTracing::Trace(Stack());
    if ((Values().current->status & 0x10u) == 0) return true;
    Values().current->savedPC = pc_ - 1;
    Values().current->status = 0x18;
    return false;
}

Value* Execution::Run() {
    Byte* const L = state_;

callentry:  // 0x0060E9E0
    if (Values().hookMask & 1u) {
        CallReturns::InvokeHook(Stack(), 0, -1);
    }
retentry:  // 0x0060E9F6
    BindFrame();

    for (;;) {
        // 0x0060EA30: fetch, then the line/count hook.
        const unsigned i = *pc_;
        ++pc_;
        if (!TraceInstruction()) return nullptr;
        const Operands operands(Instruction(i), Values().base, constants_);
        const unsigned a = operands.instruction.A();
        const unsigned b = operands.instruction.B();
        const unsigned c = operands.instruction.C();
        const unsigned bx = operands.instruction.Bx();
        const unsigned raoff = a * 8u;
        Byte* const base = operands.base;
        Byte* const ra = operands.destination;
        Byte* const rkb = operands.left;
        Byte* const rkc = operands.right;
        switch (operands.instruction.Opcode()) {
        case 0:  // 0x0060EA92 MOVE
            CopyValue(ra, base + b * 8u);
            break;
        case 1:  // 0x0060EAAF LOADK
            CopyValue(ra, constants_ + bx * 8u);
            break;
        case 2:  // 0x0060EACF LOADBOOL
            At<int>(ra, 0x0) = 1;
            ::nfs::StoreWord<unsigned>(ra, 0x4, b);
            if (c != 0) {
                ++pc_;
            }
            break;
        case 3: {  // 0x0060EAF8 LOADNIL
            unsigned char* rb = base + b * 8u;
            do {
                At<int>(rb, 0x0) = 0;
                rb -= 8;
            } while (rb >= ra);
            break;
        }
        case 4:  // 0x0060EB22 GETUPVAL
            CopyValue(
                ra, reinterpret_cast<Byte*>(ClosureUpvalue(b)->value));
            break;
        case 5:
            ReadGlobal(operands);
            break;
        case 6:
            ReadTable(operands);
            break;
        case 7:  // 0x0060EDA0 SETGLOBAL
            SetTable(L, reinterpret_cast<Byte*>(&closure_->environment),
                     constants_ + bx * 8u, ra);
            break;
        case 8:  // 0x0060EDC8 SETUPVAL
            CopyValue(
                reinterpret_cast<Byte*>(ClosureUpvalue(b)->value),
                ra);
            break;
        case 9:  // 0x0060EDEB SETTABLE
            SetTable(L, ra, rkb, rkc);
            break;
        case 10:
            CreateTable(operands);
            break;
        case 11:
            if (!ReadMethod(operands)) return nullptr;
            break;
        case 12:  // 0x0060EFD9 ADD
            if (At<int>(rkb, 0x0) == 3 && At<int>(rkc, 0x0) == 3) {
                SetNumber(ra, At<float>(rkc, 0x4) + At<float>(rkb, 0x4));
            } else {
                Arithmetic(L, rkb, rkc, ra, 5);
            }
            break;
        case 13:  // 0x0060F055 SUB
            if (At<int>(rkb, 0x0) == 3 && At<int>(rkc, 0x0) == 3) {
                SetNumber(ra, At<float>(rkb, 0x4) - At<float>(rkc, 0x4));
            } else {
                Arithmetic(L, rkb, rkc, ra, 6);
            }
            break;
        case 14:  // 0x0060F0D1 MUL
            if (At<int>(rkb, 0x0) == 3 && At<int>(rkc, 0x0) == 3) {
                SetNumber(ra, At<float>(rkc, 0x4) * At<float>(rkb, 0x4));
            } else {
                Arithmetic(L, rkb, rkc, ra, 7);
            }
            break;
        case 15:  // 0x0060F14D DIV
            if (At<int>(rkb, 0x0) == 3 && At<int>(rkc, 0x0) == 3) {
                SetNumber(ra, At<float>(rkb, 0x4) / At<float>(rkc, 0x4));
            } else {
                Arithmetic(L, rkb, rkc, ra, 8);
            }
            break;
        case 16:  // 0x0060F1C9 POW
            Arithmetic(L, rkb, rkc, ra, 9);
            break;
        case 17:
            Negate(operands);
            break;
        case 18: {  // 0x0060F2F4 NOT
            unsigned char* const rb = base + b * 8u;
            const int type = At<int>(rb, 0x0);
            const unsigned no =
                (type == 0 || (type == 1 && At<int>(rb, 0x4) == 0)) ? 1u : 0u;
            At<int>(ra, 0x0) = 1;
            ::nfs::StoreWord<unsigned>(ra, 0x4, no);
            break;
        }
        case 19: {  // 0x0060F336 CONCAT
            Concatenate(
                L, static_cast<int>(c - b + 1), static_cast<int>(c));
            Byte* const now = Values().base;
            CopyValue(now + raoff, now + b * 8u);
            break;
        }
        case 20:  // 0x0060F372 JMP
            pc_ += static_cast<int>(bx) - 0x1ffff;
            break;
        case 21: {  // 0x0060F38F EQ
            unsigned answer = 0;
            if (At<int>(rkb, 0x0) == At<int>(rkc, 0x0) &&
                CompareEqual(L, rkb, rkc) != 0) {
                answer = 1;
            }
            if (answer == a) {
                pc_ += static_cast<int>((*pc_ >> 6) & 0x3ffffu) - 0x1fffe;
            } else {
                ++pc_;
            }
            break;
        }
        case 22:  // 0x0060F436 LT
            if (static_cast<unsigned>(
                    CompareLess(L, rkb, rkc)) == a) {
                pc_ += static_cast<int>((*pc_ >> 6) & 0x3ffffu) - 0x1fffe;
            } else {
                ++pc_;
            }
            break;
        case 23:  // 0x0060F4A1 LE
            if (static_cast<unsigned>(CompareLessEqual(L, rkc, rkb)) == a) {
                pc_ += static_cast<int>((*pc_ >> 6) & 0x3ffffu) - 0x1fffe;
            } else {
                ++pc_;
            }
            break;
        case 24: {  // 0x0060F52A TEST
            unsigned char* const rb = base + b * 8u;
            const int type = At<int>(rb, 0x0);
            const unsigned no =
                (type == 0 || (type == 1 && At<int>(rb, 0x4) == 0)) ? 1u : 0u;
            if (no == c) {
                ++pc_;
            } else {
                At<int>(ra, 0x0) = type;
                ::nfs::StoreWord<unsigned>(ra, 0x4, At<unsigned>(rb, 0x4));
                pc_ += static_cast<int>((*pc_ >> 6) & 0x3ffffu) - 0x1fffe;
            }
            break;
        }
        case 25:
        case 26: {
            const Transition next = Call(operands);
            if (next == Transition::EnterCall) goto callentry;
            if (next == Transition::Yield) return nullptr;
            break;
        }
        case 27: {
            Value* result = nullptr;
            const Transition next = Return(operands, result);
            if (next == Transition::Return) return result;
            goto retentry;
        }
        case 28:
            NumericFor(operands);
            break;
        case 29:
            GenericFor(operands);
            break;
        case 30:
            PrepareGenericFor(operands);
            break;
        case 31:
        case 32:
            if (!WriteList(operands)) return nullptr;
            break;
        case 33:
            CloseValues(ra, false);
            break;
        case 34:
            CreateClosure(operands);
            break;
        default:
            break;
        }
    }
}

}  // namespace nfs::lua::bytecode

namespace nfs::lua {
Value* BytecodeExecution::Run(ValueStack* state) {
    bytecode::Execution execution(state);
    return execution.Run();
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060e9d0, nfs::lua::BytecodeExecution::Run);
NFS_DIAGNOSTIC_CODE(0x0060e9d0, nfs::lua::BytecodeExecution::Run);
