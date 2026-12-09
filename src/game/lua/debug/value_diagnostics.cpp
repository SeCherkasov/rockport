#include "game/lua/debug/value_diagnostics.h"

#include "game/lua/debug/bytecode_validation.h"
#include "game/lua/debug/call_inspection.h"
#include "game/lua/debug/variable_inspection.h"
#include "game/lua/errors/runtime_error.h"
#include "game/lua/original_data/objects.h"
#include "core/original.h"

namespace nfs::lua {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
unsigned Bits(const void* value) { return reinterpret_cast<unsigned>(value); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
FunctionPrototype* PrototypeAtBits(unsigned base) {
    auto* closure = reinterpret_cast<void*>(*reinterpret_cast<volatile unsigned*>(base - 4));
    return Field<FunctionPrototype*>(closure, 0x0c);
}
const char* Literal(unsigned address) { return reinterpret_cast<const char*>(address); }
void StoreName(volatile unsigned* cells, const char* text) {
    auto* out = reinterpret_cast<const char* volatile*>(cells[1]);
    *out = text;
}
// The late-bound program counter cells occupy the existing unknown frame tail.
unsigned CurrentInstruction(CallFrame* frame, Value* heldBase, unsigned flags) {
    if ((flags & 1u) != 0) return 0xffffffffu;
    if ((flags & 2u) != 0) {
        auto* actual = Field<unsigned*>(frame, 0x10);
        Field<unsigned>(frame, 0x0c) = *reinterpret_cast<volatile unsigned*>(actual);
    }
    FunctionPrototype* const refreshed = PrototypeAtBits(Bits(heldBase));
    const unsigned saved = Field<unsigned>(frame, 0x0c);
    const unsigned bytes = saved - Bits(refreshed->instructions);
    return static_cast<unsigned>(Signed(bytes) >> 2) - 1u;
}
}  // namespace

const char* ValueDiagnostics::Describe(CallFrame* frame, int index, const char** name) {
    volatile unsigned cells[2] = {static_cast<unsigned>(index), Bits(name)};
    return DescribeIncoming(frame, cells);
}

const char* __attribute__((noipa)) ValueDiagnostics::DescribeIncoming(
        CallFrame* frame, volatile unsigned* cells) {
    const unsigned initialFlags = Field<unsigned char>(frame, 8);
    int index = Signed(cells[0]);
    if ((initialFlags & 1u) != 0) return nullptr;
    for (;;) {
        Value* const base = frame->base;
        FunctionPrototype* const prototype = PrototypeAtBits(Bits(base));
        const unsigned flags = frame->state;
        const int position = Signed(CurrentInstruction(frame, base, flags));
        const char* const local = VariableInspection::FindLocal(
            prototype, Signed(static_cast<unsigned>(index) + 1u), position);
        StoreName(cells, local);
        if (local != nullptr) return Literal(NFS_AT_INT(rdata_008A4190));

        const unsigned instruction = BytecodeValidation::Inspect(prototype, position, index);
        switch (instruction & 0x3fu) {
        case 0: {
            const int from = static_cast<int>((instruction >> 15) & 0x1ffu);
            const int to = static_cast<int>(instruction >> 24);
            if (from >= to) return nullptr;
            if ((Field<unsigned char>(frame, 8) & 1u) != 0) return nullptr;
            index = from;
            break;
        }
        case 5: {
            Value* const constants = prototype->constants;
            const unsigned slot = (instruction >> 6) & 0x3ffffu;
            const unsigned payload = Field<unsigned>(constants, slot * 8u + 4u);
            StoreName(cells, Literal(payload + 0x10u));
            return Literal(NFS_AT_INT(rdata_008A4188));
        }
        case 6:
        case 11: {
            const char* const text = CallInspection::ConstantText(
                prototype, static_cast<int>((instruction >> 6) & 0x1ffu));
            StoreName(cells, text);
            return (instruction & 0x3fu) == 6
                ? Literal(NFS_AT_INT(rdata_008A4180)) : Literal(NFS_AT_INT(rdata_008A4178));
        }
        default: return nullptr;
        }
    }
}

int __attribute__((noipa)) ValueDiagnostics::RaiseIncoming(volatile unsigned* cells) {
    auto* const value = reinterpret_cast<const Value*>(cells[1]);
    const unsigned tag = reinterpret_cast<const volatile Value*>(value)->kind;
    auto* const state = reinterpret_cast<ValueStack*>(cells[0]);
    auto* const frame = Field<CallFrame*>(state, 0x14);
    const char* const kind = Value::KindLabel(tag);
    const char* name = nullptr;
    unsigned slot = Bits(frame->base);
    const unsigned end = Bits(frame->top);
    while (slot < end) {
        if (slot == Bits(value)) {
            const unsigned bytes = slot - Bits(Field<Value*>(state, 0x0c));
            const int index = Signed(bytes) >> 3;
            const char* const origin = Describe(frame, index, &name);
            if (origin != nullptr) {
                const char* const operation = reinterpret_cast<const char*>(cells[2]);
                RuntimeError::Format(state, Literal(NFS_AT_INT(rdata_008A4198)),
                                     operation, origin, name, kind);
            }
            break;
        }
        slot += 8u;
    }
    const char* const operation = reinterpret_cast<const char*>(cells[2]);
    RuntimeError::Format(state, Literal(NFS_AT_INT(rdata_008A41BC)), operation, kind);
}

int ValueDiagnostics::RaiseTypeError(ValueStack*, const Value*, const char*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueDiagnostics::RaiseIncoming) : "memory");
}
}  // namespace nfs::lua
