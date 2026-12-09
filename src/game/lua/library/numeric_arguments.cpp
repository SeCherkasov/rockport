#include "game/lua/library/argument_validation.h"
#include "game/lua/library/numeric_arguments.h"
#include "game/lua/state/value_stack.h"


namespace nfs::lua {
namespace {
// The native unordered comparison admits only zero, excluding NaNs. Keep
// FUCOMPP so signaling behavior and the F32 publication remain explicit.
bool IsZero(const volatile float& value) {
    unsigned char zero;
    asm volatile("fldz\n\tflds %[value]\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tsetnp %[zero]"
                 : [zero] "=qm"(zero)
                 : [value] "m"(value)
                 : "eax", "cc", "st", "st(1)");
    return zero != 0;
}
}

float NumericArguments::Check(ValueStack* state, int index) {
    ValueStack* volatile heldState = state;
    int volatile heldIndex = index;
    volatile float rounded = heldState->Number(heldIndex);
    if (IsZero(rounded) && !heldState->IsNumber(heldIndex)) {
        const char* const typeName = Value::KindLabel(3u);
        LibraryArgumentValidation::RejectType(heldState, heldIndex, typeName);
    }
    return rounded;
}

float NumericArguments::OptionalIncoming(volatile unsigned* arguments) {
    ValueStack* volatile heldState = reinterpret_cast<ValueStack*>(arguments[0]);
    int volatile heldIndex = __builtin_bit_cast(int, arguments[1]);
    Value* value;
    if (heldIndex > 0) {
        const unsigned base = reinterpret_cast<unsigned>(
            static_cast<volatile ValueStack*>(heldState)->base);
        const unsigned top = reinterpret_cast<unsigned>(
            static_cast<volatile ValueStack*>(heldState)->top);
        const unsigned address = base + static_cast<unsigned>(heldIndex) * 8u - 8u;
        value = address < top ? reinterpret_cast<Value*>(address) : nullptr;
    } else {
        value = heldState->PseudoIndex(heldIndex);
    }
    if (value == nullptr || __builtin_bit_cast(int, static_cast<volatile Value*>(value)->kind) <= 0) {
        // A pseudo-index lookup may change the original fallback cell.
        return *reinterpret_cast<const volatile float*>(arguments + 2);
    }
    return Check(heldState, heldIndex);
}

float NumericArguments::Optional(ValueStack*, int, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&OptionalIncoming) : "memory");
}
}  // namespace nfs::lua
