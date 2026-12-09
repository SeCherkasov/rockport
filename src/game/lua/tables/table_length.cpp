#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/input/parser_value_workspace.h"
#include "game/lua/tables/raw_table_operations.h"
#include "game/lua/tables/table_length.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/tables/table_insertion.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {

struct __attribute__((may_alias)) TableLength::Arguments {
    ValueStack* volatile state;
    volatile int index;
    volatile int count;
};
struct TableLength::WeakRegistry {
    TableStorage* table;
    int arrayCount;
    Value* after;
};
namespace {
unsigned Bits(const void* value) { return reinterpret_cast<unsigned>(value); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
template<class T> T* Offset(T* value, unsigned bytes) {
    return reinterpret_cast<T*>(Bits(value) + bytes);
}
volatile ValueStack& Stack(ValueStack* state) { return *state; }
volatile Value& Slot(const Value* value) { return *const_cast<Value*>(value); }
Value* Nil() { return reinterpret_cast<Value*>(NFS_AT(rdata_008A3C00, 0x5c)); }
void Copy(Value* destination, const Value* source) {
    Slot(destination).kind = Slot(source).kind;
    Slot(destination).payload = Slot(source).payload;
}
Value* NumberSlot(ValueStack* state, Value* scratch) {
    Value* const value = Offset(Stack(state).top, 0xfffffff8u);
    if (Bits(value) == 0) return nullptr;
    if (Slot(value).kind == 3) return value;
    return ParserValueWorkspace::ResolveNumber(value, scratch);
}
}  // namespace

int TableLength::NormalizeIndex(ValueStack* state, int index) {
    if (index <= 0 && index > -10000) {
        const unsigned bytes = Bits(Stack(state).top) - Bits(Stack(state).base);
        const int depth = Signed(bytes) >> 3;
        return Signed(static_cast<unsigned>(index) + static_cast<unsigned>(depth) + 1u);
    }
    return index;
}
Value* TableLength::Subject(ValueStack* state, int index) {
    if (index > 0) return Offset(Stack(state).base, static_cast<unsigned>(index) * 8u - 8u);
    return state->PseudoIndex(index);
}
Value* TableLength::ProbeSubject(ValueStack* state, int index) {
    if (index > 0) return Offset(Stack(state).base, static_cast<unsigned>(index) * 8u - 8u);
    if (index > -10000) return Offset(Stack(state).top, static_cast<unsigned>(index) * 8u);
    if (index == -10001) return Offset(reinterpret_cast<Value*>(state), 0x40);
    if (index == -10000) return Offset(reinterpret_cast<Value*>(Stack(state).shared), 0x2c);
    const unsigned closure = Slot(Offset(Stack(state).base, 0xfffffff8u)).payload;
    const unsigned count = *reinterpret_cast<const volatile unsigned char*>(closure + 7u);
    const int wanted = Signed(0xffffd8efu - static_cast<unsigned>(index));
    if (wanted > static_cast<int>(count)) return nullptr;
    return reinterpret_cast<Value*>(closure + static_cast<unsigned>(wanted) * 8u + 8u);
}
int TableLength::ReadTopAndDrop(ValueStack* state, const volatile int* valuesBelow) {
    Value scratch;
    Value* const value = NumberSlot(state, &scratch);
    const long double number = Bits(value) == 0
        ? *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero))
        : *reinterpret_cast<const volatile float*>(Bits(value) + 4u);
    int count = math::IntegerConversion::ToInt32(number);
    if (count == 0 && NumberSlot(state, &scratch) == nullptr) count = -1;
    const int drop = *valuesBelow;
    state->SetTop(Signed(0xffffffffu - static_cast<unsigned>(drop)));
    return count;
}
int TableLength::GetIncoming(Arguments* incoming) {
    static_assert(offsetof(Arguments, index) == 4);
    static_assert(offsetof(Arguments, count) == 8);
    const int initialIndex = incoming->index;
    ValueStack* const state = incoming->state;
    const int index = NormalizeIndex(state, initialIndex);
    Value* key = PushCountName(state);
    Value* subject = Subject(state, index);
    int count = ReadStoredCount(state, key, reinterpret_cast<void*>(Slot(subject).payload), false, 1);
    if (count >= 0) return count;
    EnsureWeakRegistry(state);
    subject = Subject(state, index);
    const unsigned kind = Slot(subject).kind;
    Value* const top = Stack(state).top;
    Slot(top).kind = kind;
    Slot(top).payload = Slot(subject).payload;
    Value* const after = Offset(Stack(state).top, 8);
    key = Offset(after, 0xfffffff8u);
    Stack(state).top = after;
    auto* const table = reinterpret_cast<void*>(Slot(Offset(after, 0xfffffff0u)).payload);
    count = ReadStoredCount(state, key, table, false, 2);
    if (count >= 0) return count;
    unsigned probe = 1;
    for (;;) {
        Value* place = ProbeSubject(state, index);
        asm volatile("" : "+r"(place) : : "memory");
        auto* const tableObject = reinterpret_cast<void*>(Slot(place).payload);
        Value* const written = ProbeInteger(state, tableObject, Signed(probe));
        if (Bits(written) != 0 && Slot(written).kind == 0) {
            Stack(state).top = written;
            return Signed(probe - 1u);
        }
        Stack(state).top = written;
        probe += 1u;
    }
}
void TableLength::SetIncoming(Arguments* incoming) {
    const int initialIndex = incoming->index;
    ValueStack* const state = incoming->state;
    const int index = NormalizeIndex(state, initialIndex);
    Value* const key = PushCountName(state);
    Value* subject = Subject(state, index);
    const int count = ReadStoredCount(state, key, reinterpret_cast<void*>(Slot(subject).payload), true, 1);
    if (count >= 0) {
        StoreOwnCount(state, index, &incoming->count);
    } else {
        EnsureWeakRegistry(state);
        subject = Subject(state, index);
        StoreWeakCount(state, subject, &incoming->count);
    }
}

Value* TableLength::FindRegistryEntry(TableStorage* table, int arrayCount) {
    if (arrayCount >= 2) return Offset(table->array, 8);
    const unsigned exponent = table->hashExponent;
    const unsigned nodes = 1u << (exponent & 31u);
    const unsigned bucket = 0x40400000u % ((nodes - 1u) | 1u);
    auto* node = Offset(reinterpret_cast<Value*>(table->nodes), bucket * 20u);
    for (;;) {
        if (Slot(node).kind == 3 && Slot(node).payload == 0x40000000u) return Offset(node, 8);
        node = *reinterpret_cast<Value* volatile*>(Bits(node) + 16u);
        if (Bits(node) == 0) return Nil();
    }
}
void TableLength::EnsureWeakRegistry(ValueStack* state) {
    auto* table = reinterpret_cast<TableStorage*>(Slot(&Stack(state).shared->registry).payload);
    Value* found = FindRegistryEntry(table, Signed(table->arrayCount));
    Copy(Stack(state).top, found);
    Value* const after = Offset(Stack(state).top, 8);
    Value* const oldTop = Offset(after, 0xfffffff8u);
    Stack(state).top = after;
    if (Bits(oldTop) == 0 || Slot(oldTop).kind != 0) return;
    unsigned copiedKind;
    Value* const duplicatedAfter = CreateWeakTable(state, oldTop, copiedKind);
    Value* metatable = Offset(duplicatedAfter, 0xfffffff8u);
    if (copiedKind == 0) metatable = Offset(reinterpret_cast<Value*>(Stack(state).shared), 0x34);
    const unsigned objectKind = Slot(Offset(duplicatedAfter, 0xfffffff0u)).kind;
    if (objectKind == 5 || objectKind == 7) {
        const unsigned object = Slot(Offset(duplicatedAfter, 0xfffffff0u)).payload;
        const unsigned metadata = Slot(metatable).payload;
        *reinterpret_cast<volatile unsigned*>(object + 8u) = metadata;
    }
    const WeakRegistry registry = PopulateWeakTable(state);
    found = FindRegistryEntry(registry.table, registry.arrayCount);
    if (found == Nil()) found = InsertRegistryEntry(state, registry.table);
    Copy(found, Offset(registry.after, 0xfffffff8u));
    Stack(state).top = Offset(Stack(state).top, 0xfffffff8u);
}

Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::PushCountName(ValueStack* state) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* key;
    // Intern's original three words precede the tag publication. Its packet
    // is removed after the fresh top read and before publishing that top.
    asm volatile("mov 8(%%esi),%%edi\n\tpush $1\n\tpush %[name]\n\tpush %%esi\n\t"
        "movl $4,(%%edi)\n\tcall %P[intern]\n\tmov %%eax,4(%%edi)\n\t"
        "mov 8(%%esi),%%eax\n\tadd $8,%%eax\n\tadd $12,%%esp\n\t"
        "mov %%eax,8(%%esi)\n\tsub $8,%%eax"
        : "=a"(key)
        : "S"(state), [name] "i"(NFS_AT(rdata_008A4268, 8)),
          [intern] "i"(&InternedString::Intern)
        : "edi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return key;
}
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::ReadStoredCount(ValueStack* state, Value* key, void* table, bool setting, int drop) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    int count;
    // The lookup's two words remain pending. The added drop word is itself
    // borrowed by the typed reader through a private two-word bridge packet.
    // Set publishes the payload before PUSH; Get does it after PUSH.
    if (setting) {
        asm volatile("push %%esi\n\tpush %%ebx\n\tcall %P[get]\n\t"
            "mov (%%eax),%%ecx\n\tmov %%ecx,(%%esi)\n\t"
            "mov 4(%%eax),%%edx\n\tmov %%edx,4(%%esi)\n\tpush %[drop]\n\t"
            "lea (%%esp),%%eax\n\tpush %%eax\n\tpush %%edi\n\tcall %P[read]\n\t"
            "add $8,%%esp\n\tadd $12,%%esp"
            : "=a"(count)
            : "D"(state), "S"(key), "b"(table), [drop] "m"(drop),
              [get] "i"(&TableKeyLookup::Lookup), [read] "i"(&ReadTopAndDrop)
            : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    } else {
        asm volatile("push %%esi\n\tpush %%ebx\n\tcall %P[get]\n\t"
            "mov (%%eax),%%ecx\n\tmov %%ecx,(%%esi)\n\t"
            "mov 4(%%eax),%%edx\n\tpush %[drop]\n\tmov %%edx,4(%%esi)\n\t"
            "lea (%%esp),%%eax\n\tpush %%eax\n\tpush %%edi\n\tcall %P[read]\n\t"
            "add $8,%%esp\n\tadd $12,%%esp"
            : "=a"(count)
            : "D"(state), "S"(key), "b"(table), [drop] "m"(drop),
              [get] "i"(&TableKeyLookup::Lookup), [read] "i"(&ReadTopAndDrop)
            : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
    return count;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::StoreOwnCount(ValueStack* state, int index, const volatile int* count) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    // FILD reads the caller's original count after interning, before the
    // string payload store. Intern's packet remains through RawSet's packet.
    asm volatile("mov 8(%%esi),%%edi\n\tpush $1\n\tpush %[name]\n\tpush %%esi\n\t"
        "movl $4,(%%edi)\n\tcall %P[intern]\n\tmov %[count],%%ecx\n\tfildl (%%ecx)\n\t"
        "mov %%eax,4(%%edi)\n\tmov 8(%%esi),%%eax\n\tadd $8,%%eax\n\t"
        "mov %%eax,8(%%esi)\n\tfstps 4(%%eax)\n\tmovl $3,(%%eax)\n\t"
        "mov 8(%%esi),%%edi\n\tpush %%ebx\n\tadd $8,%%edi\n\tpush %%esi\n\t"
        "mov %%edi,8(%%esi)\n\tcall %P[set]\n\tadd $20,%%esp"
        :
        : "S"(state), "b"(index), [count] "m"(count),
          [name] "i"(NFS_AT(rdata_008A4268, 8)),
          [intern] "i"(&InternedString::Intern), [set] "i"(&RawTableOperations::SetTopPair)
        : "eax", "edi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::StoreWeakCount(ValueStack* state, const Value* subject, const volatile int* count) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    const Value* held = subject;
    // Read the subject kind, then FILD the actual count, then fetch the top.
    // Each source payload follows the preceding kind store even on overlap.
    asm volatile("mov (%%edi),%%edx\n\tfildl (%%ebx)\n\tmov 8(%%esi),%%ecx\n\t"
        "mov %%edx,(%%ecx)\n\tmov 4(%%edi),%%eax\n\tmov %%eax,4(%%ecx)\n\t"
        "mov 8(%%esi),%%ecx\n\tadd $8,%%ecx\n\tmov %%ecx,8(%%esi)\n\t"
        "fstps 4(%%ecx)\n\tmovl $3,(%%ecx)\n\tmov 8(%%esi),%%edi\n\tadd $8,%%edi\n\t"
        "lea -16(%%edi),%%ecx\n\tmov %%edi,8(%%esi)\n\tmov -20(%%edi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tpush %%esi\n\tcall %P[set]\n\t"
        "mov -8(%%edi),%%ecx\n\tmov %%ecx,(%%eax)\n\t"
        "mov -4(%%edi),%%edx\n\tmov %%edx,4(%%eax)\n\tmov 8(%%esi),%%eax\n\t"
        "add $12,%%esp\n\tsub $24,%%eax\n\tmov %%eax,8(%%esi)"
        : "+D"(held)
        : "S"(state), "b"(count), [set] "i"(&RawTableOperations::FindOrInsert)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::ProbeInteger(ValueStack* state, void* table, int key) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* written;
    asm volatile("push %%ebx\n\tpush %%esi\n\tcall %P[get]\n\t"
        "mov (%%eax),%%edx\n\tmov 8(%%edi),%%ecx\n\tmov %%edx,(%%ecx)\n\t"
        "mov 4(%%eax),%%eax\n\tmov %%eax,4(%%ecx)\n\tmov 8(%%edi),%%eax\n\t"
        "add $8,%%eax\n\tmov %%eax,8(%%edi)\n\tsub $8,%%eax\n\tadd $8,%%esp"
        : "=a"(written)
        : "D"(state), "S"(table), "b"(key), [get] "i"(&TableKeyLookup::FindInteger)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return written;
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::CreateWeakTable(ValueStack* state, Value* oldTop, unsigned& copiedKind) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    Value* held = oldTop;
    Value* after;
    unsigned kind;
    asm volatile("push %%esi\n\tmov %%edi,8(%%esi)\n\tcall %P[create]\n\t"
        "mov 8(%%esi),%%eax\n\tmov -8(%%eax),%%edx\n\tmov %%edx,(%%eax)\n\t"
        "mov -4(%%eax),%%ecx\n\tmov %%ecx,4(%%eax)\n\tmov 8(%%esi),%%eax\n\t"
        "add $8,%%eax\n\tlea -8(%%eax),%%ecx\n\tmov %%eax,8(%%esi)\n\t"
        "mov (%%ecx),%%edx\n\tadd $4,%%esp"
        : "=a"(after), "=d"(kind), "+D"(held)
        : "S"(state), [create] "i"(&TableStorage::PushEmpty)
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    copiedKind = kind;
    return after;
}
TableLength::WeakRegistry __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::PopulateWeakTable(ValueStack* state) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    TableStorage* table;
    int arrayCount;
    Value* after;
    // The two string packets and the writable-lookup packet remain pending
    // through the copies, fresh registry load and its array-count snapshot.
    asm volatile("mov 8(%%esi),%%edi\n\tpush $6\n\tsub $8,%%edi\n\tpush %[mode]\n\t"
        "mov %%edi,8(%%esi)\n\tpush %%esi\n\tmovl $4,(%%edi)\n\tcall %P[intern]\n\t"
        "mov %%eax,4(%%edi)\n\tmov 8(%%esi),%%edi\n\tpush $1\n\tadd $8,%%edi\n\t"
        "push %[keys]\n\tmov %%edi,8(%%esi)\n\tpush %%esi\n\tmovl $4,(%%edi)\n\t"
        "call %P[intern]\n\tmov %%eax,4(%%edi)\n\tmov 8(%%esi),%%edi\n\tadd $8,%%edi\n\t"
        "lea -16(%%edi),%%ecx\n\tmov %%edi,8(%%esi)\n\tmov -20(%%edi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tpush %%esi\n\tcall %P[set]\n\t"
        "mov -8(%%edi),%%ecx\n\tmov %%ecx,(%%eax)\n\t"
        "mov -4(%%edi),%%edx\n\tmov %%edx,4(%%eax)\n\tmov 8(%%esi),%%edi\n\t"
        "sub $16,%%edi\n\tmov %%edi,8(%%esi)\n\tmov -8(%%edi),%%ecx\n\t"
        "mov %%ecx,(%%edi)\n\tmov -4(%%edi),%%edx\n\tmov %%edx,4(%%edi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov 16(%%esi),%%eax\n\tadd $8,%%edx\n\tadd $44,%%eax\n\t"
        "mov %%edx,8(%%esi)\n\tmov 4(%%eax),%%edi\n\tmov 28(%%edi),%%eax\n\tadd $36,%%esp"
        : "=a"(arrayCount), "=D"(table), "=d"(after)
        : "S"(state), [mode] "i"(NFS_AT(rdata_008A4438)),
          [keys] "i"(NFS_AT(rdata_008A46F0, 0x14)),
          [intern] "i"(&InternedString::Intern), [set] "i"(&RawTableOperations::FindOrInsert)
        : "ecx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {table, arrayCount, after};
}
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
TableLength::InsertRegistryEntry(ValueStack* state, TableStorage* table) {
    Value key;
    Value* slot;
    // Publish this private key only after its actual three words are pending.
    asm volatile("push %%ebx\n\tpush %%edi\n\tpush %%esi\n\t"
        "movl $3,(%%ebx)\n\tmovl $0x40000000,4(%%ebx)\n\tcall %P[insert]\n\tadd $12,%%esp"
        : "=a"(slot)
        : "S"(state), "D"(table), "b"(&key), [insert] "i"(&TableInsertion::Insert)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return slot;
}

}  // namespace nfs::lua
