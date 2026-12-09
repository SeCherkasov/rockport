#include "game/lua/debug/stack_diagnostics.h"
#include "game/string/formatting/formatter.h"

#include "game/lua/debug/call_inspection.h"
#include "game/lua/debug/debug_information.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/strings/string_format.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "core/fill.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::lua {
namespace {
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

volatile Value* Slot(ValueStack* state, int index) {
    return state->Find(index);
}

int Kind(ValueStack* state, int index) {
    const volatile Value* const value = Slot(state, index);
    return value == nullptr ? -1 : __builtin_bit_cast(int, value->kind);
}

bool Truth(ValueStack* state, int index) {
    const volatile Value* const value = Slot(state, index);
    if (value == nullptr || value->kind == 0u) return false;
    return value->kind != 1u || value->payload != 0u;
}

float ZeroNumber() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}

const char* Characters(unsigned payload) {
    return Text(payload + sizeof(InternedString));
}

float Number(ValueStack* state, int index) {
    const volatile Value* const value = Slot(state, index);
    if (value == nullptr) return ZeroNumber();
    if (value->kind == 3u) return __builtin_bit_cast(float, value->payload);
    if (value->kind != 4u) return ZeroNumber();
    float parsed = 0.0f;
    if (ScalarTextConversion::ParseNumber(Characters(value->payload), &parsed) == 0)
        return ZeroNumber();
    return parsed;
}

const char* String(ValueStack* state, int index) {
    volatile Value* const value = Slot(state, index);
    if (value == nullptr) return Opaque<const char*>(nullptr);
    if (value->kind != 4u && ScalarTextConversion::ConvertNumber(
            state, const_cast<Value*>(value)) == 0)
        return Opaque<const char*>(nullptr);
    return Characters(value->payload);
}

void* UserData(ValueStack* state, int index) {
    const volatile Value* const value = Slot(state, index);
    if (value == nullptr) return nullptr;
    if (value->kind == 2u) return reinterpret_cast<void*>(value->payload);
    if (value->kind == 7u) return reinterpret_cast<void*>(value->payload + 0x10u);
    return nullptr;
}

void* Pointer(ValueStack* state, int index) {
    const volatile Value* const value = Slot(state, index);
    if (value == nullptr) return nullptr;
    switch (value->kind) {
        case 5u: case 6u: case 8u:
            return reinterpret_cast<void*>(value->payload);
        case 2u: case 7u:
            return UserData(state, index);
        default:
            return nullptr;
    }
}

int Limit(int count) {
    return __builtin_bit_cast(int, static_cast<unsigned>(count) + 1u);
}
}  // namespace

void StackDiagnostics::WriteIndices(char* output, int count) {
    const int limit = Limit(count);
    for (int index = 1, back = count; index < limit; ++index, --back)
        ::nfs::str::format::PrintfFormatter::PrintBuffer(output, Text(NFS_AT(rdata_008A4748)), index, back);
}

void StackDiagnostics::WriteValues(ValueStack* state, char* output, int count) {
    const int limit = Limit(count);
    for (int index = 1; index < limit; ++index) {
        output[0] = '\0';
        const int kind = Kind(state, index);
        if (kind >= 0 && kind <= 8) {
            switch (kind) {
                case 0:
                    StoreWord(output, 0, 0x006c696eu);
                    break;
                case 1:
                    ::nfs::str::format::PrintfFormatter::PrintBuffer(output, "%s", Truth(state, index)
                        ? Text(NFS_AT(rdata_008A4738)) : Text(NFS_AT(rdata_008A4740)));
                    break;
                case 3:
                    ::nfs::str::format::PrintfFormatter::PrintBuffer(output, Text(NFS_AT(rdata_008A4730)),
                        static_cast<double>(Number(state, index)));
                    break;
                case 4:
                    CopyText(output, String(state, index));
                    break;
                default:
                    ::nfs::str::format::PrintfFormatter::PrintBuffer(output, Text(NFS_AT(rdata_008A4728)), Pointer(state, index));
                    break;
            }
        }
        if (TextLength(output) > 8u) output[8] = '\0';
    }
}

void StackDiagnostics::Describe(ValueStack* state) {
    const auto& stack = *static_cast<volatile ValueStack*>(state);
    const unsigned base = reinterpret_cast<unsigned>(stack.base);
    const unsigned top = reinterpret_cast<unsigned>(stack.top);
    const int count = __builtin_bit_cast(int, top - base) >> 3;
    // The debugger observes these frame buffers even when no caller consumes
    // them. Keep both alive through the two formatting passes.
    char indices[0x50];
    char values[0x3f0];
    char* const indexOutput = Opaque<char*>(indices);
    char* const valueOutput = Opaque<char*>(values);
    WriteIndices(indexOutput, count);
    WriteValues(state, valueOutput, count);
}

void* StackDiagnostics::DescribeAndReturnNull(ValueStack* state) {
    Describe(state);
    return nullptr;
}

void StackDiagnostics::Where(ValueStack* state, int level) {
    DebugInformationRecord location;
    if (CallInspection::FindFrame(state, level,
            reinterpret_cast<DebugFrameLocation*>(&location)) != 0) {
        DebugInformation::Query(state, Text(NFS_AT(rdata_008A46E4,
            __builtin_offsetof(::nfs::copy::Rdata_008A46E4, field_08))), &location);
        const int line = location.currentLine;
        if (line > 0) {
            StringFormat::Format(state, Text(NFS_AT(rdata_008A46E4)),
                location.shortSource, line);
            return;
        }
    }
    auto& stack = *static_cast<volatile ValueStack*>(state);
    auto* const top = static_cast<volatile Value*>(stack.top);
    top->kind = 4;
    InternedString* const empty = InternedString::Intern(
        state, Text(NFS_AT(sharedZeroSentinel)), 0);
    top->payload = reinterpret_cast<unsigned>(empty);
    // Interning may change the current top; the payload still belongs to the
    // held original destination, while advancement reads the state anew.
    stack.top = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(stack.top) + 8u);
}

}  // namespace nfs::lua
