#include "game/lua/bindings/user_data_bindings.h"
#include "game/lua/library/argument_validation.h"
#include "game/lua/values/value_comparison.h"
#include "game/lua/values/value_ordering.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
int Equal_608360(void*, const void*, const void*);
void CallTagMethod_6127a0(void*, const void*, const void*, const void*);

namespace {
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}
volatile unsigned& Word(void* base, unsigned offset) {
    return *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(base) + offset);
}

Value* ResolveIndex(ValueStack* state, int index) {
    if (index <= 0) return state->PseudoIndex(index);
    const unsigned base = Word(state, 0x0c);
    const unsigned slot = base + static_cast<unsigned>(index) * 8u - 8u;
    const unsigned top = Word(state, 8);
    return slot < top ? reinterpret_cast<Value*>(slot) : nullptr;
}

// 6040F0 accepts EAX/ESI, with only AL significant on return. Preserve the
// C++ caller's ESI while reusing that established boundary.
__attribute__((naked, noipa)) unsigned char RuntimeParent(void*, void*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -8\n\t"
                 "movl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%esi\n\t"
                 "call " NFS_ASM_CODE(6308080) "\n\t"
                 "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : : "memory");
}

}  // namespace

int ValueComparison::IndexedRawEqual(const IndexedComparisonArguments& arguments) {
    const int firstIndex = arguments.first;
    ValueStack* volatile heldState = arguments.state;
    Value* volatile first = ResolveIndex(heldState, firstIndex);
    // Native 60AF27 reloads original SC after the first possible callback.
    const int secondIndex = arguments.second;
    Value* const second = ResolveIndex(heldState, secondIndex);
    if (first == nullptr || second == nullptr) return 0;
    return first->RawEquals(*second) ? 1 : 0;
}

int ValueComparison::IndexedEqual(const IndexedComparisonArguments& arguments) {
    const int firstIndex = arguments.first;
    ValueStack* volatile heldState = arguments.state;
    Value* volatile first = ResolveIndex(heldState, firstIndex);
    const int secondIndex = arguments.second;
    Value* const second = ResolveIndex(heldState, secondIndex);
    if (first == nullptr || second == nullptr) return 0;
    const unsigned firstKind = static_cast<const volatile Value*>(first)->kind;
    if (firstKind != static_cast<const volatile Value*>(second)->kind) return 0;
    return Equal_608360(heldState, first, second) != 0 ? 1 : 0;
}

int ValueComparison::Equal(const ValueEqualityArguments& arguments) {
    const Value* volatile left = arguments.left;
    const unsigned kind = Word(left, 0);
    if (kind == 0) return 1;
    if (kind == 3) {
        const Value* const right = arguments.right;
        const auto& rightNumber = *reinterpret_cast<const volatile float*>(
            reinterpret_cast<const unsigned char*>(right) + 4);
        const auto& leftNumber = *reinterpret_cast<const volatile float*>(
            reinterpret_cast<const unsigned char*>(left) + 4);
        unsigned short status;
        asm volatile("flds %1\n\tflds %2\n\tfucompp\n\tfnstsw %%ax"
            : "=a"(status) : "m"(rightNumber), "m"(leftNumber)
            : "memory", "st", "st(1)");
        return (status & 0x4400) == 0x4000 ? 1 : 0;
    }
    if (kind != 5 && kind != 7) {
        const Value* const right = arguments.right;
        const unsigned rightPayload = Word(right, 4);
        return Word(left, 4) == rightPayload ? 1 : 0;
    }

    const Value* const right = arguments.right;
    const unsigned first = Word(left, 4);
    const unsigned second = Word(right, 4);
    if (first == second) return 1;
    auto* const secondTable = reinterpret_cast<TableStorage*>(
        Word(reinterpret_cast<const void*>(second), 8));
    ValueStack* volatile state = arguments.state;
    auto* const firstTable = reinterpret_cast<TableStorage*>(
        Word(reinterpret_cast<const void*>(first), 8));
    OrderingMethodArguments methodArguments{state, secondTable};
    Value* const method = ValueOrdering::AgreedMethod(4, firstTable, methodArguments);
    if (method == nullptr) return 0;
    // The agreement lookup can change the original incoming right cell.
    CallTagMethod_6127a0(state, method, left, arguments.right);
    const void* const answer = reinterpret_cast<const void*>(Word(state, 8));
    const unsigned answerKind = Word(answer, 0);
    if (answerKind == 0) return 0;
    return answerKind != 1 || Word(answer, 4) != 0 ? 1 : 0;
}

int ValueComparison::RuntimeInstanceEqual(ValueStack* state) {
    ValueStack* volatile heldState = state;
    const auto* name = reinterpret_cast<const char*>(NFS_AT(rdata_008A3A3C));
    const auto* expected = reinterpret_cast<const char*>(NFS_AT(rdata_008A47D4));
    void* volatile first = ::nfs::lua::UserDataBindings::MatchType(static_cast<::nfs::lua::ValueStack*>(heldState), 1, name);
    void* volatile second = ::nfs::lua::UserDataBindings::MatchType(static_cast<::nfs::lua::ValueStack*>(heldState), 2, name);
    // Both checks precede either error. A returning error does not repair a
    // null userdata or skip the native dereference below.
    if (first == nullptr) {
        LibraryArgumentValidation::RejectArgument(heldState, 1, expected);
        first = Opaque(first);
    }
    if (second == nullptr) {
        LibraryArgumentValidation::RejectArgument(heldState, 2, expected);
        second = Opaque(second);
    }
    void* const parent = reinterpret_cast<void*>(Word(first, 0));
    void* const child = reinterpret_cast<void*>(Word(second, 0));
    const unsigned char result = RuntimeParent(parent, child);
    void* const top = reinterpret_cast<void*>(Word(heldState, 8));
    Word(top, 0) = 1u;
    Word(top, 4) = result != 0 ? 1u : 0u;
    // The publication can alias state.top, so the increment reads it again.
    Word(heldState, 8) = Word(heldState, 8) + 8u;
    return 1;
}

// 60AF00: preserve original S4/S8/SC, especially the late second-index cell.
__attribute__((naked, noipa)) int RawEqual_60af00(void*, int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueComparison::IndexedRawEqual) : "memory");
}

__attribute__((naked, noipa)) int Equal_60af70(void*, int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueComparison::IndexedEqual) : "memory");
}

__attribute__((naked, noipa)) int Equal_608360(void*, const void*, const void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueComparison::Equal) : "memory");
}

int RuntimeEqual_61be80(void* state) {
    return ValueComparison::RuntimeInstanceEqual(static_cast<ValueStack*>(state));
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060af00, nfs::lua::RawEqual_60af00);
NFS_DIAGNOSTIC_CODE(0x0060af00, nfs::lua::RawEqual_60af00);
NFS_BIND_CODE(0x0060af70, nfs::lua::Equal_60af70);
NFS_DIAGNOSTIC_CODE(0x0060af70, nfs::lua::Equal_60af70);
NFS_BIND_CODE(0x00608360, nfs::lua::Equal_608360);
NFS_DIAGNOSTIC_CODE(0x00608360, nfs::lua::Equal_608360);
NFS_BIND_CODE(0x0061be80, nfs::lua::RuntimeEqual_61be80);
NFS_DIAGNOSTIC_CODE(0x0061be80, nfs::lua::RuntimeEqual_61be80);
