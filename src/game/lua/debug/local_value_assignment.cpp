#include "game/lua/debug/variable_inspection.h"
#include "game/lua/debug/debug_information.h"
#include "game/lua/memory/closure.h"
#include "game/lua/memory/thread_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
namespace {

// The caller's number is read only after the top and stopped-PC writes.
struct __attribute__((may_alias)) LocalAssignmentArguments {
    ValueStack* volatile state;
    const DebugInformationRecord* volatile record;
    unsigned volatile number;
};
static_assert(sizeof(LocalAssignmentArguments) == 12);
static_assert(offsetof(LocalAssignmentArguments, number) == 8);

struct __attribute__((may_alias)) LocalAssignmentFrame {
    Value* volatile base;
    Value* volatile top;
    unsigned volatile flags;
    unsigned volatile savedInstruction;
    const unsigned volatile* volatile activeInstruction;
    unsigned char unk_14[4];
};
static_assert(sizeof(LocalAssignmentFrame) == sizeof(CallFrame));
static_assert(offsetof(LocalAssignmentFrame, flags) == 8);
static_assert(offsetof(LocalAssignmentFrame, savedInstruction) == 0xc);
static_assert(offsetof(LocalAssignmentFrame, activeInstruction) == 0x10);

void* Offset(const void* base, unsigned bytes) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + bytes);
}

const FunctionPrototype* LocalPrototype(Value* base) {
    const auto* const slot = static_cast<const volatile Value*>(Offset(base, -8u));
    const auto* const closure = reinterpret_cast<const LuaClosure*>(slot->payload);
    return closure->prototype;
}

int StoppedInstruction(LocalAssignmentFrame& frame) {
    const unsigned flags = frame.flags;
    if ((flags & 1u) != 0) return -1;
    if ((flags & 2u) != 0) frame.savedInstruction = *frame.activeInstruction;
    // Refresh can alias the closure slot; this prototype is deliberately fresh.
    const FunctionPrototype* const prototype = LocalPrototype(frame.base);
    const unsigned cursor = frame.savedInstruction;
    const unsigned instructions = reinterpret_cast<unsigned>(prototype->instructions);
    const int words = __builtin_bit_cast(int, cursor - instructions) >> 2;
    return __builtin_bit_cast(int, static_cast<unsigned>(words) - 1u);
}

void AssignTopValue(ThreadStorage& storage, LocalAssignmentFrame& frame,
                    unsigned number) {
    Value* const source = storage.top;
    Value* const base = frame.base;
    const auto* const incoming = static_cast<const volatile Value*>(source);
    const unsigned kind = incoming->kind;
    auto* const destination = static_cast<volatile Value*>(
        Offset(base, number * 8u - 8u));
    destination->kind = kind;
    // A first-word alias can change this second source word.
    destination->payload = incoming->payload;
}

const char* __attribute__((noipa, force_align_arg_pointer)) AssignLocal(
    LocalAssignmentArguments* arguments) {
    const DebugInformationRecord* const record = arguments->record;
    const unsigned frameNumber = static_cast<unsigned>(record->frameIndex);
    ValueStack* const state = arguments->state;
    auto& storage = *reinterpret_cast<ThreadStorage*>(state);
    auto& frame = *static_cast<LocalAssignmentFrame*>(Offset(
        storage.frames, frameNumber * sizeof(CallFrame)));
    const unsigned char flags = *reinterpret_cast<volatile unsigned char*>(
        Offset(&frame, offsetof(LocalAssignmentFrame, flags)));
    const FunctionPrototype* const names = (flags & 1u) == 0
        ? LocalPrototype(frame.base) : nullptr;

    storage.top = static_cast<Value*>(Offset(storage.top, -8u));
    if (names == nullptr) return nullptr;
    const int instruction = StoppedInstruction(frame);
    const unsigned number = arguments->number;
    const char* const name = VariableInspection::FindLocal(
        names, __builtin_bit_cast(int, number), instruction);
    if (name == nullptr || *name == '(') return nullptr;
    AssignTopValue(storage, frame, number);
    return name;
}

}  // namespace

const char* __attribute__((naked, noipa)) VariableInspection::SetLocal(
    [[maybe_unused]] ValueStack* state,
    [[maybe_unused]] const DebugInformationRecord* record,
    [[maybe_unused]] int number) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&AssignLocal) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x0060b2a0, nfs::lua::VariableInspection::SetLocal);
NFS_DIAGNOSTIC_CODE(0x0060b2a0, nfs::lua::VariableInspection::SetLocal);
