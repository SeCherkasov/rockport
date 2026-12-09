#include "game/lua/state/call_execution_detail.h"
#include "game/lua/state/call_preparation.h"
#include "game/lua/state/call_returns.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/vm/bytecode_execution.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
using namespace call_execution;

void EnterCall(State& values, ValueStack* state) {
    values.callDepth = static_cast<unsigned short>(values.callDepth + 1u);
    const unsigned depth = values.callDepth;
    if (depth == 200u) {
        RuntimeError::Format(state,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A4314)));
    }
    if (depth >= 225u) RuntimeError::Throw(state, 5);
}

void __attribute__((noipa)) CallIncoming(IncomingCall* incoming) {
    ValueStack* state = incoming->state;
    asm volatile("" : "+r"(state), "+r"(incoming) :: "memory");
    State& values = View(state);
    EnterCall(values, state);
    Value* first = CallPreparation::Open(state, incoming->function);
    if (first == nullptr) first = BytecodeExecution::Run(state);
    const int wanted = incoming->wanted;
    CallReturns::FinishCall(state, wanted, first);
    values.callDepth = static_cast<unsigned short>(values.callDepth - 1u);
}

void FinishYieldedNative(ValueStack* state, Frame* frame, int count) {
    const unsigned* const pc = Offset(frame, 0xffffffe8u)->savedPC;
    const int wanted = static_cast<int>((pc[-1] >> 6) & 0x1ffu) - 1;
    Value* const first = Offset(View(state).top, 0u - static_cast<unsigned>(count) * 8u);
    CallReturns::FinishCall(state, wanted, first);
    if (wanted >= 0) View(state).top = View(state).current->top;
}

void __attribute__((noipa)) ResumeHeld(ValueStack* state, int count) {
    State& values = View(state);
    Frame* const frame = values.current;
    if (frame == values.first) {
        CallPreparation::Open(state,
            Offset(values.top, 0u - (static_cast<unsigned>(count) * 8u + 8u)));
    } else {
        const unsigned flags = frame->status;
        if ((flags & 1u) != 0) {
            FinishYieldedNative(state, frame, count);
        } else {
            frame->status = flags & ~0x10u;
        }
    }
    Value* const first = BytecodeExecution::Run(state);
    if (first != nullptr) CallReturns::FinishCall(state, -1, first);
}
}  // namespace

void __attribute__((naked, noipa)) CallExecution::Call(ValueStack*, Value*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallIncoming) : "memory");
}

void __attribute__((optimize("no-optimize-sibling-calls")))
CallExecution::Resume(ValueStack* state, void* arguments) {
    int count = *static_cast<const volatile int*>(arguments);
    asm volatile("" : "+r"(state), "+r"(count) :: "memory");
    ResumeHeld(state, count);
}
}  // namespace nfs::lua
