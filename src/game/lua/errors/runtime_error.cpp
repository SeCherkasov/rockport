#include "game/lua/state/call_frame_storage.h"
#include "game/lua/state/protected_calls_detail.h"
#include "game/lua/debug/chunk_source_label.h"
#include "game/lua/debug/stack_diagnostics.h"
#include "game/lua/errors/runtime_error.h"
#include "game/runtime/process_shutdown.h"
#include "core/hook.h"
#include "core/original.h"

#include "game/lua/memory/closure.h"
#include "game/lua/memory/function_prototype.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/strings/string_format.h"
#include "game/lua/strings/value_concatenation.h"
#include "game/lua/original_data/objects.h"

#include <cstdarg>

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);
void Call_6126a0(void*, unsigned char*, int);

namespace {
struct __attribute__((may_alias)) ErrorFrame {
    Value* volatile base;
    unsigned char unk_04[4];
    unsigned volatile flags;
    unsigned volatile savedInstruction;
    unsigned* volatile instructionCell;
};
struct __attribute__((may_alias)) ErrorState {
    unsigned char unk_00[8];
    Value* volatile top;
    Value* volatile base;
    void* volatile shared;
    ErrorFrame* volatile frame;
    Value* volatile stackLast;
    unsigned char* volatile stack;
    unsigned char unk_20[0x30];
    protected_calls::JumpRecord* volatile jump;
    int volatile handlerOffset;
};
struct __attribute__((may_alias)) PanicState {
    unsigned char unk_00[0x28];
    int (*volatile panic)(void*);
};
static_assert(offsetof(ErrorFrame, flags) == 8);
static_assert(offsetof(ErrorFrame, instructionCell) == 0x10);
static_assert(offsetof(ErrorState, frame) == 0x14);
static_assert(offsetof(ErrorState, stackLast) == 0x18);
static_assert(offsetof(ErrorState, stack) == 0x1c);
static_assert(offsetof(ErrorState, jump) == 0x50);
static_assert(offsetof(ErrorState, handlerOffset) == 0x54);
static_assert(offsetof(PanicState, panic) == 0x28);

Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
const char* StringBytes(const InternedString* string) {
    return reinterpret_cast<const char*>(string) + sizeof(InternedString);
}
}  // namespace

// 0x00606980: the status publication precedes the second jump-record read.
[[noreturn]] void RuntimeError::Throw(ValueStack* state, int status) {
    auto& error = *reinterpret_cast<ErrorState*>(state);
    protected_calls::JumpRecord* const jump = error.jump;
    if (jump != nullptr) {
        jump->status = status;
        platform::ResumeJumpContext(&error.jump->context, 1);
    }
    static_cast<PanicState*>(error.shared)->panic(state);
    nfs::runtime::ProcessShutdown::Exit(1);
    __builtin_unreachable();
}

// 0x006130B0: keep the error and handler word copies interleaved even if
// the handler aliases either destination, and reload top after each stage.
[[noreturn]] void RuntimeError::Raise(ValueStack* state) {
    auto& error = *reinterpret_cast<ErrorState*>(state);
    const int offset = error.handlerOffset;
    if (offset != 0) {
        const auto* const handler = reinterpret_cast<const volatile Value*>(
            error.stack + static_cast<unsigned>(offset));
        if (handler->kind != 6) Throw(state, 5);
        Value* top = error.top;
        top->CopyFrom(Offset(top, 0xfffffff8u));
        top = Offset(error.top, 0xfffffff8u);
        auto& destination = *static_cast<volatile Value*>(top);
        destination.kind = handler->kind;
        destination.payload = handler->payload;
        const unsigned available = reinterpret_cast<unsigned>(error.stackLast) -
                                   reinterpret_cast<unsigned>(error.top);
        if (static_cast<int>(available) <= 8) CallFrameStorage::GrowValues(state, 1);
        top = Offset(error.top, 8);
        error.top = top;
        Call_6126a0(state, reinterpret_cast<unsigned char*>(Offset(top, 0xfffffff0u)), 1);
    }
    Throw(state, 1);
}

// 0x00613800: C frames leave the formatted message untouched. A Lua frame
// uses the refreshed PC and the caller's message cell only after chunk naming.
void RuntimeError::AddLocation(ValueStack* state, const char* volatile* message) {
    auto& error = *reinterpret_cast<ErrorState*>(state);
    ErrorFrame* const frame = error.frame;
    const unsigned flags = frame->flags;
    if ((flags & 1u) != 0) return;
    if ((flags & 2u) != 0) {
        frame->savedInstruction = *static_cast<volatile unsigned*>(frame->instructionCell);
    }
    const Value* const base = frame->base;
    const auto* closure = reinterpret_cast<const LuaClosure*>(
        static_cast<const volatile Value*>(Offset(const_cast<Value*>(base), 0xfffffff8u))->payload);
    FunctionPrototype* const prototype = closure->prototype;
    const unsigned distance = frame->savedInstruction -
                              reinterpret_cast<unsigned>(prototype->instructions);
    const int index = static_cast<int>((static_cast<int>(distance) >> 2) - 1);
    const int* const lines = index >= 0 ? prototype->lineNumbers : nullptr;
    const int line = index < 0 ? -1 : lines != nullptr ? lines[index] : 0;
    const auto* const source = *reinterpret_cast<InternedString* const volatile*>(
        reinterpret_cast<const unsigned char*>(prototype) + 0x20);
    char chunk[0x3c];
    ChunkSourceLabel::Write(chunk, StringBytes(source), sizeof(chunk));
    StringFormat::Format(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A4340)),
                         chunk, line, *message);
}

// 0x00613880: the variadic payload remains in the original caller's frame.
[[noreturn]] void RuntimeError::Format(ValueStack* state, const char* format, ...) {
    ValueStack* volatile heldState = state;
    va_list arguments;
    va_start(arguments, format);
    const char* volatile message = StringFormat::FormatV(
        heldState, format, reinterpret_cast<const unsigned char*>(arguments));
    va_end(arguments);
    AddLocation(heldState, &message);
    Raise(heldState);
}

void RuntimeError::ArgumentFormat(ValueStack*, const char*, ...) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tud2"
                 : : "i"(&RuntimeError::FormatArgumentCells) : "memory");
}

// 0x00615920: luaL_where can mutate the original format/variadic words.
// Retain only state before it runs, then read the borrowed format cell.
[[noreturn]] void RuntimeError::FormatArgumentCells(volatile unsigned* arguments) {
    ValueStack* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    StackDiagnostics::Where(state, 1);
    StringFormat::FormatV(state, reinterpret_cast<const char*>(arguments[1]),
        reinterpret_cast<const unsigned char*>(const_cast<unsigned*>(arguments + 2)));
    auto& stack = *reinterpret_cast<ErrorState*>(state);
    const unsigned distance = reinterpret_cast<unsigned>(stack.top) -
                              reinterpret_cast<unsigned>(stack.base);
    ValueConcatenation::Run(state, 2, (static_cast<int>(distance) >> 3) - 1);
    stack.top = Offset(stack.top, 0xfffffff8u);
    Raise(state);
}

// 0x00615000: statuses outside this switch still advance top by one slot.
void RuntimeError::SetObject(int status, Value* destination, ValueStack* state) {
    auto& slot = *static_cast<volatile Value*>(destination);
    switch (status) {
    case 4:
    case 5: {
        const char* const text = status == 4
            ? reinterpret_cast<const char*>(NFS_AT(rdata_008A4668))
            : reinterpret_cast<const char*>(NFS_AT(rdata_008A4650));
        const unsigned length = status == 4 ? 0x11 : 0x17;
        slot.kind = 4;
        slot.payload = reinterpret_cast<unsigned>(InternedString::Intern(state, text, length));
        break;
    }
    case 1:
    case 3:
        destination->CopyFrom(Offset(static_cast<volatile ValueStack*>(state)->top, 0xfffffff8u));
        break;
    default:
        break;
    }
    static_cast<volatile ValueStack*>(state)->top = Offset(destination, 8);
}
// Original606930 returns zero if the diagnostic entry returns.
int RuntimeError::Ordering(ValueStack* state, const Value* first, const Value* second) {
    const unsigned firstKind = static_cast<const volatile Value*>(first)->kind;
    const char* const firstName = Value::KindLabel(firstKind);
    const unsigned secondKind = static_cast<const volatile Value*>(second)->kind;
    const char* const secondName = Value::KindLabel(secondKind);
    const auto* const firstBytes = reinterpret_cast<const volatile unsigned char*>(firstName);
    const auto* const secondBytes = reinterpret_cast<const volatile unsigned char*>(secondName);
    if (firstBytes[2] == secondBytes[2]) {
        RunError_613880(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A3EF8)), firstName);
    } else {
        RunError_613880(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A3ED8)),
                       firstName, secondName);
    }
    return 0;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00606930, nfs::lua::RuntimeError::Ordering);
NFS_DIAGNOSTIC_CODE(0x00606930, nfs::lua::RuntimeError::Ordering);
