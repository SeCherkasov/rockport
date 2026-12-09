#include "game/lua/vm/bytecode_execution_detail.h"
#include "game/lua/state/call_preparation.h"
#include "game/lua/state/call_returns.h"

namespace nfs::lua::bytecode {

Transition Execution::Call(const Operands& operands) {
    const Instruction instruction = operands.instruction;
    Byte* const function = operands.destination;
    if (instruction.B() != 0) {
        Values().top = function + instruction.B() * 8u;
    }
    const int wanted = static_cast<int>(instruction.C()) - 1;
    Byte* const first = reinterpret_cast<Byte*>(CallPreparation::Open(
        Stack(), reinterpret_cast<Value*>(function)));
    if (first != nullptr) {
        if (first > Values().top) {
            // A native function yielded; its preceding Lua frame resumes here.
            (Values().current - 1)->savedPC = pc_;
            (Values().current - 1)->status = 8;
            return Transition::Yield;
        }
        CallReturns::FinishCall(Stack(), wanted, reinterpret_cast<Value*>(first));
        if (wanted >= 0) Values().top = Values().current->top;
        return Transition::Continue;
    }

    Frame* const frame = Values().current;
    if (instruction.Opcode() == 25) {
        (frame - 1)->savedPC = pc_;
        (Values().current - 1)->status = 0xc;
        return Transition::EnterCall;
    }

    // Tail calls slide the new frame's values onto its predecessor. Closing
    // upvalues can call out, so the copy bound and current frame stay fresh.
    Byte* const down = (frame - 1)->base;
    Byte* const source = down + instruction.A() * 8u;
    if (Values().openUpvalues != nullptr) CloseAbove(state_, down);
    unsigned moved = 0;
    while (source + moved * 8u < Values().top) {
        CopyValue(down + moved * 8u - 8, source + moved * 8u);
        ++moved;
    }
    Frame* const previous = Values().current - 1;
    Byte* const top = down + moved * 8u;
    Values().top = top;
    previous->top = top;
    (Values().current - 1)->savedPC = Values().current->savedPC;
    Frame* const tailFrame = Values().current - 1;
    tailFrame->tailCalls = tailFrame->tailCalls + 1u;
    (Values().current - 1)->status = 8;
    Values().current = Values().current - 1;
    Values().base = Values().current->base;
    return Transition::EnterCall;
}

Transition Execution::Return(const Operands& operands, Value*& firstResult) {
    Frame* const previous = Values().current - 1;
    Byte* const first = operands.destination;
    if (operands.instruction.B() != 0) {
        Values().top = first + operands.instruction.B() * 8u - 8;
    }
    CloseValues(operands.base, true);
    Values().current->status = 8;
    StoreWord(Values().current, 0xc, static_cast<const unsigned*>(pc_));
    if ((previous->status & 4u) == 0) {
        firstResult = reinterpret_cast<Value*>(first);
        return Transition::Return;
    }
    const Instruction call(previous->savedPC[-1]);
    const int wanted = static_cast<int>(call.C()) - 1;
    CallReturns::FinishCall(Stack(), wanted, reinterpret_cast<Value*>(first));
    if (wanted >= 0) Values().top = Values().current->top;
    return Transition::ResumeFrame;
}

void Execution::CloseValues(Byte* level, bool returning) {
    Upvalue* node = Values().openUpvalues;
    while (node != nullptr) {
        Value* const value = node->value;
        if (reinterpret_cast<Byte*>(value) < level) break;
        CopyValue(reinterpret_cast<Byte*>(const_cast<Value*>(&node->closed)),
                  reinterpret_cast<Byte*>(value));
        if (returning) {
            node->value = const_cast<Value*>(&node->closed);
            node = node->next;
            Values().openUpvalues = node;
        } else {
            Upvalue* const next = node->next;
            node->value = const_cast<Value*>(&node->closed);
            Values().openUpvalues = next;
            node = next;
        }
    }
}

}  // namespace nfs::lua::bytecode
