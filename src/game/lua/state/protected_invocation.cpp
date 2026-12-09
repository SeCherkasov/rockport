#include "game/lua/state/protected_invocation_detail.h"
#include "game/lua/state/protected_calls.h"
#include "game/lua/state/call_execution.h"
#include "game/lua/state/call_frame_storage.h"
#include "game/lua/memory/closure.h"

namespace nfs::lua {
namespace {
using namespace protected_invocation;

// The result word is published after the protected call's five-word packet.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
RunStackRecord(ValueStack* state, CallIncoming* incoming, Value* function,
               int handler, StackCall* record) {
    int status;
    asm volatile("pushl %6\n\tmovl 0x1c(%%esi),%%ecx\n\t"
                 "movl %4,%%eax\n\tmovl 8(%%eax),%%edx\n\t"
                 "movl %5,%%eax\n\tmovl %%eax,(%%edi)\n\tsubl %%ecx,%%eax\n\t"
                 "pushl %%eax\n\tpushl %%edi\n\tpushl $%c3\n\tpushl %%esi\n\t"
                 "movl %%edx,4(%%edi)\n\tcall %P1\n\tadd $20,%%esp"
                 : "=a"(status)
                 : "i"(&ProtectedCalls::Call), "S"(state),
                   "i"(&ProtectedInvocation::InvokeStack), "m"(incoming),
                   "m"(function), "m"(handler), "D"(record)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}

int __attribute__((noipa)) CallArguments(CallIncoming* incoming) {
    const int handler = incoming->handler;
    ValueStack* state = incoming->state;
    asm volatile("" : "+r"(state) :: "memory");
    int handlerOffset = 0;
    if (handler != 0) {
        Value* const slot = handler > 0
            ? Offset(View(state).base, static_cast<unsigned>(handler) * 8u - 8u)
            : state->PseudoIndex(handler);
        handlerOffset = Signed(Bits(slot) - Bits(View(state).values));
    }
    const unsigned arguments = static_cast<unsigned>(incoming->arguments);
    Value* const function = Offset(View(state).top, 0u - (arguments * 8u + 8u));
    StackCall record;
    return RunStackRecord(state, incoming, function, handlerOffset, &record);
}

void __attribute__((noipa)) InvokeStackArguments(CallbackIncoming* incoming) {
    auto* const record = static_cast<StackCall*>(incoming->record);
    const int results = record->results;
    Value* const function = record->function;
    ValueStack* const state = incoming->state;
    CallExecution::Call(state, function, results);
}

// Creation retains its outgoing words through closure and stack publication.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
CreateHostAndPublish(ValueStack* state, CallbackIncoming* incoming, HostCall** saved) {
    int remaining;
    HostCall* record;
    asm volatile("pushl $0\n\tpushl %%esi\n\tcall %P2\n\t"
                 "movl %4,%%edx\n\tmovl 4(%%edx),%%edi\n\tmovl (%%edi),%%ecx\n\t"
                 "movl %%ecx,0xc(%%eax)\n\tmovl 8(%%esi),%%ecx\n\t"
                 "movl $6,(%%ecx)\n\tmovl %%eax,4(%%ecx)\n\t"
                 "movl 0x18(%%esi),%%eax\n\tsubl 8(%%esi),%%eax\n\tadd $8,%%esp"
                 : "=a"(remaining), "=D"(record)
                 : "i"(&NativeClosure::Create), "S"(state), "m"(incoming)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    *saved = record;
    return remaining;
}

void __attribute__((noipa)) InvokeHostArguments(CallbackIncoming* incoming) {
    ValueStack* state = incoming->state;
    asm volatile("" : "+r"(state) :: "memory");
    HostCall* record;
    if (CreateHostAndPublish(state, incoming, &record) <= 8)
        CallFrameStorage::GrowValues(state, 1);
    Value* const argument = Offset(View(state).top, 8);
    View(state).top = argument;
    static_cast<volatile Value*>(argument)->kind = 2;
    void* const data = record->data;
    static_cast<volatile Value*>(argument)->payload = Bits(data);
    const unsigned limit = Bits(View(state).limit);
    const int remaining = Signed(limit - Bits(View(state).top));
    if (remaining <= 8) CallFrameStorage::GrowValues(state, 1);
    Value* const top = Offset(View(state).top, 8);
    View(state).top = top;
    CallExecution::Call(state, Offset(top, 0xfffffff0u), 0);
}

int __attribute__((noipa)) CallHostArguments(HostIncoming* incoming) {
    void* const function = incoming->function;
    void* const data = incoming->data;
    HostCall record;
    record.function = function;
    ValueStack* const state = incoming->state;
    Value* const top = View(state).top;
    record.data = data;
    Value* const values = View(state).values;
    const int savedTop = Signed(Bits(top) - Bits(values));
    return ProtectedCalls::Call(state, &ProtectedInvocation::InvokeHost,
                                &record, savedTop, 0);
}
}  // namespace

int __attribute__((naked, noipa)) ProtectedInvocation::Call(ValueStack*, int, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallArguments) : "memory");
}
int __attribute__((naked, noipa)) ProtectedInvocation::CallHost(ValueStack*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CallHostArguments) : "memory");
}
void __attribute__((naked, noipa)) ProtectedInvocation::InvokeStack(ValueStack*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&InvokeStackArguments) : "memory");
}
void __attribute__((naked, noipa)) ProtectedInvocation::InvokeHost(ValueStack*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&InvokeHostArguments) : "memory");
}
}  // namespace nfs::lua
