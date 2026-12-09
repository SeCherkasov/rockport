#include "game/lua/state/metamethod_invocation.h"
#include "game/lua/state/call_preparation_detail.h"
#include "game/lua/state/call_returns.h"
#include "game/lua/errors/runtime_error.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
using namespace call_preparation;

void EnsureFrame(ValueStack* state) {
    State& values = View(state);
    PreparedFrame* const next = Offset(values.current, 0x18);
    if (next != values.end) return;
    const unsigned capacity = values.frameCapacity;
    if (capacity > 0x1000u) RuntimeError::Throw(state, 5);
    CallFrameStorage::ResizeFrames(state, static_cast<int>(capacity * 2));
    if (values.frameCapacity > 0x1000u) {
        RuntimeError::ArgumentFormat(state,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A3F1C)));
    }
}

void OpenLuaFrame(ValueStack* state, Value* function, Prototype* prototype,
                  unsigned saved) {
    State& values = View(state);
    if (prototype->varargs != 0) {
        CallPreparation::AdjustArguments(prototype->fixed, Offset(function, 8), state);
    }
    const unsigned slots = prototype->stackSlots;
    // This path reads top before limit, unlike the native-call path.
    Value* const top = values.top;
    Value* const limit = values.limit;
    if (Signed(Distance(limit, top)) <= static_cast<int>(slots * 8)) {
        CallFrameStorage::GrowValues(state, static_cast<int>(slots));
    }
    PreparedFrame* const frame = Offset(values.current, 0x18);
    Value* const stack = values.stack;
    values.current = frame;
    frame->base = Offset(stack, saved + 8);
    Value* const base = values.current->base;
    values.base = base;
    frame->top = Offset(base, prototype->stackSlots * 8u);
    const unsigned* const code = prototype->code;
    Value* heldLimit = frame->top;
    frame->savedPC = code;
    frame->tailCalls = 0;
    frame->status = 8;
    Value* cursor = values.top;
    while (Bits(cursor) < Bits(heldLimit)) {
        Cell(values.top).kind = 0;
        cursor = Offset(values.top, 8);
        values.top = cursor;
        heldLimit = frame->top;
    }
    values.top = frame->top;
}

// The state packet must exist before the late closure target read.
int __attribute__((naked, noipa)) InvokeNative(ValueStack*, Closure*) {
    asm volatile("mov 4(%%esp),%%eax\n\tmov 8(%%esp),%%edx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall *12(%%edx)\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret" ::: "memory");
}

Value* OpenNativeFrame(ValueStack* state, unsigned saved) {
    State& values = View(state);
    if (Available(values) <= 0xa0) CallFrameStorage::GrowValues(state, 20);
    PreparedFrame* const frame = Offset(values.current, 0x18);
    values.current = frame;
    frame->base = Offset(values.stack, saved + 8);
    Value* const base = values.current->base;
    Value* const top = values.top;
    values.base = base;
    frame->top = Offset(top, 0xa0);
    frame->status = 1;
    if ((values.hookMask & 1) != 0) CallReturns::InvokeHook(state, 0, -1);
    Value* const currentBase = values.base;
    auto* const closure = reinterpret_cast<Closure*>(Cell(Offset(currentBase, 0xfffffff8u)).payload);
    const int results = InvokeNative(state, closure);
    return Offset(values.top, 0u - static_cast<unsigned>(results) * 8u);
}

// Keep resolved arguments in a private call frame across frame-storage callbacks.
Value* __attribute__((noipa)) OpenResolvedFrame(ValueStack* state, Value* function,
                                                unsigned saved) {
    EnsureFrame(state);
    auto* const closure = reinterpret_cast<Closure*>(Cell(function).payload);
    if (closure->isNative != 0) return OpenNativeFrame(state, saved);
    OpenLuaFrame(state, function, closure->prototype, saved);
    return nullptr;
}
}  // namespace

Value* CallPreparation::Open(ValueStack* state, Value* function) {
    using namespace call_preparation;
    asm volatile("" : "+r"(state), "+r"(function) :: "memory");
    unsigned saved = Distance(function, View(state).stack);
    asm volatile("" : "+r"(saved) :: "memory");
    if (Cell(function).kind != 6) function = MetamethodInvocation::ResolveCallable(state, function);
    return OpenResolvedFrame(state, function, saved);
}
}  // namespace nfs::lua
