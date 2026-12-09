#include "game/lua/library/argument_validation.h"
#include "game/lua/debug/debug_information.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/state/call_frame_storage.h"
#include "game/lua/strings/string_format.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
int ActualKind(ValueStack* state, int index) {
    Value* value;
    if (index > 0) {
        const unsigned base = reinterpret_cast<unsigned>(
            static_cast<volatile ValueStack*>(state)->base);
        const unsigned top = reinterpret_cast<unsigned>(
            static_cast<volatile ValueStack*>(state)->top);
        const unsigned address = base + static_cast<unsigned>(index) * 8u - 8u;
        value = address < top ? reinterpret_cast<Value*>(address) : nullptr;
    } else {
        value = state->PseudoIndex(index);
    }
    return value != nullptr
        ? __builtin_bit_cast(int, static_cast<volatile Value*>(value)->kind) : -1;
}

bool IsMethod(const char* kind) {
    const auto* expected = reinterpret_cast<const unsigned char*>(
        ::nfs::copy::raw::rdata_008A4178);
    for (unsigned i = 0; i != 7; ++i) {
        if (reinterpret_cast<const volatile unsigned char*>(kind)[i] != expected[i]) {
            return false;
        }
    }
    return true;
}
}  // namespace

void LibraryArgumentValidation::CheckStackIncoming(volatile unsigned* arguments) {
    ValueStack* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    const int space = __builtin_bit_cast(int, arguments[1]);
    if (!CallFrameStorage::EnsureValueRoom(state, space)) {
        // Stack growth can change the caller's original message cell.
        const char* const message = reinterpret_cast<const char*>(arguments[2]);
        RuntimeError::ArgumentFormat(state,
            reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A46F0), message);
    }
}

void LibraryArgumentValidation::CheckAny(ValueStack* state, int index) {
    // The native ESI/EDI values survive pseudo-index resolution unchanged.
    asm volatile("" : "+r"(state), "+r"(index) : : "memory");
    if (ActualKind(state, index) == -1) {
        RejectArgument(state, index,
            reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A47C4));
    }
}

void LibraryArgumentValidation::CheckStack(ValueStack*, int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&CheckStackIncoming) : "memory");
}

int LibraryArgumentValidation::RejectArgumentIncoming(volatile unsigned* arguments) {
    ValueStack* volatile state = reinterpret_cast<ValueStack*>(arguments[0]);
    auto& storage = ThreadStorage::Of(state);
    DebugInformationRecord record;
    const unsigned current = reinterpret_cast<unsigned>(storage.current);
    const unsigned bottom = reinterpret_cast<unsigned>(storage.frames);
    if (current != bottom) {
        // The native signed division is by the complete 24-byte CallFrame.
        record.frameIndex = __builtin_bit_cast(int, current - bottom) / 24;
    }
    DebugInformation::Query(state,
        reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A4268) + 8, &record);
    if (IsMethod(record.nameKind)) {
        arguments[1] = arguments[1] - 1u;
        if (arguments[1] == 0) {
            RuntimeError::ArgumentFormat(state,
                reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A4790),
                record.name, reinterpret_cast<const char*>(arguments[2]));
        }
    }
    if (record.name == nullptr) {
        record.name = reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A3EC8) + 12;
    }
    const char* const detail = reinterpret_cast<const char*>(arguments[2]);
    const char* const name = record.name;
    int volatile index = __builtin_bit_cast(int, arguments[1]);
    RuntimeError::ArgumentFormat(state,
        reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A4770),
        index, name, detail);
}

void LibraryArgumentValidation::RejectTypeIncoming(volatile unsigned* arguments) {
    ValueStack* volatile state = reinterpret_cast<ValueStack*>(arguments[0]);
    int volatile index = __builtin_bit_cast(int, arguments[1]);
    const int kind = ActualKind(state, index);
    const char* const actual = ValueStack::KindName(kind);
    const char* const expected = reinterpret_cast<const char*>(arguments[2]);
    const char* const message = StringFormat::Format(state,
        reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A47B0), expected, actual);
    RejectArgument(state, index, message);
}

void LibraryArgumentValidation::RejectTag(ValueStack* state, int index, int expectedKind) {
    RejectType(state, index, ValueStack::KindName(expectedKind));
}

void LibraryArgumentValidation::CheckTypeIncoming(volatile unsigned* arguments) {
    ValueStack* volatile state = reinterpret_cast<ValueStack*>(arguments[0]);
    int volatile index = __builtin_bit_cast(int, arguments[1]);
    const int actual = ActualKind(state, index);
    // Pseudo-index resolution can overwrite the original expected-kind word.
    const int expected = __builtin_bit_cast(int, arguments[2]);
    if (actual != expected) RejectTag(state, index, expected);
}

int LibraryArgumentValidation::RejectArgument(ValueStack*, int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&RejectArgumentIncoming) : "memory");
}
void LibraryArgumentValidation::RejectType(ValueStack*, int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&RejectTypeIncoming) : "memory");
}
void LibraryArgumentValidation::CheckType(ValueStack*, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&CheckTypeIncoming) : "memory");
}
}  // namespace nfs::lua
