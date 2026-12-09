#include "game/lua/debug/variable_inspection.h"
#include "game/lua/memory/closure.h"
#include "game/lua/debug/debug_information.h"
#include "game/lua/state/call_frame_storage.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {

template <class T>
volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

void* Offset(const void* base, unsigned bytes) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + bytes);
}

// Only the stopped-frame instruction fields are added to the accepted prefix.
struct __attribute__((may_alias)) StoppedFrameState {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile flags;
    unsigned volatile savedInstruction;
    const unsigned volatile* volatile activeInstruction;
    unsigned char unk_14[4];
};
static_assert(sizeof(StoppedFrameState) == sizeof(CallFrame));
static_assert(offsetof(StoppedFrameState, flags) == 8);
static_assert(offsetof(StoppedFrameState, savedInstruction) == 0xc);
static_assert(offsetof(StoppedFrameState, activeInstruction) == 0x10);

struct LocalFrameSnapshot {
    Value* base;
    const FunctionPrototype* prototype;
    int instruction;
};

const FunctionPrototype* LocalPrototype(Value* base) {
    auto* const function = reinterpret_cast<const LuaClosure*>(
        static_cast<const volatile Value*>(Offset(base, -8u))->payload);
    return function->prototype;
}

bool LocateLocalFrame(ValueStack* state, unsigned frameNumber, LocalFrameSnapshot& result) {
    auto& storage = *reinterpret_cast<ThreadStorage*>(state);
    auto& frame = *reinterpret_cast<StoppedFrameState*>(
        reinterpret_cast<unsigned>(storage.frames) + frameNumber * sizeof(CallFrame));
    const unsigned flags = frame.flags;
    if ((flags & 1u) != 0) return false;
    Value* const base = frame.base;
    const FunctionPrototype* const prototype = LocalPrototype(base);
    if (prototype == nullptr) return false;
    if ((flags & 2u) != 0) {
        frame.savedInstruction = *frame.activeInstruction;
    }
    // Refresh can alias the closure slot: retain the initial prototype for
    // names, but reread the prototype that supplies the instruction array.
    const FunctionPrototype* const refreshed = LocalPrototype(base);
    const unsigned cursor = frame.savedInstruction;
    const unsigned code = reinterpret_cast<unsigned>(refreshed->instructions);
    const int instruction = (__builtin_bit_cast(int, cursor - code) >> 2) - 1;
    result = {base, prototype, instruction};
    return true;
}

void PublishLocalValue(ValueStack* state, Value* base, int number) {
    auto& storage = *reinterpret_cast<ThreadStorage*>(state);
    Value* const top = storage.top;
    const auto* const local = static_cast<const volatile Value*>(
        Offset(base, static_cast<unsigned>(number) * 8u - 8u));
    auto* const destination = static_cast<volatile Value*>(top);
    destination->kind = local->kind;
    destination->payload = local->payload;
    const unsigned limit = reinterpret_cast<unsigned>(storage.lastValue);
    const unsigned available = limit - reinterpret_cast<unsigned>(storage.top);
    if (__builtin_bit_cast(int, available) <= 8) CallFrameStorage::GrowValues(state, 1);
    storage.top = static_cast<Value*>(Offset(storage.top, 8u));
}

const char* __attribute__((noipa)) PushLocalArguments(volatile unsigned* arguments) {
    const auto* const record = reinterpret_cast<const DebugInformationRecord*>(arguments[1]);
    const unsigned frameNumber = static_cast<unsigned>(record->frameIndex);
    ValueStack* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    LocalFrameSnapshot frame;
    if (!LocateLocalFrame(state, frameNumber, frame)) return nullptr;
    // Native EBX captures this original cell after the stopped-PC refresh.
    const int number = __builtin_bit_cast(int, arguments[2]);
    const char* const name = VariableInspection::FindLocal(
        frame.prototype, number, frame.instruction);
    if (name != nullptr) PublishLocalValue(state, frame.base, number);
    return name;
}

struct UpvalueArguments {
    ValueStack* volatile state;
    int volatile index;
    int volatile number;
};
static_assert(sizeof(UpvalueArguments) == 12);

struct CapturedValue {
    Value* slot;
    const char* name;
};

// The upvalue number is borrowed: PseudoIndex may change its incoming cell.
CapturedValue ResolveCapturedValue(Value* value, const UpvalueArguments* arguments) {
    if (At<unsigned>(value, 0) != 6) return {nullptr, nullptr};
    Closure* const closure = At<Closure*>(value, 4);
    if (closure->isNative != 0) {
        const unsigned count = closure->upvalueCount;
        const int number = arguments->number;
        if (number > static_cast<int>(count)) return {nullptr, nullptr};
        return {static_cast<Value*>(Offset(closure, static_cast<unsigned>(number) * 8u + 8u)),
                reinterpret_cast<const char*>(::nfs::copy::raw::sharedZeroSentinel)};
    }
    FunctionPrototype* const prototype = reinterpret_cast<LuaClosure*>(closure)->prototype;
    const int number = arguments->number;
    if (number > static_cast<int>(prototype->upvalueNameCount)) return {nullptr, nullptr};
    void* const holder = At<void*>(closure, static_cast<unsigned>(number) * 4u + 0x14u);
    Value* const slot = At<Value*>(holder, 8);
    void* const names = prototype->upvalueNames;
    void* const name = At<void*>(names, (static_cast<unsigned>(number) - 1u) * 4u);
    return {slot, static_cast<const char*>(Offset(name, 0x10))};
}

const char* __attribute__((noipa)) PushUpvalueArguments(UpvalueArguments* arguments) {
    const int index = arguments->index;
    ValueStack* const state = arguments->state;
    const CapturedValue captured = ResolveCapturedValue(state->Index(index), arguments);
    if (captured.name == nullptr) return nullptr;
    // The first source word is held before reading the destination stack top.
    const unsigned kind = At<unsigned>(captured.slot, 0);
    Value* const top = At<Value*>(state, 8);
    At<unsigned>(top, 0) = kind;
    At<unsigned>(top, 4) = At<unsigned>(captured.slot, 4);
    At<unsigned>(state, 8) = At<unsigned>(state, 8) + 8u;
    return captured.name;
}

const char* __attribute__((noipa)) SetUpvalueArguments(UpvalueArguments* arguments) {
    const int index = arguments->index;
    ValueStack* const state = arguments->state;
    const CapturedValue captured = ResolveCapturedValue(state->Index(index), arguments);
    if (captured.name == nullptr) return nullptr;
    Value* const top = static_cast<Value*>(Offset(At<Value*>(state, 8), 0xfffffff8u));
    At<Value*>(state, 8) = top;
    At<unsigned>(captured.slot, 0) = At<unsigned>(top, 0);
    At<unsigned>(captured.slot, 4) = At<unsigned>(top, 4);
    return captured.name;
}

struct LocalArguments {
    const FunctionPrototype* volatile prototype;
    int volatile number;
    int volatile instruction;
};
static_assert(sizeof(LocalArguments) == 12);

const char* __attribute__((noipa)) FindLocalArguments(LocalArguments* arguments) {
    const FunctionPrototype* const prototype = arguments->prototype;
    const int count = static_cast<int>(prototype->localCount);
    if (count <= 0) return nullptr;
    const PrototypeLocalVariable* const locals = prototype->locals;
    const int instruction = arguments->instruction;
    unsigned remaining = static_cast<unsigned>(arguments->number);
    for (int index = 0; index < count; ++index) {
        const void* const record = Offset(locals, static_cast<unsigned>(index) * 12u);
        if (At<int>(record, 4) > instruction) return nullptr;
        if (instruction < At<int>(record, 8)) {
            --remaining;
            if (remaining == 0) return static_cast<const char*>(Offset(At<void*>(record, 0), 0x10));
        }
    }
    return nullptr;
}

}  // namespace

const char* VariableInspection::PushLocal(ValueStack*, const DebugInformationRecord*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&PushLocalArguments) : "memory");
}

const char* __attribute__((naked, noipa)) VariableInspection::PushUpvalue(ValueStack*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&PushUpvalueArguments) : "memory");
}

const char* __attribute__((naked, noipa)) VariableInspection::SetUpvalue(ValueStack*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&SetUpvalueArguments) : "memory");
}

const char* __attribute__((naked, noipa)) VariableInspection::FindLocal(const FunctionPrototype*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&FindLocalArguments) : "memory");
}

}  // namespace nfs::lua
