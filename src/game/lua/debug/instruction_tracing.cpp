#include "game/lua/debug/instruction_tracing.h"
#include "game/lua/debug/execution_state.h"
#include "game/lua/memory/closure.h"
#include "game/lua/memory/function_prototype.h"
#include "game/lua/state/call_returns.h"

namespace nfs::lua {
namespace {
// These are borrowed execution fields, not a second state/frame allocation.
struct __attribute__((may_alias)) TraceFrame {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile status;
    const unsigned* volatile savedPC;
    const unsigned* volatile* volatile activePC;
    unsigned volatile tailCalls;
};
struct __attribute__((may_alias)) TraceState {
    unsigned char unknown00[0x14];
    TraceFrame* volatile current;
    unsigned char unknown18[0x18];
    volatile unsigned char hookMask;
    unsigned char unknown31;
    volatile unsigned char positionsInitialized;
    unsigned char unknown33;
    volatile int hookPeriod;
    volatile int hookCount;
};
static_assert(sizeof(TraceFrame) == sizeof(CallFrame));
static_assert(offsetof(TraceFrame, savedPC) == 0x0c);
static_assert(offsetof(TraceFrame, activePC) == 0x10);
static_assert(offsetof(TraceState, current) == 0x14);
static_assert(offsetof(TraceState, hookMask) == 0x30);
static_assert(offsetof(TraceState, positionsInitialized) == 0x32);
static_assert(offsetof(TraceState, hookPeriod) == 0x34);
static_assert(offsetof(TraceState, hookCount) == 0x38);

TraceState& View(ValueStack* state) { return *reinterpret_cast<TraceState*>(state); }
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int InstructionIndex(FunctionPrototype* prototype, const unsigned* pc) {
    const unsigned distance = Bits(pc) - Bits(prototype->instructions);
    const int words = __builtin_bit_cast(int, distance) >> 2;
    return __builtin_bit_cast(int, static_cast<unsigned>(words) - 1u);
}
int LineAt(FunctionPrototype* prototype, const unsigned* pc, const int* lines) {
    const unsigned index = static_cast<unsigned>(InstructionIndex(prototype, pc));
    return *reinterpret_cast<const volatile int*>(Bits(lines) + index * 4u);
}
int SavedLine(FunctionPrototype* prototype, const unsigned* pc) {
    const int* const lines = prototype->lineNumbers;
    return lines == nullptr ? 0 : LineAt(prototype, pc, lines);
}
FunctionPrototype* PrototypeOf(TraceFrame* frame) {
    Value* const base = frame->base;
    const auto* const function = reinterpret_cast<const volatile Value*>(Bits(base) - sizeof(Value));
    auto* const closure = reinterpret_cast<LuaClosure*>(function->payload);
    return closure->prototype;
}
}  // namespace

void __attribute__((noipa)) InstructionTracing::Trace(ValueStack* state) {
    auto& view = View(state);
    const unsigned mask = view.hookMask;
    if ((mask & 8u) != 0u && view.hookCount == 0) {
        const int period = view.hookPeriod;
        view.hookCount = period;
        CallReturns::InvokeHook(state, 3, -1);
        return;
    }
    if ((mask & 4u) != 0u) TraceLine(state);
}

void InstructionTracing::TraceLine(ValueStack* state) {
    TraceFrame* frame = View(state).current;
    FunctionPrototype* const prototype = PrototypeOf(frame);
    const int* const lines = prototype->lineNumbers;
    // A missing line table skips the active-PC read on this initial path.
    const int line = lines == nullptr ? 0 : LineAt(prototype, *frame->activePC, lines);
    if (View(state).positionsInitialized == 0u) {
        DebugExecution::InitializeHookPositions(state);
        return;
    }

    const unsigned* volatile* const current = frame->activePC;
    const unsigned* const pc = *current;
    if (InstructionIndex(prototype, pc) == 0) frame->savedPC = pc;
    const unsigned* const saved = frame->savedPC;
    // The current cursor is read again after savedPC may alias its cell.
    if (Bits(*current) <= Bits(saved) || line != SavedLine(prototype, saved)) {
        CallReturns::InvokeHook(state, 2, line);
        frame = View(state).current;
    }
    frame->savedPC = *frame->activePC;
}

}  // namespace nfs::lua
