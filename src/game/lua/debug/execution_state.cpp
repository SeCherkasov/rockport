#include "game/lua/debug/execution_state.h"
#include "game/lua/memory/function_prototype.h"

namespace nfs::lua {
namespace {

template <class T>
T Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}
template <class T>
void Write(void* object, unsigned offset, T value) {
    *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset) = value;
}
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

void RestoreCursor(CallFrame* frame, unsigned flags) {
    if ((flags & 1u) == 0 && (flags & 2u) != 0) {
        const void* const saved = Read<const void*>(frame, 0x10);
        const unsigned cursor = Read<unsigned>(saved, 0);
        Write(frame, 0x0c, cursor);
    }
}

struct InstructionPosition {
    const FunctionPrototype* prototype;
    int index;
};

InstructionPosition ResolvePosition(CallFrame* frame) {
    const unsigned flags = frame->state;
    if ((flags & 1u) != 0) return {nullptr, -1};
    RestoreCursor(frame, flags);
    // Cursor restoration precedes the frame/closure/prototype reads.
    const Value* const base = frame->base;
    const void* const closure = Read<const void*>(base, 0xfffffffcu);
    const auto* const prototype = Read<const FunctionPrototype*>(closure, 0x0c);
    const unsigned cursor = Read<unsigned>(frame, 0x0c);
    const unsigned first = Bits(prototype->instructions);
    const int shifted = Signed(cursor - first) >> 2;
    const int index = Signed(static_cast<unsigned>(shifted) - 1u);
    return {prototype, index};
}

struct __attribute__((may_alias)) HookArguments {
    ValueStack* volatile state;
    void* volatile handler;
    int volatile mask;
    int volatile period;
};
static_assert(sizeof(HookArguments) == 16);
static_assert(offsetof(HookArguments, handler) == 4);
static_assert(offsetof(HookArguments, mask) == 8);
static_assert(offsetof(HookArguments, period) == 12);

int __attribute__((noipa)) SetHookIncoming(HookArguments* incoming) {
    void* handler = incoming->handler;
    int mask = 0;
    if (handler != nullptr) mask = incoming->mask;
    if (mask == 0) handler = nullptr;
    ValueStack* const state = incoming->state;
    Write(state, 0x3c, handler);
    // The handler publication may overlap the original period argument cell.
    const int period = incoming->period;
    Write(state, 0x34, period);
    Write(state, 0x38, period);
    Write(state, 0x30, static_cast<unsigned char>(mask));
    Write(state, 0x32, static_cast<unsigned char>(0));
    return 1;
}

}  // namespace

int DebugExecution::InstructionIndex(CallFrame* frame) {
    return ResolvePosition(frame).index;
}

int DebugExecution::CurrentLine(CallFrame* frame) {
    const InstructionPosition position = ResolvePosition(frame);
    if (position.index < 0) return -1;
    const int* const lines = position.prototype->lineNumbers;
    if (lines == nullptr) return 0;
    return Read<int>(lines, static_cast<unsigned>(position.index) * 4u);
}

void DebugExecution::InitializeHookPositions(ValueStack* state) {
    const auto& storage = *reinterpret_cast<const ThreadStorage*>(state);
    unsigned record = Bits(storage.current);
    if (record != Bits(storage.frames)) {
        do {
            auto* const frame = reinterpret_cast<CallFrame*>(record);
            RestoreCursor(frame, frame->state);
            const unsigned oldest = Bits(storage.frames);
            record -= sizeof(CallFrame);
            if (record == oldest) break;
        } while (true);
    }
    Write(state, 0x32, static_cast<unsigned char>(1));
}

int __attribute__((naked, noipa)) DebugExecution::SetHook(
    ValueStack*, void*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SetHookIncoming) : "memory");
}

unsigned DebugExecution::HookMask(const ValueStack* state) {
    return Read<unsigned char>(state, 0x30);
}

}  // namespace nfs::lua
