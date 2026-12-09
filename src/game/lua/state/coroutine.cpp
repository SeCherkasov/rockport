#include "game/lua/state/coroutine_detail.h"
#include "game/lua/state/protected_calls.h"
#include "game/lua/state/call_execution.h"
#include "game/lua/state/call_frame_storage.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/memory/upvalue.h"
#include "game/lua/strings/interned_string.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {

namespace {
using namespace coroutine;

int __attribute__((noipa)) YieldIncoming(Incoming* incoming) {
    ValueStack* state = reinterpret_cast<ValueStack*>(incoming->stateOrFrame);
    const unsigned short depth = View(state).callDepth;
    Frame* frame = View(state).current;
    asm volatile("" : "+r"(state), "+r"(frame) :: "memory");
    incoming->stateOrFrame = Bits(frame);
    if (depth != 0) {
        RuntimeError::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A4368)));
    }
    if ((*reinterpret_cast<volatile unsigned char*>(&frame->status) & 1u) != 0) {
        const unsigned char previous = *Offset(reinterpret_cast<volatile unsigned char*>(frame), 0xfffffff0u);
        if ((previous & 1u) != 0) {
            RuntimeError::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A434C)));
        }
        const int count = incoming->count;
        const unsigned bytes = static_cast<unsigned>(count) * 8u;
        Value* const top = View(state).top;
        Value* const base = View(state).base;
        if (Bits(Offset(top, 0u - bytes)) > Bits(base)) {
            unsigned sourceOffset = 0u - bytes;
            for (int index = 0; index < count; ++index, sourceOffset += 8u) {
                Value* const from = Offset(View(state).top, sourceOffset);
                Value* const to = Offset(View(state).base, static_cast<unsigned>(index) * 8u);
                const unsigned kind = static_cast<volatile Value*>(from)->kind;
                static_cast<volatile Value*>(to)->kind = kind;
                const unsigned payload = static_cast<volatile Value*>(from)->payload;
                static_cast<volatile Value*>(to)->payload = payload;
            }
            if (count > 0) {
                // The copy loop reused the saved register; native reloads this cell.
                frame = reinterpret_cast<Frame*>(incoming->stateOrFrame);
            }
            View(state).top = Offset(View(state).base, bytes);
        }
    }
    frame->status = frame->status | 0x10u;
    return -1;
}

void __attribute__((noipa, optimize("no-omit-frame-pointer")))
CloseAfterReset(ValueStack* state, Value* base) {
    asm volatile("pushl %2\n\tpushl %1\n\t"
                 "movl %1,%%eax\n\tmovl %2,%%edx\n\t"
                 "movl %%edx,0xc(%%eax)\n\tmovw $0,0x2e(%%eax)\n\t"
                 "call %P0\n\tadd $8,%%esp"
                 :: "i"(&OpenUpvalues::CloseAbove), "m"(state), "m"(base)
                 : "eax", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int __attribute__((noipa)) ResumeIncoming(Incoming* incoming) {
    ValueStack* state = reinterpret_cast<ValueStack*>(incoming->stateOrFrame);
    asm volatile("" : "+r"(state), "+r"(incoming) :: "memory");
    Frame* const frame = View(state).current;
    if (frame == View(state).first) {
        Value* const top = View(state).top;
        Value* const base = View(state).base;
        const int available = Signed(Bits(top) - Bits(base)) >> 3;
        if (incoming->count >= available) {
            return Coroutine::ReportResumeError(state,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A46A4)));
        }
    } else if ((*reinterpret_cast<volatile unsigned char*>(&frame->status) & 0x10u) == 0) {
        return Coroutine::ReportResumeError(state,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A467C)));
    }
    const unsigned char allowHook = View(state).allowHook;
    const int status = ProtectedCalls::Run(state,
        reinterpret_cast<ProtectedCalls::Callback*>(&CallExecution::Resume),
        const_cast<int*>(&incoming->count));
    if (status != 0) {
        Frame* const first = View(state).first;
        View(state).current = first;
        Value* const base = first->base;
        CloseAfterReset(state, base);
        RuntimeError::SetObject(status, View(state).base, state);
        View(state).allowHook = allowHook;
        ProtectedCalls::RestoreStackLimit(state);
    }
    return status;
}

int __attribute__((noipa, optimize("no-omit-frame-pointer")))
InternResumeMessage(ValueStack* state, const char* message, unsigned length, Value* slot) {
    int remaining;
    asm volatile("pushl %4\n\tpushl %3\n\tpushl %2\n\tcall %P1\n\t"
                 "movl %5,%%edx\n\tmovl %%eax,4(%%edx)\n\t"
                 "movl %2,%%edx\n\tmovl 0x18(%%edx),%%eax\n\t"
                 "subl 8(%%edx),%%eax\n\tadd $12,%%esp"
                 : "=a"(remaining)
                 : "i"(&InternedString::Intern), "m"(state), "m"(message), "m"(length), "m"(slot)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return remaining;
}
}  // namespace

int __attribute__((naked, noipa)) Coroutine::Yield(ValueStack*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&YieldIncoming) : "memory");
}
int __attribute__((naked, noipa)) Coroutine::Resume(ValueStack*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&ResumeIncoming) : "memory");
}

int Coroutine::ReportResumeError(ValueStack* state, const char* message) {
    Value* const slot = View(state).current->base;
    View(state).top = slot;
    static_cast<volatile Value*>(slot)->kind = 4;
    unsigned length = 0;
    while (message[length] != '\0') ++length;
    const int remaining = InternResumeMessage(state, message, length, slot);
    if (remaining <= 8) CallFrameStorage::GrowValues(state, 1);
    View(state).top = Offset(View(state).top, 8);
    return 1;
}
}  // namespace nfs::lua
