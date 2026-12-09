#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/debug/value_diagnostics.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/values/value_arithmetic.h"
#include "game/lua/values/binary_metamethod_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void CallTagMethod_6127a0(void*, const void*, const void*, const void*);
void RunError_613880(void*, const char*, ...);

namespace {
template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
const char* StringBytes(const Value* value) {
    return static_cast<const char*>(Offset(reinterpret_cast<void*>(Word(value, 4)), 0x10));
}
union ParsedNumber {
    float number;
    unsigned volatile bits;
};

Value* ToNumber(Value* value, Value* temporary, ParsedNumber& parsed) {
    const unsigned kind = Word(value, 0);
    if (kind == 3u) return value;
    if (kind != 4u) return nullptr;
    if (ScalarTextConversion::ParseNumber(StringBytes(value), &parsed.number) == 0) return nullptr;
    Field<unsigned>(temporary, 0) = 3u;
    Field<unsigned>(temporary, 4) = parsed.bits;
    return temporary;
}

struct ArithmeticOperands {
    const Value* left;
    const Value* right;
    Value* destination;
};
static_assert(offsetof(ArithmeticOperands, right) == 4);
static_assert(offsetof(ArithmeticOperands, destination) == 8);

// The destination tag can alias an operand: publish it before every FLD.
template<unsigned Event>
__attribute__((naked, noipa)) void NFS_STDCALL PublishArithmetic(const ArithmeticOperands*) {
    if constexpr (Event == 5) {
        asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%eax\n\t"
                     "movl 4(%ecx),%edx\n\tmovl 8(%ecx),%ecx\n\tmovl $3,(%ecx)\n\t"
                     "flds 4(%edx)\n\tfadds 4(%eax)\n\tfstps 4(%ecx)\n\tret $4");
    } else if constexpr (Event == 6) {
        asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%eax\n\t"
                     "movl 4(%ecx),%edx\n\tmovl 8(%ecx),%ecx\n\tmovl $3,(%ecx)\n\t"
                     "flds 4(%eax)\n\tfsubs 4(%edx)\n\tfstps 4(%ecx)\n\tret $4");
    } else if constexpr (Event == 7) {
        asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%eax\n\t"
                     "movl 4(%ecx),%edx\n\tmovl 8(%ecx),%ecx\n\tmovl $3,(%ecx)\n\t"
                     "flds 4(%edx)\n\tfmuls 4(%eax)\n\tfstps 4(%ecx)\n\tret $4");
    } else if constexpr (Event == 8) {
        asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%eax\n\t"
                     "movl 4(%ecx),%edx\n\tmovl 8(%ecx),%ecx\n\tmovl $3,(%ecx)\n\t"
                     "flds 4(%eax)\n\tfdivs 4(%edx)\n\tfstps 4(%ecx)\n\tret $4");
    }
}

void CallPower(ValueStack* state, Value* destination, Value* left, Value* right,
               ParsedNumber& scratch) {
    ValueStack* volatile heldState = state;
    Value* volatile heldDestination = destination;
    Value* volatile heldLeft = left;
    Value* volatile heldRight = right;
    const unsigned shared = Word(heldState, 0x10);
    void* const key = reinterpret_cast<void*>(Word(reinterpret_cast<void*>(shared), 0x78));
    void* const globals = reinterpret_cast<void*>(Word(heldState, 0x44));
    Value* const answer = TableKeyLookup::FindString(
        static_cast<TableStorage*>(globals), static_cast<const InternedString*>(key));
    const unsigned stack = Word(heldState, 0x1c);
    const unsigned methodKind = Word(answer, 0);
    const unsigned destinationOffset = reinterpret_cast<unsigned>(heldDestination) - stack;
    // Native reuses the parse-result word for the retained lookup answer.
    scratch.bits = reinterpret_cast<unsigned>(answer);
    if (methodKind != 6u) {
        RunError_613880(heldState,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A423C)));
    }
    Value* const method = reinterpret_cast<Value*>(scratch.bits);
    CallTagMethod_6127a0(heldState, method, heldLeft, heldRight);
    Value* const top = Field<Value*>(heldState, 8);
    const unsigned currentStack = Word(heldState, 0x1c);
    const unsigned kind = Word(top, 0);
    Value* const rebased = reinterpret_cast<Value*>(currentStack + destinationOffset);
    Field<unsigned>(rebased, 0) = kind;
    // The first publication may alias this source payload.
    Field<unsigned>(rebased, 4) = Word(top, 4);
}
}  // namespace

void ValueArithmetic::Execute(Value* left, Value* destination, ValueStack* state,
                              const ArithmeticArguments& arguments) {
    Value* volatile heldLeft = left;
    Value* volatile heldDestination = destination;
    ValueStack* volatile heldState = state;
    Value temporaryLeft;
    Value temporaryRight;
    ParsedNumber parsed;
    Value* const convertedLeft = ToNumber(heldLeft, &temporaryLeft, parsed);
    Value* convertedRight = nullptr;
    if (convertedLeft != nullptr) {
        Value* const right = arguments.right;
        convertedRight = ToNumber(right, &temporaryRight, parsed);
    }
    if (convertedRight != nullptr) {
        const int event = arguments.event;
        ArithmeticOperands operands{convertedLeft, convertedRight, heldDestination};
        switch (event) {
        case 5: PublishArithmetic<5>(&operands); return;
        case 6: PublishArithmetic<6>(&operands); return;
        case 7: PublishArithmetic<7>(&operands); return;
        case 8: PublishArithmetic<8>(&operands); return;
        case 9: CallPower(heldState, heldDestination, convertedLeft, convertedRight, parsed); return;
        default: return;
        }
    }

    const unsigned event = static_cast<unsigned>(arguments.event);
    Value* const right = arguments.right;
    if (BinaryMetamethodEvent::Run(heldState, heldLeft, right, heldDestination, event) != 0)
        return;
    const unsigned kind = Word(heldLeft, 0);
    const Value* subject = arguments.right;
    if (kind != 3u) {
        if (kind != 4u || ScalarTextConversion::ParseNumber(StringBytes(heldLeft), &parsed.number) == 0)
            subject = heldLeft;
    }
    ValueDiagnostics::RaiseTypeError(heldState, subject,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A41E4)));
}

void ValueArithmetic::ErrorArguments(ArithmeticErrorArguments& arguments) {
    const Value* volatile heldSubject = reinterpret_cast<const Value*>(arguments.firstWord);
    const unsigned kind = Word(heldSubject, 0);
    if (kind == 3u) {
        heldSubject = arguments.second;
    } else if (kind == 4u) {
        // 60B6F4: Parse writes directly over the original first-argument cell.
        float* const actualFirst =
            reinterpret_cast<float*>(const_cast<unsigned*>(&arguments.firstWord));
        if (ScalarTextConversion::ParseNumber(StringBytes(heldSubject), actualFirst) != 0)
            heldSubject = arguments.second;
    }
    ValueStack* const state = arguments.state;
    ValueDiagnostics::RaiseTypeError(state, heldSubject,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A41E4)));
}

void ValueArithmetic::Error(ValueStack*, const Value*, const Value*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueArithmetic::ErrorArguments) : "memory");
}

// EAX/ECX/EDI are held inputs; only right/event are original stack words.
NFS_TAKES_EAX_ECX_EDI_CDECL __attribute__((naked, noipa)) void Arith_60c200(
    unsigned char*, unsigned char*, void*, unsigned char*, int) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\tret"
                 : : "i"(&ValueArithmetic::Execute) : "memory");
}
__attribute__((naked, noipa)) void ArithError_60b6e0(void*, void*, void*) {
    asm volatile("jmp %P0" : : "i"(&ValueArithmetic::Error) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060c200, nfs::lua::Arith_60c200);
NFS_DIAGNOSTIC_CODE(0x0060c200, nfs::lua::Arith_60c200);
NFS_BIND_CODE(0x0060b6e0, nfs::lua::ArithError_60b6e0);
NFS_DIAGNOSTIC_CODE(0x0060b6e0, nfs::lua::ArithError_60b6e0);
