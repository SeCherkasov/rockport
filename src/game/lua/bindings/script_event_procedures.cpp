#include "game/lua/bindings/script_event_procedures.h"
#include "game/lua/memory/closure.h"
#include "game/lua/tables/table_access.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/message/events/chunk_handlers.h"

namespace nfs { unsigned HashString(const char* text); }

namespace nfs::lua {
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Bits(value) + bytes);
}

// Native copies each raw tag before reading its payload, even on overlap.
void CopyPriorPair(Value* destination) {
    auto& output = *static_cast<volatile Value*>(destination);
    const auto& input = *static_cast<const volatile Value*>(Offset(destination, 0u - 16u));
    output.kind = input.kind;
    output.payload = input.payload;
}
}  // namespace

const char* ScriptEventProcedures::ReadName(ValueStack* state) {
    auto& stack = *static_cast<volatile ValueStack*>(state);
    Value* const slot = Offset(stack.top, 0u - 8u);
    if (slot == nullptr) return nullptr;
    auto& value = *static_cast<volatile Value*>(slot);
    const unsigned kind = value.kind;
    if (kind != 4 && kind != 3) return nullptr;
    if (value.kind != 4 && ScalarTextConversion::ConvertNumber(state, slot) == 0)
        return nullptr;
    return reinterpret_cast<const char*>(value.payload + 0x10u);
}

void ScriptEventProcedures::Publish(ValueStack* state, void* procedure) {
    asm volatile("" : "+r"(state) :: "memory");
    NativeClosure::Push(state, procedure, 0);
    auto& stack = *static_cast<volatile ValueStack*>(state);
    CopyPriorPair(stack.top);
    Value* top = Offset(stack.top, 8u);
    stack.top = top;
    CopyPriorPair(top);

    top = Offset(stack.top, 8u);
    const Value* const value = Offset(top, 0u - 8u);
    stack.top = top;
    const Value* const key = Offset(top, 0u - 16u);
    TableWriteArguments assignment{state, Bits(&state->globals), key, value};
    TableAccess::Set(assignment);
    stack.top = Offset(stack.top, 0u - 16u);
}

// 61B970: both exits return the full primitive-result count one.
int ScriptEventProcedures::BindTopName(ValueStack* state) {
    asm volatile("" : "+r"(state) :: "memory");
    const char* const name = ReadName(state);
    void* procedure = nullptr;
    if (name != nullptr && *name == 'E') {
        const unsigned key = HashString(name);
        procedure = message::chunk_handlers::FindScriptProcedure(key);
    }
    if (procedure != nullptr) {
        Publish(state, procedure);
    } else {
        auto& stack = *static_cast<volatile ValueStack*>(state);
        static_cast<volatile Value*>(stack.top)->kind = 0;
        stack.top = Offset(stack.top, 8u);
    }
    return 1;
}
}  // namespace nfs::lua
