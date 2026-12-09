#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/debug/value_diagnostics.h"
#include "game/lua/state/metamethod_invocation.h"
#include "game/lua/state/call_execution.h"
#include "game/lua/state/call_frame_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    unsigned char unk_0c[4];
    void* volatile shared;
    unsigned char unk_14[4];
    Value* volatile limit;
    Value* volatile values;
};
struct __attribute__((may_alias)) BinaryArguments {
    ValueStack* volatile state;
    const Value* volatile method;
    const Value* volatile first;
    const Value* volatile second;
};
struct Resolution {
    ValueStack* state;
    Value* callable;
};
static_assert(offsetof(State, shared) == 0x10);
static_assert(offsetof(State, limit) == 0x18);
static_assert(offsetof(State, values) == 0x1c);
static_assert(sizeof(BinaryArguments) == 16);
State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
volatile Value& Cell(Value* value) { return *value; }
const volatile Value& Cell(const Value* value) { return *value; }
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
Value* Offset(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Bits(value) + bytes);
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }

// The table and userdata paths publish the key at different native points.
const Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
FindCallMethod(const Value* callable, const void* name, unsigned kind) {
    const Value* method;
    asm volatile("cmpl $5,%4\n\tjne 1f\n\t"
                 "movl 4(%%esi),%%eax\n\tpushl %%edi\n\t"
                 "movl 8(%%eax),%%ecx\n\tpushl %%ecx\n\tjmp 2f\n\t"
                 "1: pushl %%edi\n\tmovl 4(%%esi),%%ecx\n\t"
                 "movl 8(%%ecx),%%edx\n\tpushl %%edx\n\t"
                 "2: call %P1\n\taddl $8,%%esp"
                 : "=a"(method)
                 : "i"(&TableKeyLookup::FindString), "S"(callable), "D"(name), "m"(kind)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return method;
}

Value* __attribute__((noipa)) ResolveFrame(Resolution* frame) {
    ValueStack* const state = frame->state;
    Value* const callable = frame->callable;
    void* const shared = View(state).shared;
    const void* const name = *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(shared) + 0x8c);
    const unsigned kind = Cell(callable).kind;
    const Value* const method = kind == 5 || kind == 7
        ? FindCallMethod(callable, name, kind)
        : reinterpret_cast<const Value*>(NFS_AT(rdata_008A3C00, 0x5c));
    const unsigned offset = Bits(callable) - Bits(View(state).values);
    if (Cell(method).kind != 6)
        ValueDiagnostics::RaiseTypeError(
            state, callable, reinterpret_cast<const char*>(NFS_AT(rdata_008A41FC)));
    Value* slot = View(state).top;
    while (Bits(slot) > Bits(callable)) {
        Value* const previous = Offset(slot, 0xfffffff8u);
        Cell(slot).kind = Cell(previous).kind;
        Cell(slot).payload = Cell(previous).payload;
        slot = previous;
    }
    const unsigned limit = Bits(View(state).limit);
    const int room = Signed(limit - Bits(View(state).top));
    if (room <= 8) CallFrameStorage::GrowValues(state, 1);
    Value* const top = View(state).top;
    Value* const values = View(state).values;
    View(state).top = Offset(top, 8);
    const unsigned methodKind = Cell(method).kind;
    Value* const moved = Offset(values, offset);
    Cell(moved).kind = methodKind;
    Cell(moved).payload = Cell(method).payload;
    return moved;
}

// The fresh result top is read while all three call arguments remain pending.
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
CallAndPopResult(ValueStack* state, Value* function) {
    Value* result;
    asm volatile("pushl $1\n\tpushl %3\n\tpushl %%esi\n\tcall %P1\n\t"
                 "movl 8(%%esi),%%eax\n\tsubl $8,%%eax\n\t"
                 "addl $12,%%esp\n\tmovl %%eax,8(%%esi)"
                 : "=a"(result)
                 : "i"(&CallExecution::Call), "S"(state), "m"(function)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

Value* __attribute__((noipa)) InvokeBinaryArguments(BinaryArguments* incoming) {
    const Value* const method = incoming->method;
    const unsigned methodKind = Cell(method).kind;
    ValueStack* const state = incoming->state;
    Value* slot = View(state).top;
    Cell(slot).kind = methodKind;
    Cell(slot).payload = Cell(method).payload;
    slot = View(state).top;
    const Value* const first = incoming->first;
    const unsigned firstKind = Cell(first).kind;
    Cell(Offset(slot, 8)).kind = firstKind;
    Cell(Offset(slot, 8)).payload = Cell(first).payload;
    slot = View(state).top;
    const Value* const second = incoming->second;
    const unsigned secondKind = Cell(second).kind;
    Cell(Offset(slot, 16)).kind = secondKind;
    Cell(Offset(slot, 16)).payload = Cell(second).payload;
    const unsigned limit = Bits(View(state).limit);
    const int room = Signed(limit - Bits(View(state).top));
    if (room <= 24) CallFrameStorage::GrowValues(state, 3);
    Value* const top = Offset(View(state).top, 24);
    View(state).top = top;
    return CallAndPopResult(state, Offset(top, 0xffffffe8u));
}
}  // namespace

Value* MetamethodInvocation::ResolveCallable(ValueStack* state, Value* callable) {
    Resolution frame{state, callable};
    return ResolveFrame(&frame);
}
Value* __attribute__((naked, noipa)) MetamethodInvocation::InvokeBinary(
    ValueStack*, const Value*, const Value*, const Value*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&InvokeBinaryArguments) : "memory");
}
}  // namespace nfs::lua
