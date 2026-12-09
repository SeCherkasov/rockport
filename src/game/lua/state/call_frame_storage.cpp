#include "game/lua/state/call_frame_storage.h"
#include "game/lua/memory/block_allocator.h"
#include "game/lua/memory/upvalue.h"

namespace nfs::lua {
namespace {
unsigned Bits(const void* value) { return reinterpret_cast<unsigned>(value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
Value* Advance(Value* value, unsigned bytes) {
    return reinterpret_cast<Value*>(Bits(value) + bytes);
}

// Each relocation reads the new allocation again, after the old pointer.
Value* Rebased(ThreadStorage& storage, Value* oldStack, Value* pointer) {
    const unsigned distance = Bits(pointer) - Bits(oldStack);
    Value* const values = storage.values;
    const int slots = Signed(distance) >> 3;
    return Advance(values, static_cast<unsigned>(slots) * 8u);
}

// The native allocator packet remains live until the new values are published.
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
AllocateValues(ValueStack* state, Value* oldStack, unsigned oldBytes, unsigned count) {
    Value* values;
    asm volatile(
        "mov %[state],%%esi\n\tmov %[old],%%edi\n\tmov %[count],%%eax\n\t"
        "mov %[oldBytes],%%edx\n\tpush $6\n\tlea (,%%eax,8),%%eax\n\t"
        "push %%eax\n\tpush %%edx\n\tpush %%edi\n\tpush %%esi\n\t"
        "call %P[allocate]\n\tmov %%eax,28(%%esi)\n\tadd $20,%%esp"
        : "=a"(values)
        : [state] "m"(state), [old] "m"(oldStack), [oldBytes] "m"(oldBytes),
          [count] "m"(count), [allocate] "i"(&BlockAllocator::Resize)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return values;
}
}  // namespace

ValueStack* CallFrameStorage::RebaseValues(ValueStack* state, Value* oldStack) {
    asm volatile("" : "+r"(state), "+r"(oldStack) :: "memory");
    ThreadStorage& storage = ThreadStorage::Of(state);
    storage.top = Rebased(storage, oldStack, storage.top);
    auto& open = *reinterpret_cast<OpenUpvalues*>(state);
    Upvalue* holder = open.head;
    while (holder != nullptr) {
        holder->value = Rebased(storage, oldStack, holder->value);
        holder = holder->next;
    }
    CallFrame* frame = storage.frames;
    CallFrame* bound = storage.current;
    while (Bits(frame) <= Bits(bound)) {
        frame->top = Rebased(storage, oldStack, frame->top);
        frame->base = Rebased(storage, oldStack, frame->base);
        bound = storage.current;
        frame = reinterpret_cast<CallFrame*>(Bits(frame) + 0x18u);
    }
    storage.base = storage.current->base;
    return state;
}

ValueStack* CallFrameStorage::ResizeValues(ValueStack* state, int count) {
    asm volatile("" : "+r"(state), "+r"(count) :: "memory");
    ThreadStorage& storage = ThreadStorage::Of(state);
    const unsigned oldCount = storage.valueCapacity;
    Value* const oldStack = storage.values;
    auto* const values = static_cast<Value*>(BlockAllocator::Resize(
        state, oldStack, oldCount * 8u, static_cast<unsigned>(count) * 8u, 6));
    storage.lastValue = Advance(values, static_cast<unsigned>(count) * 8u - 0x30u);
    storage.values = values;
    storage.valueCapacity = static_cast<unsigned>(count);
    return RebaseValues(state, oldStack);
}

// Frame relocation reads current after the allocation callback and publishes it
// while the allocator's five actual argument words are still pending.
CallFrame* __attribute__((noipa, optimize("no-omit-frame-pointer")))
CallFrameStorage::ResizeFrames(ValueStack* state, int count) {
    CallFrame* end;
    asm volatile(
        "mov %[state],%%esi\n\tmov 40(%%esi),%%ebx\n\tmov %[count],%%edi\n\t"
        "push $11\n\tlea (%%edi,%%edi,2),%%eax\n\tshl $3,%%eax\n\tpush %%eax\n\t"
        "movzwl 44(%%esi),%%eax\n\tlea (%%eax,%%eax,2),%%ecx\n\tshl $3,%%ecx\n\t"
        "push %%ecx\n\tpush %%ebx\n\tpush %%esi\n\tcall %P[allocate]\n\t"
        "mov 20(%%esi),%%edx\n\tmov %%eax,%%ecx\n\tsub %%ebx,%%edx\n\t"
        "mov $0x2aaaaaab,%%eax\n\timul %%edx\n\tsar $2,%%edx\n\t"
        "mov %%edx,%%eax\n\tshr $31,%%eax\n\tadd %%edx,%%eax\n\t"
        "lea (%%eax,%%eax,2),%%edx\n\tlea (%%ecx,%%edx,8),%%eax\n\t"
        "mov %%eax,20(%%esi)\n\tmovzwl %%di,%%eax\n\tadd $20,%%esp\n\t"
        "lea (%%eax,%%eax,2),%%edx\n\tmov %%di,44(%%esi)\n\t"
        "lea (%%ecx,%%edx,8),%%eax\n\tmov %%ecx,40(%%esi)\n\tmov %%eax,36(%%esi)"
        : "=a"(end)
        : [state] "m"(state), [count] "m"(count), [allocate] "i"(&BlockAllocator::Resize)
        : "ecx", "edx", "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return end;
}

ValueStack* CallFrameStorage::GrowValues(ValueStack* state, int extra) {
    asm volatile("" : "+r"(state), "+r"(extra) :: "memory");
    ThreadStorage& storage = ThreadStorage::Of(state);
    const unsigned oldCount = storage.valueCapacity;
    Value* const oldStack = storage.values;
    const unsigned newCount = extra > Signed(oldCount)
        ? oldCount + static_cast<unsigned>(extra) + 5u : oldCount * 2u;
    Value* const values = AllocateValues(state, oldStack, oldCount * 8u, newCount);
    storage.valueCapacity = newCount;
    storage.lastValue = Advance(values, newCount * 8u - 0x30u);
    return RebaseValues(state, oldStack);
}
}  // namespace nfs::lua
