#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/values/binary_metamethod_event.h"
#include "game/lua/state/metamethod_invocation.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) State {
    unsigned char unk_00[8];
    Value* volatile top;
    unsigned char unk_0c[4];
    void* volatile shared;
    unsigned char unk_14[8];
    Value* volatile values;
};
struct __attribute__((may_alias)) Arguments {
    ValueStack* volatile state;
    const Value* volatile left;
    const Value* volatile right;
    Value* volatile destination;
    unsigned volatile event;
};
struct EventFrame {
    ValueStack* state;
    const Value* left;
    Arguments* incoming;
    const void* name;
    unsigned destinationOffset;
    unsigned leftKind;
};
struct MethodLookup {
    const Value* method;
    unsigned kind;
};
static_assert(offsetof(State, top) == 8);
static_assert(offsetof(State, shared) == 0x10);
static_assert(offsetof(State, values) == 0x1c);
static_assert(sizeof(Arguments) == 20);
static_assert(offsetof(Arguments, destination) == 12);
static_assert(offsetof(Arguments, event) == 16);
static_assert(sizeof(MethodLookup) == 8);
State& View(ValueStack* state) { return *reinterpret_cast<State*>(state); }
const volatile Value& Cell(const Value* value) { return *value; }
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }

// The left lookup samples the returned tag while both arguments remain pending.
MethodLookup __attribute__((noipa, optimize("no-omit-frame-pointer")))
FindLeftMethod(const Value* operand, const void* name) {
    MethodLookup result;
    asm volatile("movl 4(%%esi),%%eax\n\tmovl 8(%%eax),%%ecx\n\t"
                 "pushl %%edi\n\tpushl %%ecx\n\tcall %P2\n\t"
                 "movl (%%eax),%%edx\n\taddl $8,%%esp"
                 : "=a"(result.method), "=d"(result.kind)
                 : "i"(&TableKeyLookup::FindString), "S"(operand), "D"(name)
                 : "ecx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// The right lookup removes its arguments before the caller samples the tag.
const Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
FindRightMethod(const Value* operand, const void* name) {
    const Value* method;
    asm volatile("movl 4(%%esi),%%eax\n\tmovl 8(%%eax),%%ecx\n\t"
                 "pushl %%edi\n\tpushl %%ecx\n\tcall %P1\n\taddl $8,%%esp"
                 : "=a"(method)
                 : "i"(&TableKeyLookup::FindString), "S"(operand), "D"(name)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return method;
}

// Read the fresh stack and tag before removing the four invocation arguments.
// The payload read follows the destination tag store, including overlapping cells.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
InvokeAndStore(ValueStack* state, const Value* method, const Value* left,
               const Value* right, unsigned destinationOffset) {
    int result;
    asm volatile("pushl %5\n\tpushl %4\n\tpushl %3\n\tpushl %%esi\n\t"
                 "call %P1\n\tmovl 8(%%esi),%%ecx\n\tmovl 28(%%esi),%%eax\n\t"
                 "movl (%%ecx),%%edx\n\taddl $16,%%esp\n\taddl %6,%%eax\n\t"
                 "movl %%edx,(%%eax)\n\tmovl 4(%%ecx),%%edx\n\t"
                 "movl %%edx,4(%%eax)\n\tmovl $1,%%eax"
                 : "=a"(result)
                 : "i"(&MetamethodInvocation::InvokeBinary), "S"(state),
                   "m"(method), "m"(left), "m"(right), "m"(destinationOffset)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

int __attribute__((noipa)) RunResolved(EventFrame* frame) {
    const Value* method;
    bool needsRight = true;
    if (frame->leftKind == 5 || frame->leftKind == 7) {
        const MethodLookup found = FindLeftMethod(frame->left, frame->name);
        method = found.method;
        needsRight = found.kind == 0;
    }
    if (needsRight) {
        const Value* const right = frame->incoming->right;
        const unsigned kind = Cell(right).kind;
        if (kind != 5 && kind != 7) return 0;
        method = FindRightMethod(right, frame->name);
    }
    if (Cell(method).kind != 6) return 0;
    const Value* const right = frame->incoming->right;
    return InvokeAndStore(frame->state, method, frame->left, right,
                          frame->destinationOffset);
}

int __attribute__((noipa)) RunArguments(Arguments* incoming) {
    const unsigned event = incoming->event;
    const Value* const left = incoming->left;
    ValueStack* const state = incoming->state;
    void* const shared = View(state).shared;
    const void* const name = *reinterpret_cast<void* const volatile*>(
        Bits(shared) + event * 4u + 0x54u);
    Value* const values = View(state).values;
    const unsigned leftKind = Cell(left).kind;
    unsigned offset = Bits(incoming->destination) - Bits(values);
    // Capture the stack-relative destination before callbacks can move the stack.
    asm volatile("" : "+r"(offset) : : "memory");
    EventFrame frame{state, left, incoming, name, offset, leftKind};
    return RunResolved(&frame);
}
}  // namespace

int __attribute__((naked, noipa)) BinaryMetamethodEvent::Run(
    ValueStack*, const Value*, const Value*, Value*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&RunArguments) : "memory");
}
}  // namespace nfs::lua
