#include "game/lua/debug/caller_function_names.h"
#include "game/lua/debug/value_diagnostics.h"
#include "game/lua/memory/function_prototype.h"

namespace nfs::lua {
namespace {
// Observed tail of the existing 0x18-byte CallFrame, not a new frame layout.
struct __attribute__((may_alias)) CallerFrameView {
    Value* volatile base;
    unsigned char unk_04[4];
    unsigned volatile flags;
    unsigned volatile savedPc;
    unsigned* volatile activePc;
    int volatile tailCalls;
};
static_assert(sizeof(CallerFrameView) == sizeof(CallFrame));
static_assert(offsetof(CallerFrameView, flags) == 8);
static_assert(offsetof(CallerFrameView, savedPc) == 0x0c);
static_assert(offsetof(CallerFrameView, activePc) == 0x10);
static_assert(offsetof(CallerFrameView, tailCalls) == 0x14);

CallerFrameView& View(CallFrame* frame) {
    return *reinterpret_cast<CallerFrameView*>(frame);
}
using RawWord __attribute__((may_alias)) = unsigned;
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned char FlagsByte(CallFrame* frame) {
    return *reinterpret_cast<const volatile unsigned char*>(Bits(frame) + 8u);
}
FunctionPrototype* Prototype(CallFrame* frame) {
    Value* const base = View(frame).base;
    const unsigned closure = *reinterpret_cast<const volatile RawWord*>(Bits(base) - 4u);
    return *reinterpret_cast<FunctionPrototype* const volatile*>(closure + 0x0cu);
}
}  // namespace

CallFrame* CallerFunctionNames::FindCaller(CallFrame* frame) {
    if ((FlagsByte(frame) & 1u) == 0 && View(frame).tailCalls > 0) return nullptr;
    auto* const caller = reinterpret_cast<CallFrame*>(Bits(frame) - sizeof(CallFrame));
    if ((FlagsByte(caller) & 1u) != 0) return nullptr;
    return caller;
}

unsigned CallerFunctionNames::InstructionIndex(CallFrame* caller, unsigned flags) {
    // The DWORD sample is later than the initial caller BYTE test.
    if ((flags & 1u) != 0) return 0xffffffffu;
    auto& frame = View(caller);
    if ((flags & 2u) != 0) {
        unsigned* const active = frame.activePc;
        frame.savedPc = *reinterpret_cast<const volatile RawWord*>(active);
    }
    FunctionPrototype* const prototype = Prototype(caller);
    const unsigned saved = frame.savedPc;
    const unsigned code = Bits(prototype->instructions);
    const int bytes = __builtin_bit_cast(int, saved - code);
    return static_cast<unsigned>(bytes >> 2) - 1u;
}

unsigned CallerFunctionNames::ReadInstruction(CallFrame* caller, unsigned index) {
    // Synchronizing savedPc can alias frame/closure fields, so reload this chain.
    FunctionPrototype* const prototype = Prototype(caller);
    unsigned* const instructions = prototype->instructions;
    return *reinterpret_cast<const volatile RawWord*>(Bits(instructions) + index * 4u);
}

const char* CallerFunctionNames::Resolve(CallFrame* frame, const char** name) {
    const char** volatile nameCell = name;
    return ResolveIncoming(frame, nameCell);
}

const char* CallerFunctionNames::ResolveIncoming(
    CallFrame* frame, const char** const volatile& nameCell) {
    CallFrame* const caller = FindCaller(frame);
    if (caller == nullptr) return nullptr;
    const unsigned flags = View(caller).flags;
    const unsigned index = InstructionIndex(caller, flags);
    const unsigned instruction = ReadInstruction(caller, index);
    const unsigned opcode = instruction & 0x3fu;
    if (opcode != 0x19u && opcode != 0x1au) return nullptr;
    // The native out-pointer word is consumed only after the PC publication.
    return ValueDiagnostics::Describe(caller, static_cast<int>(instruction >> 24), nameCell);
}

}  // namespace nfs::lua
