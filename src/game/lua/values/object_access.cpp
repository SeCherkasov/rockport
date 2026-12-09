#include "game/lua/values/object_access.h"
#include "game/lua/memory/closure.h"
#include "game/lua/memory/user_data.h"

namespace nfs::lua {
namespace {

struct IdentityArguments {
    ValueStack* volatile state;
    int volatile index;
};
static_assert(sizeof(IdentityArguments) == 8);

void* __attribute__((noipa)) IdentityArgumentsBody(IdentityArguments* arguments) {
    ValueStack* const state = arguments->state;
    const int index = arguments->index;
    const auto* const value = static_cast<const volatile Value*>(state->Find(index));
    if (value == nullptr) return nullptr;
    switch (value->kind) {
        case 2:
        case 7:
            // A second lookup is observable when the pseudo-index callback runs.
            return ObjectAccess::UserDataPointer(state, index);
        case 5:
        case 6:
        case 8:
            return reinterpret_cast<void*>(value->payload);
        default:
            return nullptr;
    }
}

}  // namespace

void* ObjectAccess::NativeFunction(ValueStack* state, int index) {
    const auto* const value = static_cast<const volatile Value*>(state->Find(index));
    if (value == nullptr || value->kind != 6) return nullptr;
    auto* const closure = reinterpret_cast<NativeClosure*>(value->payload);
    if (closure->header.isNative == 0) return nullptr;
    return closure->function;
}

void* ObjectAccess::UserDataPointer(ValueStack* state, int index) {
    const auto* const value = static_cast<const volatile Value*>(state->Find(index));
    if (value == nullptr) return nullptr;
    const unsigned kind = value->kind;
    if (kind == 2) return reinterpret_cast<void*>(value->payload);
    if (kind == 7) return reinterpret_cast<void*>(value->payload + 0x10u);
    return nullptr;
}

unsigned ObjectAccess::UserDataSize(ValueStack* state, int index) {
    const auto* const value = static_cast<const volatile Value*>(state->Find(index));
    if (value == nullptr) return 0;
    const unsigned kind = value->kind;
    if (kind == 2) return 4;
    if (kind == 7) return reinterpret_cast<UserData*>(value->payload)->payloadSize;
    return 0;
}

ValueStack* ObjectAccess::Thread(ValueStack* state, int index) {
    const auto* const value = static_cast<const volatile Value*>(state->Find(index));
    if (value == nullptr || value->kind != 8) return nullptr;
    return reinterpret_cast<ValueStack*>(value->payload);
}

void* __attribute__((naked, noipa)) ObjectAccess::Identity(ValueStack*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&IdentityArgumentsBody) : "memory");
}

}  // namespace nfs::lua
