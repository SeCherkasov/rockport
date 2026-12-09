#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/values/value_ordering.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/strings/packed_text_sequences.h"
#include "game/lua/state/metamethod_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void CallTagMethod_6127a0(void*, const void*, const void*, const void*);

namespace {
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}

void* EventName(ValueStack* state, unsigned event) {
    const unsigned shared = Word(state, 0x10);
    const unsigned address = shared + 0x54u + event * 4u;
    return reinterpret_cast<void*>(Word(reinterpret_cast<void*>(address), 0));
}

using CallMethod = void(void*, const void*, const void*, const void*);

Value* LookupMethod(const Value* value, void* name, bool& supported) {
    const unsigned kind = Word(value, 0);
    supported = kind == 5 || kind == 7;
    if (!supported) return nullptr;
    const void* object = reinterpret_cast<void*>(Word(value, 4));
    const void* table = reinterpret_cast<void*>(Word(object, 8));
    return TableKeyLookup::FindString(
        static_cast<TableStorage*>(const_cast<void*>(table)),
        static_cast<const InternedString*>(name));
}

int FailOrdering(ValueStack* state, const Value* left, const Value* right) {
    // A returning provider's EAX is an ordinary result, even on an error path.
    return RuntimeError::Ordering(state, left, right);
}

int CompareStringValues(const Value* left, const Value* right) {
    const auto* rightText = reinterpret_cast<const InternedString*>(Word(right, 4));
    const auto* leftText = reinterpret_cast<const InternedString*>(Word(left, 4));
    return PackedTextSequences::Compare(rightText, leftText);
}

// Keep ordered FCOMP and the native left-then-right loads. Its unordered and
// exception behavior must not become an unordered C++ comparison instruction.
__attribute__((naked, noipa)) int NumberLess(const Value*, const Value*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
                 "flds 4(%%eax)\n\tfcomps 4(%%edx)\n\tfnstsw %%ax\n\t"
                 "testb $5, %%ah\n\tsetnp %%al\n\tmovzbl %%al, %%eax\n\tret"
                 : : : "memory");
}

__attribute__((naked, noipa)) int NumberLessEqual(const Value*, const Value*) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
                 "flds 4(%%eax)\n\tfcomps 4(%%edx)\n\tfnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\tsetnp %%al\n\tmovzbl %%al, %%eax\n\tret"
                 : : : "memory");
}

// Internal callers lend a physical state/second pair to the same algorithm
// as the external custom-register front. It remains mutable across lookups.
__attribute__((naked, noipa)) int InvokeMethod(ValueStack*, const Value*,
                                              const Value*, unsigned) {
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\t"
                 "movl 12(%%esp), %%ecx\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl %%esp, %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 32(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $20, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -20\n\tret"
                 : : "i"(&ValueOrdering::OrderMethod) : "memory");
}
}  // namespace

Value* ValueOrdering::AgreedMethod(unsigned event, TableStorage* first,
                                  const OrderingMethodArguments& arguments) {
    unsigned volatile heldEvent = event;
    TableStorage* volatile heldFirst = first;
    const unsigned char bit = static_cast<unsigned char>(1u << (heldEvent & 31u));
    const unsigned char flags = heldFirst->cacheFlags;
    ValueStack* volatile heldState = arguments.state;
    Value* volatile found = nullptr;
    if ((flags & bit) == 0) {
        void* const name = EventName(heldState, heldEvent);
        Value* const entry = TableKeyLookup::FindString(
            heldFirst, static_cast<const InternedString*>(name));
        if (Word(entry, 0) == 0) {
            heldFirst->cacheFlags = static_cast<unsigned char>(flags | bit);
        } else {
            found = entry;
        }
    }
    if (found == nullptr) return nullptr;
    // Original S8 is read only after the first lookup and its cache store.
    TableStorage* const second = static_cast<TableStorage*>(arguments.second);
    if (heldFirst == second) return found;
    if ((second->cacheFlags & bit) != 0) return nullptr;
    void* const name = EventName(heldState, heldEvent);
    Value* const other = MetamethodRegistry::LookupCached(
        second, static_cast<int>(heldEvent), static_cast<const InternedString*>(name));
    if (other == nullptr) return nullptr;
    return found->RawEquals(*other) ? found : nullptr;
}

int ValueOrdering::OrderMethod(unsigned event, const Value* first,
                              const OrderingMethodArguments& arguments) {
    ValueStack* volatile heldState = arguments.state;
    const Value* volatile heldFirst = first;
    void* volatile name = EventName(heldState, event);
    bool supported;
    Value* volatile method = LookupMethod(heldFirst, name, supported);
    if (!supported || Word(method, 0) == 0) return -1;
    // 60813C samples the caller's second cell after the first lookup.
    const Value* const second = static_cast<const Value*>(arguments.second);
    Value* other = LookupMethod(second, name, supported);
    if (!supported) {
        other = reinterpret_cast<Value*>(NFS_AT(
            rdata_008A3C00, __builtin_offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
    }
    if (!method->RawEquals(*other)) return -1;
    // 608182 reads that actual cell again after both lookup/equality callbacks.
    Named<CallMethod>(&CallTagMethod_6127a0)(
        heldState, method, heldFirst, arguments.second);
    const void* top = reinterpret_cast<void*>(Word(heldState, 8));
    const unsigned kind = Word(top, 0);
    if (kind == 0) return 0;
    if (kind == 1 && Word(top, 4) == 0) return 0;
    return 1;
}

int ValueOrdering::LessThan(const OrderingComparisonArguments& arguments) {
    const Value* volatile right = arguments.right;
    const unsigned rightKind = Word(right, 0);
    const Value* volatile left = arguments.left;
    const unsigned leftKind = Word(left, 0);
    if (leftKind != rightKind) return FailOrdering(arguments.state, left, right);
    if (leftKind == 3) return NumberLess(left, right);
    if (leftKind == 4) return CompareStringValues(left, right) < 0 ? 1 : 0;
    ValueStack* volatile state = arguments.state;
    const int answer = InvokeMethod(state, left, right, 0x0b);
    if (answer != -1) return answer;
    return FailOrdering(state, left, right);
}

int ValueOrdering::LessEqual(const Value* left, const Value* right,
                            const OrderingStateArgument& argument) {
    const Value* volatile heldLeft = left;
    const Value* volatile heldRight = right;
    const unsigned leftKind = Word(heldLeft, 0);
    const unsigned rightKind = Word(heldRight, 0);
    ValueStack* volatile heldState = argument.state;
    if (leftKind != rightKind) return FailOrdering(heldState, heldLeft, heldRight);
    if (leftKind == 3) return NumberLessEqual(heldLeft, heldRight);
    if (leftKind == 4) return CompareStringValues(heldLeft, heldRight) <= 0 ? 1 : 0;
    const int direct = InvokeMethod(heldState, heldLeft, heldRight, 0x0c);
    if (direct != -1) return direct;
    const int reversed = InvokeMethod(heldState, heldRight, heldLeft, 0x0b);
    if (reversed != -1) return reversed == 0 ? 1 : 0;
    return FailOrdering(heldState, heldLeft, heldRight);
}

// The two original stack words stay in place while register inputs are copied
// into ordinary arguments. Every helper-owned push is represented in CFI.
NFS_TAKES_ESI_EDI_CDECL __attribute__((naked, noipa))
void* AgreedMethod_608060(unsigned, void*, void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&ValueOrdering::AgreedMethod) : "memory");
}

NFS_TAKES_ECX_EDI_CDECL __attribute__((naked, noipa))
int OrderMethod_608100(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&ValueOrdering::OrderMethod) : "memory");
}

__attribute__((naked, noipa)) int LessThan_608230(void*, void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueOrdering::LessThan) : "memory");
}

NFS_TAKES_EBX_ESI_CDECL __attribute__((naked, noipa))
int LessEqual_6082c0(void*, void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $12, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&ValueOrdering::LessEqual) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00608060, nfs::lua::AgreedMethod_608060);
NFS_DIAGNOSTIC_CODE(0x00608060, nfs::lua::AgreedMethod_608060);
NFS_BIND_CODE(0x00608100, nfs::lua::OrderMethod_608100);
NFS_DIAGNOSTIC_CODE(0x00608100, nfs::lua::OrderMethod_608100);
NFS_BIND_CODE(0x00608230, nfs::lua::LessThan_608230);
NFS_DIAGNOSTIC_CODE(0x00608230, nfs::lua::LessThan_608230);
NFS_BIND_CODE(0x006082c0, nfs::lua::LessEqual_6082c0);
NFS_DIAGNOSTIC_CODE(0x006082c0, nfs::lua::LessEqual_6082c0);
