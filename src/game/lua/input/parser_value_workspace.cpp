#include "game/lua/input/parser_value_workspace.h"
#include "game/lua/values/scalar_text_conversion.h"

namespace nfs::lua {
namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile RawWord*>(address);
}
}

Value* ParserValueWorkspace::ResolveIncoming(volatile unsigned* arguments) {
    const unsigned input = arguments[0];
    const unsigned kind = ReadWord(input);
    if (kind == 3u) return reinterpret_cast<Value*>(input);
    if (kind != 4u) return nullptr;

    const unsigned text = ReadWord(input + 4u) + 0x10u;
    if (ScalarTextConversion::ParseNumber(
            reinterpret_cast<const char*>(text),
            reinterpret_cast<float*>(const_cast<unsigned*>(arguments))) == 0)
        return nullptr;

    Value* const scratch = reinterpret_cast<Value*>(arguments[1]);
    const unsigned number = arguments[0];
    auto& result = *static_cast<volatile Value*>(scratch);
    result.kind = 3;
    result.payload = number;
    return scratch;
}

Value* __attribute__((naked, noipa)) ParserValueWorkspace::ResolveNumber(Value*, Value*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[resolve]\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [resolve] "i" (&ParserValueWorkspace::ResolveIncoming) : "memory");
}

ParserInputRecord* ParserInputRecord::InitializeIncoming(
    ParserInputRecord* record, volatile unsigned* arguments) {
    const unsigned first = ReadWord(arguments[0]);
    // Hold the second source pointer before the first store can alias its cell.
    const unsigned pair = arguments[1];
    record->first = first;
    record->pair[0] = ReadWord(pair);
    record->pair[1] = ReadWord(pair + 4u);
    return record;
}

ParserInputRecord* NFS_THISCALL __attribute__((naked, noipa))
ParserInputRecord::Initialize(ParserInputRecord*, const unsigned*, const unsigned*) {
    asm volatile(
        "leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[initialize]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [initialize] "i" (&ParserInputRecord::InitializeIncoming) : "memory");
}
} // namespace nfs::lua
