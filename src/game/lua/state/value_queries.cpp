#include "game/lua/input/parser_value_workspace.h"
#include "game/lua/state/value_stack.h"

#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::lua {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace value_kind_labels {
extern const char booleanAndNil[12] __asm__("rdata_008A3CE4");
extern const char userdata[] __asm__("rdata_008A3CD8");
extern const char number[] __asm__("rdata_008A3CD0");
extern const char string[] __asm__("rdata_008A3CC8");
extern const char table[] __asm__("rdata_008A3CC0");
extern const char function[] __asm__("rdata_008A3CB4");
extern const char thread[] __asm__("rdata_008A3CAC");
}  // namespace value_kind_labels
#endif

namespace {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
using namespace value_kind_labels;
const char* const kValueKindLabels[9] = {
    booleanAndNil + 8, booleanAndNil, userdata, number, string,
    table, function, userdata, thread,
};
static_assert(sizeof(kValueKindLabels) == 9 * 4);
#endif

Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(value) + bytes);
}

float MissingNumber() {
    return *reinterpret_cast<const volatile float*>(NFS_AT_INT(sharedFloatZero));
}

struct __attribute__((may_alias)) ClosureHeader {
    unsigned char unk_00[6];
    unsigned char native;
    unsigned char upvalueCount;
};
static_assert(offsetof(ClosureHeader, native) == 6);
static_assert(offsetof(ClosureHeader, upvalueCount) == 7);
}

Value* ValueStack::PseudoIndex(int index) {
    auto& state = *static_cast<volatile ValueStack*>(this);
    if (index > -10000) {
        return Offset(state.top, static_cast<unsigned>(index) * 8u);
    }
    if (index == -10001) return &globals;
    if (index == -10000) return &state.shared->registry;

    const auto* const frame = static_cast<const volatile Value*>(Offset(state.base, 0u - 8u));
    auto* const closure = reinterpret_cast<const volatile ClosureHeader*>(frame->payload);
    const int number = static_cast<int>(0u - 10001u - static_cast<unsigned>(index));
    if (number > closure->upvalueCount) return nullptr;
    return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(closure) +
                                    static_cast<unsigned>(number) * 8u + 8u);
}

Value* ValueStack::Find(int index) {
    Value* const value = Index(index);
    if (index > 0 && reinterpret_cast<unsigned>(value) >=
                         reinterpret_cast<unsigned>(static_cast<volatile ValueStack*>(this)->top)) {
        return nullptr;
    }
    return value;
}

int ValueStack::Kind(int index) {
    const auto* const value = static_cast<const volatile Value*>(Find(index));
    return value == nullptr ? -1 : static_cast<int>(value->kind);
}

const char* Value::KindLabel(unsigned kind) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    const unsigned names = reinterpret_cast<unsigned>(kValueKindLabels);
#else
    constexpr unsigned names = 0x008a3c88u;
#endif
    // The native lookup reads a full pointer word, with unchecked 32-bit indexing.
    return *reinterpret_cast<const char* const volatile*>(names + kind * 4u);
}

const char* ValueStack::KindName(int kind) {
    if (kind == -1) return reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A3EBC));
    return Value::KindLabel(static_cast<unsigned>(kind));
}

bool ValueStack::IsNativeFunction(int index) {
    const auto* const value = static_cast<const volatile Value*>(Find(index));
    if (value == nullptr || value->kind != 6u) return false;
    const auto* const closure = reinterpret_cast<const volatile ClosureHeader*>(value->payload);
    return closure->native != 0;
}

bool ValueStack::HasStringRepresentation(int index) {
    const auto* const value = static_cast<const volatile Value*>(Find(index));
    if (value == nullptr) return false;
    const unsigned kind = value->kind;
    return kind == 4u || kind == 3u;
}

bool ValueStack::IsUserData(int index) {
    const auto* const value = static_cast<const volatile Value*>(Find(index));
    if (value == nullptr) return false;
    const unsigned kind = value->kind;
    return kind == 7u || kind == 2u;
}

bool ValueStack::Boolean(int index) {
    const auto* const value = static_cast<const volatile Value*>(Find(index));
    if (value == nullptr) return false;
    const unsigned kind = value->kind;
    if (kind == 0u) return false;
    return kind != 1u || value->payload != 0u;
}

bool ValueStack::IsNumber(int index) {
    Value* const value = Find(index);
    if (value == nullptr) return false;
    if (static_cast<const volatile Value*>(value)->kind == 3u) return true;
    Value scratch;
    return ParserValueWorkspace::ResolveNumber(value, &scratch) != nullptr;
}

float ValueStack::Number(int index) {
    Value* value = Find(index);
    if (value == nullptr) return MissingNumber();
    Value scratch;
    if (static_cast<const volatile Value*>(value)->kind != 3u) {
        value = ParserValueWorkspace::ResolveNumber(value, &scratch);
        if (value == nullptr) return MissingNumber();
    }
    return std::bit_cast<float>(static_cast<const volatile Value*>(value)->payload);
}

void ValueStack::MoveTo(ValueStack* destination, int count) {
    auto& sourceState = *static_cast<volatile ValueStack*>(this);
    sourceState.top = Offset(sourceState.top, 0u - static_cast<unsigned>(count) * 8u);
    if (count <= 0) return;
    auto& destinationState = *static_cast<volatile ValueStack*>(destination);
    for (int index = 0; index < count; ++index) {
        const auto* const value = static_cast<const volatile Value*>(
            Offset(sourceState.top, static_cast<unsigned>(index) * 8u));
        const unsigned kind = value->kind;
        auto& target = *static_cast<volatile Value*>(destinationState.top);
        target.kind = kind;
        target.payload = value->payload;
        destinationState.top = Offset(destinationState.top, 8u);
    }
}

}  // namespace nfs::lua
