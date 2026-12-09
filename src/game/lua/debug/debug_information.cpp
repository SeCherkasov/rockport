#include "game/lua/input/chunk_validation_text.h"
#include "core/original_data/shared/mixed_record_tokens.h"
#include "game/string/byte_string.h"
#include "game/lua/debug/chunk_source_label.h"
#include "game/lua/debug/caller_function_names.h"
#include "game/lua/debug/debug_information.h"
#include "game/lua/debug/variable_inspection.h"

#include <bit>

#include "game/lua/debug/execution_state.h"
#include "game/lua/state/call_frame_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
void RunError_613880(void* state, const char* format, ...);
}

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) DebugPrototype {
    unsigned char unk_00[0x20];
    unsigned volatile source;
    unsigned char unk_24[0x18];
    int volatile lineDefined;
};
struct __attribute__((may_alias)) DebugClosure {
    unsigned char unk_00[6];
    unsigned char volatile native;
    unsigned char volatile upvalues;
    unsigned char unk_08[4];
    DebugPrototype* volatile prototype;
};
static_assert(offsetof(DebugClosure, native) == 6);
static_assert(offsetof(DebugClosure, prototype) == 0x0c);
static_assert(offsetof(DebugPrototype, lineDefined) == 0x3c);
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile Value& Slot(Value* value) { return *static_cast<volatile Value*>(value); }
volatile ThreadStorage& Stack(ValueStack* state) {
    return *reinterpret_cast<volatile ThreadStorage*>(state);
}
const volatile DebugClosure* Closure(Value* function) {
    return reinterpret_cast<const volatile DebugClosure*>(Slot(function).payload);
}
const char* Text(const unsigned char* bytes) { return reinterpret_cast<const char*>(bytes); }

}  // namespace

void DebugInformation::DescribeFunction(Value* function, DebugInformationRecord* record) {
    const volatile DebugClosure* const closure = Closure(function);
    if (closure->native != 0) {
        record->source = Text(::nfs::copy::raw::rdata_008A4158);
        const char* const source = record->source;
        record->lineDefined = -1;
        record->functionKind = Text(::nfs::copy::raw::sharedSingleLetterC);
        ChunkSourceLabel::Write(record->shortSource, source, 0x3c);
    } else {
        record->source = reinterpret_cast<const char*>(closure->prototype->source + 0x10u);
        const int line = closure->prototype->lineDefined;
        record->lineDefined = line;
        const char* const kind = line == 0 ? Text(::nfs::copy::raw::luaMainFunctionKind)
                                         : Text(::nfs::copy::raw::rdata_008A4138 + 0x10);
        const char* const source = record->source;
        record->functionKind = kind;
        ChunkSourceLabel::Write(record->shortSource, source, 0x3c);
    }
}

void DebugInformation::DescribeTailCall(
    DebugInformationRecord* record, ValueStack* const volatile& stateCell) {
    const char* const empty = Text(::nfs::copy::raw::sharedZeroSentinel);
    record->nameKind = empty;
    record->name = empty;
    record->currentLine = -1;
    record->lineDefined = -1;
    const char* const source = Text(::nfs::copy::raw::rdata_008A4168);
    record->functionKind = Text(::nfs::copy::raw::rdata_008A4160);
    record->source = source;
    ChunkSourceLabel::Write(record->shortSource, source, 0x3c);
    ValueStack* const state = stateCell;
    record->upvalueCount = 0;
    Value* const top = Stack(state).top;
    Slot(top).kind = 0;
}

int DebugInformation::FillOptions(Value* function, CallFrame* frame,
                                  DebugInformationRecord* record,
                                  DebugInformationOptions* options) {
    ValueStack* const state = options->state;
    const char* cursor = options->next;
    int option = static_cast<signed char>(*cursor);
    int status = 1;
    while (option != 0) {
        switch (option) {
        case 'S':
            DescribeFunction(function, record);
            break;
        case 'l':
            record->currentLine = frame != nullptr ? DebugExecution::CurrentLine(frame) : -1;
            break;
        case 'u':
            record->upvalueCount = Closure(function)->upvalues;
            break;
        case 'n': {
            const char* nameKind = nullptr;
            if (frame != nullptr) {
                nameKind = CallerFunctionNames::Resolve(
                    frame, const_cast<const char**>(&record->name));
            }
            record->nameKind = nameKind;
            if (nameKind == nullptr) {
                const char* const name = VariableInspection::FindGlobalName(state, function);
                record->name = name;
                record->nameKind = name != nullptr ? Text(::nfs::copy::raw::rdata_008A4188)
                                                   : Text(::nfs::copy::raw::sharedZeroSentinel);
            }
            break;
        }
        case 'f': {
            Value* const top = Stack(state).top;
            Slot(top).kind = Slot(function).kind;
            Slot(top).payload = Slot(function).payload;
            break;
        }
        default:
            status = 0;
            break;
        }
        cursor = reinterpret_cast<const char*>(Bits(options->next) + 1u);
        options->next = cursor;
        option = static_cast<signed char>(*cursor);
    }
    return status;
}

int DebugInformation::QueryIncoming(volatile unsigned* arguments) {
    auto* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    const char* what = reinterpret_cast<const char*>(arguments[1]);
    int status = 1;
    if (*what == '>') {
        auto* const function = reinterpret_cast<Value*>(Bits(Stack(state).top) - 8u);
        if (Slot(function).kind != 6) {
            RunError_613880(state, Text(::nfs::copy::raw::rdata_008A4624));
        }
        // The original reads the record only after the error callback returns.
        auto* const record = reinterpret_cast<DebugInformationRecord*>(arguments[2]);
        DebugInformationOptions options{state, reinterpret_cast<const char*>(Bits(what) + 1u)};
        status = FillOptions(function, nullptr, record, &options);
        Stack(state).top = reinterpret_cast<Value*>(Bits(Stack(state).top) - 8u);
    } else {
        auto* const record = reinterpret_cast<DebugInformationRecord*>(arguments[2]);
        const unsigned index = static_cast<unsigned>(record->frameIndex);
        if (index != 0) {
            auto* const frame = reinterpret_cast<CallFrame*>(Bits(Stack(state).frames) + index * 0x18u);
            auto* const function = reinterpret_cast<Value*>(Bits(frame->base) - 8u);
            DebugInformationOptions options{state, what};
            status = FillOptions(function, frame, record, &options);
        } else {
            // Tail owns the separate state word pushed by Query, not Query's input word.
            ValueStack* volatile tailState = state;
            DescribeTailCall(record, tailState);
            what = reinterpret_cast<const char*>(arguments[1]);
        }
    }
    if (::nfs::str::bytes::Find(what, 'f') != nullptr) {
        const unsigned last = Bits(Stack(state).lastValue);
        const unsigned top = Bits(Stack(state).top);
        const unsigned available = last - top;
        if (std::bit_cast<int>(available) <= 8) CallFrameStorage::GrowValues(state, 1);
        Stack(state).top = reinterpret_cast<Value*>(Bits(Stack(state).top) + 8u);
    }
    return status;
}

}  // namespace nfs::lua
