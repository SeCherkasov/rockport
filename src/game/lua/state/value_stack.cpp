#include "game/lua/strings/interned_string.h"
#include "game/lua/state/value_stack.h"
#include "game/lua/state/call_execution.h"
#include "game/lua/tables/table_access.h"

#include "core/fill.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::lua {
void* Get_607d80(void* table, const void* key);
const void* Index_60e960(void* state, void* value, const void* key, int loop);

namespace {
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}
NFS_PASS_EBX_EDI_CDECL_R(2, const void*, GetNonTableValue,
    ([[maybe_unused]] const void* key, [[maybe_unused]] int loop,
     [[maybe_unused]] void* state, [[maybe_unused]] void* value), 0x0060bea0u)
}

void Value::CopyFrom(const Value* source) {
    auto& destination = *static_cast<volatile Value*>(this);
    const auto& value = *static_cast<const volatile Value*>(source);
    // Preserve interleaved word reads/stores even when the slots overlap.
    destination.kind = value.kind;
    destination.payload = value.payload;
}

bool Value::RawEquals(const Value& other) const {
    const auto& left = *static_cast<const volatile Value*>(this);
    const auto& right = static_cast<const volatile Value&>(other);
    const unsigned type = left.kind;
    if (type != right.kind) {
        return false;
    }
    if (type == 0) {
        return true;
    }
    if (type == 3) {
        // Keep the original load order and unordered comparison of float bits.
        unsigned short status;
        __asm__ volatile("flds %[right]\n\t"
                         "flds %[left]\n\t"
                         "fucompp\n\t"
                         "fnstsw %%ax"
                         : "=a"(status)
                         : [right] "m"(right.payload), [left] "m"(left.payload)
                         : "st", "st(1)");
        return (status & 0x4400u) == 0x4000u;
    }
    return left.payload == right.payload;
}

Value* ValueStack::Index(int index) {
    if (index > 0) {
        return Offset(static_cast<volatile ValueStack*>(this)->base,
                      static_cast<unsigned>(index) * 8u - 8u);
    }
    return PseudoIndex(index);
}

ValueStack* ValueStack::SetTop(int count) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    const unsigned span = static_cast<unsigned>(count) * 8u;
    if (count < 0) {
        state.top = Offset(state.top, span + 8u);
        return this;
    }
    unsigned limit = reinterpret_cast<unsigned>(state.base) + span;
    Value* cursor = state.top;
    while (reinterpret_cast<unsigned>(cursor) < limit) {
        static_cast<volatile Value*>(state.top)->kind = 0;
        state.top = Offset(state.top, 8u);
        limit = reinterpret_cast<unsigned>(state.base) + span;
        cursor = state.top;
    }
    state.top = Offset(state.base, span);
    return this;
}

void ValueStack::Remove(int index) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* source = Offset(Index(index), 8u);
    while (reinterpret_cast<unsigned>(source) < reinterpret_cast<unsigned>(state.top)) {
        Offset(source, 0u - 8u)->CopyFrom(source);
        source = Offset(source, 8u);
    }
    state.top = Offset(state.top, 0u - 8u);
}

void ValueStack::Insert(int index) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const target = Index(index);
    Value* cursor = state.top;
    while (reinterpret_cast<unsigned>(cursor) > reinterpret_cast<unsigned>(target)) {
        cursor->CopyFrom(Offset(cursor, 0u - 8u));
        cursor = Offset(cursor, 0u - 8u);
    }
    target->CopyFrom(state.top);
}

void ValueStack::Replace(int index) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const source = Offset(state.top, 0u - 8u);
    Value* const target = Index(index);
    target->CopyFrom(source);
    state.top = Offset(state.top, 0u - 8u);
}

void ValueStack::Push(int index) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const source = Index(index);
    const auto& value = *static_cast<const volatile Value*>(source);
    const unsigned kind = value.kind;
    auto& destination = *static_cast<volatile Value*>(state.top);
    destination.kind = kind;
    destination.payload = value.payload;
    state.top = Offset(state.top, 8u);
}

void ValueStack::PushPointer(void* pointer) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    auto& destination = *static_cast<volatile Value*>(state.top);
    destination.kind = 2;
    destination.payload = reinterpret_cast<unsigned>(pointer);
    // Kind/payload may alias top itself: native605F34 reads it freshly.
    state.top = Offset(state.top, 8u);
}

ValueStack* ValueStack::PushBooleanPointer(const void* value) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    auto& destination = *static_cast<volatile Value*>(state.top);
    const unsigned truth = value != nullptr ? 1u : 0u;
    destination.kind = 1;
    destination.payload = truth;
    state.top = Offset(state.top, 8u);
    return this;
}

int ValueStack::PushBooleanByte(unsigned char value) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    auto& destination = *static_cast<volatile Value*>(state.top);
    const unsigned truth = value != 0 ? 1u : 0u;
    destination.kind = 1;
    destination.payload = truth;
    // The pair can overlap the top field; advance its fresh published value.
    state.top = Offset(state.top, 8u);
    return 1;
}

void ValueStack::PushNil() {
    auto& state = *static_cast<volatile ValueStack*>(this);
    static_cast<volatile Value*>(state.top)->kind = 0;
    state.top = Offset(state.top, 8u);
}

void ValueStack::PushNumberBits(unsigned bits) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    auto& value = *static_cast<volatile Value*>(state.top);
    value.kind = 3;
    value.payload = bits;
    state.top = Offset(state.top, 8u);
}

void ValueStack::PushString(const char* text) {
    if (text == nullptr) {
        PushNil();
        return;
    }
    const unsigned length = TextLength(text);
    auto& state = *static_cast<volatile ValueStack*>(this);
    auto& value = *static_cast<volatile Value*>(state.top);
    value.kind = 4;
    value.payload = reinterpret_cast<unsigned>(InternedString::Intern(this, text, length));
    // Interning may replace the top; the payload still belongs to the old slot.
    state.top = Offset(state.top, 8u);
}

void ValueStack::GetTable(int index) {
    Value* const value = Index(index);
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const key = Offset(state.top, 0u - 8u);
    const Value* answer;
    const auto& table = *static_cast<const volatile Value*>(value);
    if (table.kind == 5) {
        answer = static_cast<const Value*>(Get_607d80(
            reinterpret_cast<void*>(table.payload), key));
        if (static_cast<const volatile Value*>(answer)->kind == 0) {
            answer = static_cast<const Value*>(Index_60e960(this, value, key, 1));
        }
    } else {
        answer = static_cast<const Value*>(GetNonTableValue(key, 1, this, value));
    }
    Offset(state.top, 0u - 8u)->CopyFrom(answer);
}

Value* ValueStack::SetTable(int index) {
    Value* const table = Index(index);
    auto& state = *static_cast<volatile ValueStack*>(this);
    Value* const current = state.top;
    TableAccess::SetEntry(this, table, Offset(current, 0u - 16u), Offset(current, 0u - 8u));
    Value* const newTop = Offset(state.top, 0u - 16u);
    state.top = newTop;
    return newTop;
}

void ValueStack::Call(int arguments, int results) {
    Value* const function = Offset(static_cast<volatile ValueStack*>(this)->top,
        0u - (static_cast<unsigned>(arguments) * 8u + 8u));
    CallExecution::Call(this, function, results);
}

}  // namespace nfs::lua
