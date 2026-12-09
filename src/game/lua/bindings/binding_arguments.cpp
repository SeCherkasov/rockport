#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/bindings/binding_arguments.h"

#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) BindingClosure {
    unsigned char unk_00[7];
    unsigned char upvalueCount;
    unsigned char unk_08[8];
    Value firstUpvalue;
};
struct __attribute__((may_alias)) SimulationEntry {
    void* key;
    void* object;
};
static_assert(offsetof(BindingClosure, upvalueCount) == 7);
static_assert(offsetof(BindingClosure, firstUpvalue) == 0x10);
static_assert(offsetof(SimulationEntry, object) == 4);
static_assert(sizeof(SimulationEntry) == 8);
}

void* BindingArguments::Unbox(const Value* value) {
    const unsigned kind = value->kind;
    if (kind == 2) return reinterpret_cast<void*>(value->payload);
    if (kind == 7) return reinterpret_cast<void*>(value->payload + 0x10u);
    return nullptr;
}

void* BindingArguments::Function() const {
    const Value* const base = static_cast<volatile ValueStack*>(state_)->base;
    const auto* const closure = reinterpret_cast<const BindingClosure*>(base[-1].payload);
    if (closure->upvalueCount < 1) return nullptr;
    return Unbox(&closure->firstUpvalue);
}

Value* BindingArguments::Argument(unsigned index) const {
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    auto* const value = reinterpret_cast<Value*>(
        reinterpret_cast<unsigned>(stack->base) + index * sizeof(Value));
    if (reinterpret_cast<unsigned>(value) >= reinterpret_cast<unsigned>(stack->top)) return nullptr;
    return value;
}

void* BindingArguments::Object(unsigned index) const {
    const Value* const value = Argument(index);
    if (value == nullptr) return nullptr;
    void* const box = Unbox(value);
    if (box == nullptr) return nullptr;
    return *static_cast<void**>(box);
}

void* BindingArguments::SimulationObject(unsigned index) const {
    void* const key = Object(index);
    if (key == nullptr) return nullptr;
    auto* const first = *reinterpret_cast<SimulationEntry* const*>(
        NFS_AT(bss_0092FEB0, 4));
    const unsigned count = *reinterpret_cast<const unsigned*>(NFS_AT(bss_0092FEB0, 0xc));
    auto* const entry = static_cast<SimulationEntry*>(stl::FindPairByKey_5d51f0(
        first, reinterpret_cast<void*>(reinterpret_cast<unsigned>(first) + count * sizeof(SimulationEntry)),
        reinterpret_cast<unsigned>(key)));
    if (entry == nullptr) return nullptr;
    return entry->object;
}

float BindingArguments::Number(unsigned index) const {
    return state_->Number(static_cast<int>(index) + 1);
}

int BindingArguments::Integer(unsigned index) const {
    return math::IntegerConversion::ToInt32(Number(index));
}

unsigned BindingArguments::Boolean(unsigned index) const {
    const Value* const value = Argument(index);
    if (value == nullptr || value->kind == 0) return 0;
    if (value->kind == 1 && value->payload == 0) return 0;
    return 1;
}

const char* BindingArguments::Text(unsigned index) const {
    Value* const value = Argument(index);
    if (value == nullptr) return nullptr;
    if (value->kind != 4 && ScalarTextConversion::ConvertNumber(state_, value) == 0) return nullptr;
    return reinterpret_cast<const char*>(value->payload + 0x10u);
}

int BindingArguments::ReturnBoolean(unsigned char answer) const {
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    auto* const top = static_cast<volatile Value*>(stack->top);
    top->kind = 1;
    top->payload = answer != 0 ? 1u : 0u;
    stack->top = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(stack->top) + sizeof(Value));
    return 1;
}

int BindingArguments::ReturnInteger(int answer) const {
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    auto* const top = static_cast<volatile Value*>(stack->top);
    // Keep integer loading before the tag and binary32 rounding after it.
    __asm__ volatile("fildl %2\n\tmovl $3, %0\n\tfstps %1"
                     : "=m"(top->kind), "=m"(top->payload)
                     : "m"(answer)
                     : "st", "memory");
    stack->top = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(stack->top) + sizeof(Value));
    return 1;
}

int BindingArguments::ReturnNumber(long double answer) const {
    auto* const stack = static_cast<volatile ValueStack*>(state_);
    auto* const top = static_cast<volatile Value*>(stack->top);
    // The callback's x87 result narrows only after capturing the live top.
    __asm__ volatile("fldt %1\n\tfstps %0"
                     : "=m"(top->payload)
                     : "m"(answer)
                     : "st", "memory");
    top->kind = 3;
    stack->top = reinterpret_cast<Value*>(reinterpret_cast<unsigned>(stack->top) + sizeof(Value));
    return 1;
}

}  // namespace nfs::lua
