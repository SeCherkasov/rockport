#include "game/lua/state/call_frame_storage.h"
#include "game/lua/state/call_returns.h"
#include "core/opaque.h"

namespace nfs::lua {

namespace {
struct __attribute__((may_alias)) HookState {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    unsigned unk_10;
    ReturnFrame* volatile current;
    Value* volatile limit;
    Value* volatile stack;
    unsigned char unk_20[8];
    ReturnFrame* volatile firstFrame;
    unsigned char unk_2c[4];
    unsigned char volatile hookMask;
    unsigned char volatile allowHook;
    unsigned char unk_32[0xa];
    DebugHook volatile hook;
};
static_assert(offsetof(HookState, top) == 8);
static_assert(offsetof(HookState, base) == 0xc);
static_assert(offsetof(HookState, current) == 0x14);
static_assert(offsetof(HookState, limit) == 0x18);
static_assert(offsetof(HookState, stack) == 0x1c);
static_assert(offsetof(HookState, firstFrame) == 0x28);
static_assert(offsetof(HookState, hookMask) == 0x30);
static_assert(offsetof(HookState, allowHook) == 0x31);
static_assert(offsetof(HookState, hook) == 0x3c);

struct __attribute__((may_alias)) HookArguments {
    unsigned volatile stateOrHook;
    int volatile event;
    int volatile line;
};
struct __attribute__((may_alias)) ReturnArguments {
    ValueStack* volatile state;
    int volatile wanted;
    Value* volatile first;
};
static_assert(sizeof(HookArguments) == 12);
static_assert(offsetof(HookArguments, line) == 8);
static_assert(sizeof(ReturnArguments) == 12);
static_assert(offsetof(ReturnArguments, wanted) == 4);
static_assert(offsetof(ReturnArguments, first) == 8);

volatile HookState& State(ValueStack* state) {
    return *reinterpret_cast<volatile HookState*>(Opaque(state));
}
Value* Offset(Value* base, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(base) + bytes);
}
unsigned Distance(const void* end, const void* begin) {
    return reinterpret_cast<unsigned>(end) - reinterpret_cast<unsigned>(begin);
}

// The record word is pending before frame->top is published. The state word
// is then pending before allowHook is cleared; the target is read last from
// the real incoming state cell, which may alias either publication.
void __attribute__((naked, noipa)) CallHookPacket(
    ValueStack*, HookRecord*, ReturnFrame*, Value*, unsigned volatile*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "mov 12(%%esp),%%esi\n\tmov 16(%%esp),%%ecx\n\t"
                 "mov 20(%%esp),%%edx\n\tmov 24(%%esp),%%eax\n\t"
                 "mov 28(%%esp),%%edi\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%eax,4(%%edx)\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movb $0,0x31(%%esi)\n\tcall *(%%edi)\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 ::: "memory");
}

// All three hook words precede the tail-count publication in the native loop.
void __attribute__((naked, noipa)) TailHookPacket(ValueStack*, ReturnFrame*, unsigned) {
    asm volatile("mov 4(%%esp),%%edx\n\tmov 8(%%esp),%%ecx\n\t"
                 "mov 12(%%esp),%%eax\n\t"
                 "push $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $4\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%eax,0x14(%%ecx)\n\tcall %P0\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 :: "i"(&CallReturns::InvokeHook) : "memory");
}

void __attribute__((noipa)) InvokeIncoming(HookArguments* arguments) {
    ValueStack* const state = reinterpret_cast<ValueStack*>(arguments->stateOrHook);
    volatile HookState& values = State(state);
    const DebugHook hook = values.hook;
    arguments->stateOrHook = reinterpret_cast<unsigned>(hook);
    if (hook == nullptr || values.allowHook == 0) return;

    Value* const stack = values.stack;
    ReturnFrame* const frame = values.current;
    const int line = arguments->line;
    Value* const top = values.top;
    Value* const frameTop = frame->top;
    const unsigned topOffset = Distance(top, stack);
    const unsigned frameTopOffset = Distance(frameTop, stack);
    const int event = arguments->event;
    volatile HookRecord record;
    record.event = event;
    record.line = line;
    if (event == 4) {
        record.frameIndex = 0;
    } else {
        const unsigned frameBytes = Distance(frame, values.firstFrame);
        record.frameIndex = __builtin_bit_cast(int, frameBytes) / 24;
    }
    const unsigned available = Distance(values.limit, top);
    if (__builtin_bit_cast(int, available) <= 0xa0) CallFrameStorage::GrowValues(state, 20);

    Value* const hookTop = Offset(values.top, 0xa0);
    ReturnFrame* const hookFrame = values.current;
    CallHookPacket(state, const_cast<HookRecord*>(&record), hookFrame, hookTop,
                   &arguments->stateOrHook);

    // Both reloads precede allowHook=1; the frame-top store can also alias stack.
    Value* const stackAfterHook = values.stack;
    ReturnFrame* const frameAfterHook = values.current;
    Value* const restoredFrameTop = Offset(stackAfterHook, frameTopOffset);
    values.allowHook = 1;
    frameAfterHook->top = restoredFrameTop;
    Value* const freshStack = values.stack;
    values.top = Offset(freshStack, topOffset);
}

void __attribute__((noipa)) FinishIncoming(ReturnArguments* arguments) {
    ValueStack* const state = arguments->state;
    volatile HookState& values = State(state);
    const bool hooks = (values.hookMask & 2u) != 0;
    Value* first = arguments->first;
    if (hooks) first = CallReturns::RunReturnHooks(state, first);

    ReturnFrame* const previous = reinterpret_cast<ReturnFrame*>(
        reinterpret_cast<unsigned>(values.current) - 0x18u);
    Value* result = Offset(values.base, 0u - 8u);
    unsigned remaining = static_cast<unsigned>(arguments->wanted);
    values.current = previous;
    Value* const previousBase = previous->base;
    values.base = previousBase;
    if (remaining != 0) {
        while (reinterpret_cast<unsigned>(first) <
               reinterpret_cast<unsigned>(values.top)) {
            volatile Value* const destination = result;
            volatile const Value* const source = first;
            destination->kind = source->kind;
            const unsigned payload = source->payload;
            first = Offset(first, 8u);
            result = Offset(result, 8u);
            --remaining;
            destination->payload = payload;
            if (remaining == 0) break;
        }
        while (__builtin_bit_cast(int, remaining) > 0) {
            static_cast<volatile Value*>(result)->kind = 0;
            result = Offset(result, 8u);
            --remaining;
        }
    }
    values.top = result;
}
}  // namespace

void __attribute__((naked, noipa)) CallReturns::InvokeHook(ValueStack*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&InvokeIncoming) : "memory");
}

Value* CallReturns::RunReturnHooks(ValueStack* state, Value* first) {
    volatile HookState& values = State(state);
    unsigned offset = Distance(first, values.stack);
    // Capture the stack-relative result before callbacks can modify the call frame.
    asm volatile("" : "+r"(offset) : : "memory");
    InvokeHook(state, 1, -1);
    ReturnFrame* const current = values.current;
    const auto* const status = reinterpret_cast<volatile const unsigned char*>(&current->status);
    if ((*status & 1u) == 0) {
        unsigned count = current->tailCalls;
        while (count != 0) {
            ReturnFrame* const frame = values.current;
            const unsigned next = frame->tailCalls - 1u;
            TailHookPacket(state, frame, next);
            ReturnFrame* const freshFrame = values.current;
            count = freshFrame->tailCalls;
        }
        ReturnFrame* const finalFrame = values.current;
        finalFrame->tailCalls = finalFrame->tailCalls - 1u;
    }
    Value* const stack = values.stack;
    return Offset(stack, offset);
}

void __attribute__((naked, noipa)) CallReturns::FinishCall(ValueStack*, int, Value*) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&FinishIncoming) : "memory");
}

}  // namespace nfs::lua
