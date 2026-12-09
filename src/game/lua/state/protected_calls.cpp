#include "game/lua/state/protected_calls_detail.h"
#include "game/lua/state/call_frame_storage.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/memory/upvalue.h"

namespace nfs::lua {
namespace {
using namespace protected_calls;

// Handler publication occurs with all three raw callback arguments pending.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
RunWithHandler(ValueStack* state, ProtectedCalls::Callback* callback,
               void* data, Incoming* incoming) {
    int status;
    asm volatile("pushl %4\n\tmovl %5,%%eax\n\tmovl 16(%%eax),%%edx\n\t"
                 "pushl %3\n\tpushl %2\n\tmovl %2,%%eax\n\t"
                 "movl %%edx,0x54(%%eax)\n\tcall %P1\n\tadd $12,%%esp"
                 : "=a"(status)
                 : "i"(&ProtectedCalls::Run), "m"(state), "m"(callback),
                   "m"(data), "m"(incoming)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}

int __attribute__((noipa)) CallIncoming(Incoming* incoming) {
    ValueStack* state = reinterpret_cast<ValueStack*>(incoming->stateOrHook);
    const unsigned short depth = View(state).callDepth;
    const unsigned char allowHook = View(state).allowHook;
    Frame* const first = View(state).first;
    Frame* const current = View(state).current;
    const int errorFunction = View(state).errorFunction;
    void* const data = incoming->data;
    asm volatile("" : "+r"(state) :: "memory");
    // Native reuses the low byte of the actual state argument for allowHook.
    *reinterpret_cast<volatile unsigned char*>(&incoming->stateOrHook) = allowHook;
    ProtectedCalls::Callback* const callback = incoming->callback;
    const unsigned frameOffset = Bits(current) - Bits(first);
    const int status = RunWithHandler(state, callback, data, incoming);
    if (status != 0) {
        Value* const values = View(state).values;
        const unsigned oldTop = static_cast<unsigned>(incoming->oldTop);
        Value* const destination = Offset(values, oldTop);
        OpenUpvalues::CloseAbove(state, destination);
        RuntimeError::SetObject(status, destination, state);
        Frame* const restored = Offset(View(state).first, frameOffset);
        View(state).callDepth = depth;
        const unsigned char hook =
            *reinterpret_cast<volatile unsigned char*>(&incoming->stateOrHook);
        View(state).current = restored;
        View(state).base = restored->base;
        View(state).allowHook = hook;
        ProtectedCalls::RestoreStackLimit(state);
    }
    View(state).errorFunction = errorFunction;
    return status;
}
}  // namespace

// The native jump buffer must save this exact frame, including its resume PC.
// A C++ setjmp wrapper would save a different frame and change nonlocal return.
int __attribute__((naked, noipa)) ProtectedCalls::Run(ValueStack*, Callback*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsubl $0x48,%%esp\n\t"
        "movl 8(%%ebp),%%eax\n\tmovl 0x50(%%eax),%%ecx\n\t"
        "leal -0x48(%%ebp),%%edx\n\tpushl %%esi\n\t.cfi_offset 6,-84\n\t"
        "movl %%edx,0x50(%%eax)\n\tleal -0x44(%%ebp),%%eax\n\t"
        "pushl $0\n\tpushl %%eax\n\tmovl $0,-4(%%ebp)\n\t"
        "movl %%ecx,-0x48(%%ebp)\n\t"
        "call %P0\n\t"
        "addl $8,%%esp\n\ttestl %%eax,%%eax\n\tjne 1f\n\t"
        "movl 16(%%ebp),%%ecx\n\tmovl 8(%%ebp),%%esi\n\t"
        "pushl %%ecx\n\tpushl %%esi\n\tcall *12(%%ebp)\n\t"
        "movl -0x48(%%ebp),%%edx\n\tmovl -4(%%ebp),%%eax\n\t"
        "addl $8,%%esp\n\tmovl %%edx,0x50(%%esi)\n\t.cfi_remember_state\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        ".cfi_restore_state\n1:\n\t"
        "movl 8(%%ebp),%%eax\n\tmovl -0x48(%%ebp),%%ecx\n\t"
        "movl %%ecx,0x50(%%eax)\n\tmovl -4(%%ebp),%%eax\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        :: "i"(&platform::CaptureJumpContext) : "eax", "ecx", "edx", "cc", "memory");
}

int __attribute__((naked, noipa)) ProtectedCalls::Call(ValueStack*, Callback*, void*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallIncoming) : "memory");
}

void ProtectedCalls::RestoreStackLimit(ValueStack* state) {
    const unsigned short capacity = View(state).frameCapacity;
    const unsigned count = View(state).valueCount;
    Value* const values = View(state).values;
    View(state).limit = Offset(values, count * 8u - 8u);
    if (capacity > 0x1000u) {
        Frame* const first = View(state).first;
        Frame* const current = View(state).current;
        const int difference = Signed(Bits(current) - Bits(first));
        const int used = difference / 24 + 1;
        if (used < 0x1000) CallFrameStorage::ResizeFrames(state, 0x1000);
    }
}
}  // namespace nfs::lua
