#include "game/lua/debug/bytecode_validation.h"
#include "game/lua/debug/call_inspection.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {

struct __attribute__((may_alias)) FindFrameArguments {
    ValueStack* volatile state;
    int volatile level;
    DebugFrameLocation* volatile location;
};
static_assert(sizeof(FindFrameArguments) == 12);
static_assert(offsetof(FindFrameArguments, level) == 4);
static_assert(offsetof(FindFrameArguments, location) == 8);

template <class T>
T Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

int __attribute__((noipa)) FindFrameIncoming(FindFrameArguments* incoming) {
    unsigned remaining = static_cast<unsigned>(incoming->level);
    ValueStack* const state = incoming->state;
    const auto& storage = *reinterpret_cast<const ThreadStorage*>(state);
    unsigned record = Bits(storage.current);
    if (Signed(remaining) > 0) {
        const unsigned oldest = Bits(storage.frames);
        do {
            if (record <= oldest) return 0;
            --remaining;
            const auto* const frame = reinterpret_cast<const CallFrame*>(record);
            if ((Read<unsigned char>(frame, 8) & 1u) == 0)
                remaining -= Read<unsigned>(frame, 0x14);
            record -= sizeof(CallFrame);
        } while (Signed(remaining) > 0);
    }
    // The terminal bound is sampled again, even if no record was traversed.
    const unsigned oldest = Bits(storage.frames);
    if (record == oldest) return 0;
    const int index = Signed(remaining) < 0 ? 0 : Signed(record - oldest) / 24;
    DebugFrameLocation* const location = incoming->location;
    static_cast<volatile DebugFrameLocation*>(location)->frameIndex = index;
    return 1;
}

}  // namespace

int __attribute__((naked, noipa)) CallInspection::FindFrame(
    ValueStack*, int, DebugFrameLocation*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&FindFrameIncoming) : "memory");
}

FunctionPrototype* CallInspection::ActivePrototype(const CallFrame* frame) {
    if ((Read<unsigned char>(frame, 8) & 1u) != 0) return nullptr;
    const Value* const base = frame->base;
    const void* const closure = Read<void*>(base, 0xfffffffcu);
    return Read<FunctionPrototype*>(closure, 0x0c);
}

int CallInspection::HasValidReturn(const FunctionPrototype* prototype) {
    if (Read<unsigned char>(prototype, 0x47) > 0xfa) return 0;
    const unsigned lines = prototype->lineNumberCount;
    const unsigned count = prototype->instructionCount;
    if (lines != count && lines != 0) return 0;
    const unsigned* const instructions = prototype->instructions;
    const unsigned char opcode = Read<unsigned char>(instructions, count * 4u - 4u);
    return (opcode & 0x3fu) == 0x1b ? 1 : 0;
}

int CallInspection::HasOpenResult(const FunctionPrototype* prototype, int instruction) {
    const unsigned* const instructions = prototype->instructions;
    const unsigned word = Read<unsigned>(instructions,
        static_cast<unsigned>(instruction) * 4u + 4u);
    const unsigned opcode = word & 0x3fu;
    if (opcode < 0x19) return 0;
    if (opcode <= 0x1b) return (word & 0xff8000u) == 0 ? 1 : 0;
    return opcode == 0x20 ? 1 : 0;
}

int CallInspection::IsOperandValid(const FunctionPrototype* prototype, int operand) {
    const unsigned char slots = Read<unsigned char>(prototype, 0x47);
    if (operand < static_cast<int>(slots)) return 1;
    if (operand < 0xfa) return 0;
    const unsigned constants = prototype->constantCount;
    return Signed(static_cast<unsigned>(operand) - 0xfau) < Signed(constants) ? 1 : 0;
}

unsigned CallInspection::LastInstruction(FunctionPrototype* prototype) {
    const int count = Signed(prototype->instructionCount);
    return BytecodeValidation::Inspect(prototype, count, 0xff);
}

const char* CallInspection::ConstantText(const FunctionPrototype* prototype, int operand) {
    const unsigned index = static_cast<unsigned>(operand) - 0xfau;
    // Native SUB/JS tests the wrapped result, including inputs near INT_MIN.
    if (Signed(index) >= 0) {
        const Value* const constants = prototype->constants;
        const auto* const entry = reinterpret_cast<const volatile Value*>(
            Bits(constants) + index * 8u);
        if (entry->kind == 4) {
            const unsigned payload = entry->payload;
            return reinterpret_cast<const char*>(payload + 0x10u);
        }
    }
    return reinterpret_cast<const char*>(::nfs::copy::raw::rdata_008A3EC8 + 0x0c);
}

int CallInspection::ContainsSlot(const ValueSlotRange* range, const Value* pointer) {
    const Value* slot = range->begin;
    const Value* const end = range->end;
    if (Bits(slot) >= Bits(end)) return 0;
    for (;;) {
        if (pointer == slot) return 1;
        slot = reinterpret_cast<const Value*>(Bits(slot) + 8u);
        if (Bits(slot) >= Bits(end)) return 0;
    }
}

}  // namespace nfs::lua
