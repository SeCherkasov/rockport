#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/tables/table_settlement.h"
#include "game/lua/values/object_associations.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
int NextEntry_614060(void* state, void* table, void* key);

struct __attribute__((may_alias)) TableSettlement::Arguments {
    ValueStack* volatile state;
};
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
Value* Offset(Value* pointer, unsigned bytes) {
    return reinterpret_cast<Value*>(Bits(pointer) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(Value* value) { return *value; }
}  // namespace

TableSettlement::TableSettlement(ValueStack* state, Arguments* incoming)
    : state_(state), incoming_(incoming) {}
Value* TableSettlement::ApplyIncoming(Arguments* incoming) {
    static_assert(sizeof(Arguments) == 4);
    ValueStack* const state = incoming->state;
    TableSettlement settlement(state, incoming);
    return settlement.Walk();
}
Value* TableSettlement::Walk() {
    Slot(Stack(state_).top).kind = 0;
    Value* top = Offset(Stack(state_).top, 8);
    for (;;) {
        Value* const key = Offset(top, 0xfffffff8u);
        Stack(state_).top = top;
        auto* const table = *reinterpret_cast<void* volatile*>(Bits(top) - 12u);
        const int more = NextEntry_614060(state_, table, key);
        top = Stack(state_).top;
        if (more == 0) {
            Value* const settledTop = Offset(top, 0xfffffff8u);
            Stack(state_).top = settledTop;
            return settledTop;
        }
        Stack(state_).top = Offset(top, 8);
        SettlePair();
        top = Offset(Stack(state_).top, 0xfffffff8u);
    }
}
void TableSettlement::SettlePair() {
    for (int index = -2; index <= -1; ++index) {
        Value* const value = Offset(Stack(state_).top, static_cast<unsigned>(index) * 8u);
        if (Bits(value) == 0) continue;
        const unsigned kind = Slot(value).kind;
        if (kind > 8) continue;
        switch (kind) {
        case 3: SettleNumber(index); break;
        case 5: Recurse(); break;
        case 7: SettleUserData(index); break;
        default: break;
        }
    }
}
void TableSettlement::SettleNumber(int index) {
    Value* const value = state_->PseudoIndex(index);
    if (Bits(value) == 0) return;
    const unsigned kind = Slot(value).kind;
    if (kind == 3 || kind != 4) return;
    const char* const text = reinterpret_cast<const char*>(Slot(value).payload + 0x10u);
    // Native borrows its original first incoming word as the float output cell.
    ScalarTextConversion::ParseNumber(text, reinterpret_cast<float*>(incoming_));
}
void TableSettlement::SettleUserData(int index) {
    Value* value = PushMetatable(state_, index);
    if (Bits(value) != 0 && Slot(value).kind == 5) {
        value = ResolveMetadata(state_, value);
        if (Bits(value) != 0) {
            const unsigned kind = Slot(value).kind;
            if (kind == 4 || kind == 3) {
                if (Slot(value).kind != 4) ScalarTextConversion::ConvertNumber(state_, value);
            }
        }
    }
    Stack(state_).top = Offset(Stack(state_).top, 0xfffffff8u);
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableSettlement::PushMetatable(ValueStack* state, int index) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* value;
    // Both outgoing words remain pending through the fresh top read.
    asm volatile("push %%edi\n\tpush %%esi\n\tcall %P[push]\n\t"
        "mov 8(%%esi),%%eax\n\tlea -8(%%eax),%%eax\n\tadd $8,%%esp"
        : "=a"(value)
        : "S"(state), "D"(index), [push] "i"(&ObjectAssociations::PushMetatable)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return value;
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableSettlement::ResolveMetadata(ValueStack* state, Value* value) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* current;
    // Copy each source word after the preceding store; aliases may overlap.
    asm volatile("mov 16(%%edi),%%eax\n\tmov 48(%%eax),%%eax\n\t"
        "push %%esi\n\tpush %%eax\n\tcall %P[get]\n\t"
        "mov (%%eax),%%ecx\n\tmov %%ecx,(%%esi)\n\t"
        "mov 4(%%eax),%%edx\n\tmov %%edx,4(%%esi)\n\t"
        "mov 8(%%edi),%%eax\n\tadd $8,%%esp\n\tsub $8,%%eax"
        : "=a"(current)
        : "D"(state), "S"(value), [get] "i"(&TableKeyLookup::Lookup)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return current;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableSettlement::Recurse() {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    // The legacy recursive packet retains its second, unread data address.
    asm volatile("push %[unused]\n\tpush %%esi\n\tcall %P[apply]\n\tadd $8,%%esp"
        :
        : "S"(state_), [unused] "i"(NFS_AT(sharedZeroSentinel)), [apply] "i"(&Apply)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::lua
