#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/tables/table_insertion.h"
#include "game/lua/state/call_preparation_detail.h"
#include "game/lua/memory/block_allocator.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/tables/table_storage.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {

namespace {
using namespace call_preparation;

struct __attribute__((may_alias)) ArgumentNode {
    Value key;
    Value value;
    ArgumentNode* volatile next;
};
// The integer key and counters are borrowed by the native provider packets.
struct ArgumentScratch {
    unsigned volatile index;
    unsigned volatile remaining;
    int volatile count;
    unsigned volatile arrayBytes;
    volatile Value key;
};
static_assert(sizeof(ArgumentNode) == 0x14);
static_assert(sizeof(ArgumentScratch) == 0x18);
static_assert(offsetof(ArgumentScratch, count) == 8);
static_assert(offsetof(ArgumentScratch, key) == 0x10);
struct TableArrayAllocation { TableStorage* table; int firstIndex; };

// The first five-word allocation packet remains live across the second call.
// EBP addresses compiler inputs while both packets and a held state spill exist.
TableArrayAllocation __attribute__((noipa, optimize("no-omit-frame-pointer")))
AllocateTableArray(ValueStack* state, int extras, ArgumentScratch* scratch) {
    TableStorage* table;
    int firstIndex;
    asm volatile(
        "mov %[state],%%edi\n\tmov %[extras],%%esi\n\tmov %[scratch],%%ebx\n\t"
        "push %%edi\n\tpush $5\n\tpush $32\n\tpush $0\n\tpush $0\n\tpush %%edi\n\t"
        "mov %%esi,8(%%ebx)\n\tcall %P[allocate]\n\t"
        "mov %%eax,%%edi\n\tmov 20(%%esp),%%edx\n\tmov 16(%%edx),%%ecx\n\t"
        "mov 56(%%ecx),%%ecx\n\tpush $6\n\tlea (,%%esi,8),%%eax\n\t"
        "push %%eax\n\tpush $0\n\tpush $0\n\tpush %%edx\n\t"
        "mov %%ecx,8(%%edi)\n\tmovb $255,6(%%edi)\n\tmovl $0,12(%%edi)\n\t"
        "movl $0,28(%%edi)\n\tmovb $0,7(%%edi)\n\tmovl $0,16(%%edi)\n\t"
        "mov %%eax,12(%%ebx)\n\tcall %P[allocate]\n\t"
        "mov %%eax,12(%%edi)\n\tmov 28(%%edi),%%edx\n\t"
        "add $44,%%esp\n\tmov %%edi,%%eax"
        : "=a"(table), "=d"(firstIndex)
        : [state] "m"(state), [extras] "m"(extras), [scratch] "m"(scratch),
          [allocate] "i"(&BlockAllocator::Resize)
        : "ecx", "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {table, firstIndex};
}

ArgumentNode* __attribute__((noipa, optimize("no-omit-frame-pointer")))
AllocateNodes(ValueStack* state, TableStorage* table, int extras) {
    ArgumentNode* nodes;
    asm volatile(
        "mov %[state],%%esi\n\tmov %[table],%%edi\n\tmov %[extras],%%edx\n\t"
        "push $17\n\tpush $40\n\tpush $0\n\tpush $0\n\tpush %%esi\n\t"
        "mov %%edx,28(%%edi)\n\tcall %P[allocate]\n\tadd $20,%%esp"
        : "=a"(nodes)
        : [state] "m"(state), [table] "m"(table), [extras] "m"(extras),
          [allocate] "i"(&BlockAllocator::Resize)
        : "edx", "ecx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return nodes;
}

TableStorage* CreateArgumentTable(ValueStack* state, int extras, ArgumentScratch* scratch) {
    const auto allocation = AllocateTableArray(state, extras, scratch);
    TableStorage* const table = allocation.table;
    for (int i = allocation.firstIndex; i < extras;
         i = Signed(static_cast<unsigned>(i) + 1u)) {
        Cell(Offset(table->array, static_cast<unsigned>(i) * 8u)).kind = 0;
    }
    table->nodes = reinterpret_cast<TableNode*>(AllocateNodes(state, table, extras));
    for (unsigned offset = 0; offset < 0x28; offset += 0x14) {
        auto* nodes = reinterpret_cast<ArgumentNode*>(table->nodes);
        Offset(nodes, offset)->next = nullptr;
        nodes = reinterpret_cast<ArgumentNode*>(table->nodes);
        Cell(&Offset(nodes, offset)->key).kind = 0;
        nodes = reinterpret_cast<ArgumentNode*>(table->nodes);
        Cell(&Offset(nodes, offset)->value).kind = 0;
    }
    TableNode* const freeNode = Offset(table->nodes, 0x14);
    table->hashExponent = 1;
    table->freeNode = freeNode;
    return table;
}

Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
InsertNumber(ValueStack* state, TableStorage* table, ArgumentScratch* scratch) {
    Value* slot;
    asm volatile(
        "mov %[state],%%ebx\n\tmov %[table],%%esi\n\tmov %[scratch],%%edi\n\t"
        "fildl (%%edi)\n\tlea 16(%%edi),%%eax\n\tpush %%eax\n\tpush %%esi\n\t"
        "fstps 20(%%edi)\n\tpush %%ebx\n\tmovl $3,16(%%edi)\n\t"
        "call %P[insert]\n\tadd $12,%%esp"
        : "=a"(slot)
        : [state] "m"(state), [table] "m"(table), [scratch] "m"(scratch),
          [insert] "i"(&TableInsertion::Insert)
        : "edx", "ecx", "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return slot;
}

Value* NilObject() { return reinterpret_cast<Value*>(NFS_AT(rdata_008A3C00, 0x5c)); }
void CopyExtras(ValueStack* state, TableStorage* table, int extras, ArgumentScratch* scratch) {
    if (extras <= 0) return;
    unsigned offset = 0u - static_cast<unsigned>(extras) * 8u;
    scratch->index = 1;
    scratch->remaining = static_cast<unsigned>(extras);
    do {
        const int index = Signed(scratch->index);
        Value* source = Offset(View(state).top, offset);
        asm volatile("" : "+r"(source) :: "memory");
        auto* slot = static_cast<Value*>(TableKeyLookup::FindInteger(table, index));
        if (slot == NilObject()) slot = InsertNumber(state, table, scratch);
        Cell(slot).kind = Cell(source).kind;
        Cell(slot).payload = Cell(source).payload;
        const unsigned next = scratch->index + 1u;
        const unsigned remaining = scratch->remaining - 1u;
        offset += 8;
        scratch->index = next;
        scratch->remaining = remaining;
        if (remaining == 0) break;
    } while (true);
}

struct CountName { InternedString* name; unsigned exponent; unsigned hash; };
CountName __attribute__((noipa, optimize("no-omit-frame-pointer")))
InternCountName(ValueStack* state, TableStorage* table, ArgumentScratch* scratch) {
    InternedString* name;
    unsigned exponent;
    unsigned hash;
    const char* text = reinterpret_cast<const char*>(NFS_AT(rdata_008A4268, 8));
    asm volatile(
        "mov %[state],%%esi\n\tmov %[table],%%edi\n\tmov %[scratch],%%ebx\n\t"
        "mov %[text],%%edx\n\tpush $1\n\tpush %%edx\n\tpush %%esi\n\t"
        "movl $4,16(%%ebx)\n\tcall %P[intern]\n\t"
        "movzbl 7(%%edi),%%edx\n\tmov 8(%%eax),%%ecx\n\tadd $12,%%esp"
        : "=a"(name), "=d"(exponent), "=c"(hash)
        : [state] "m"(state), [table] "m"(table), [scratch] "m"(scratch), [text] "m"(text),
          [intern] "i"(&InternedString::Intern)
        : "ebx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return {name, exponent, hash};
}

void PublishCount(ValueStack* state, TableStorage* table, ArgumentScratch* scratch) {
    const auto countName = InternCountName(state, table, scratch);
    InternedString* const name = countName.name;
    const unsigned exponent = countName.exponent;
    const unsigned hash = countName.hash;
    scratch->key.payload = Bits(name);
    const unsigned mask = (1u << (exponent & 31u)) - 1u;
    auto* node = Offset(reinterpret_cast<ArgumentNode*>(table->nodes), (mask & hash) * 0x14u);
    Value* slot = NilObject();
    do {
        if (Cell(&node->key).kind == 4 && Cell(&node->key).payload == Bits(name)) {
            slot = &node->value;
            break;
        }
        node = node->next;
    } while (node != nullptr);
    const bool missing = slot == NilObject();
    table->cacheFlags = 0;
    if (missing) {
        slot = TableInsertion::Insert(state, table, const_cast<Value*>(&scratch->key));
    }
    // Load the borrowed count before publishing the tag, then round at FSTPS.
    asm volatile("fildl %1\n\tmovl $3,(%0)\n\tfstps 4(%0)"
                 :: "r"(slot), "m"(scratch->count) : "memory", "st");
}

void ReplaceExtras(ValueStack* state, TableStorage* table, ArgumentScratch* scratch) {
    State& values = View(state);
    Value* const top = Offset(values.top, 0u - scratch->arrayBytes);
    values.top = top;
    Cell(top).payload = Bits(table);
    Cell(top).kind = 5;
    if (Available(values) <= 8) CallFrameStorage::GrowValues(state, 1);
    values.top = Offset(values.top, 8);
}
}  // namespace

void CallPreparation::AdjustArguments(int fixed, Value* base, ValueStack* state) {
    using namespace call_preparation;
    asm volatile("" : "+r"(fixed), "+r"(base), "+r"(state) :: "memory");
    State& values = View(state);
    int actual = Signed(Distance(values.top, base)) >> 3;
    if (actual < fixed) {
        unsigned missing = static_cast<unsigned>(fixed) - static_cast<unsigned>(actual);
        // Native reads top before limit on this path.
        Value* const top = values.top;
        Value* const limit = values.limit;
        if (Signed(Distance(limit, top)) <= Signed(missing * 8u)) {
            CallFrameStorage::GrowValues(state, Signed(missing));
        }
        actual = Signed(static_cast<unsigned>(actual) + missing);
        do {
            Cell(values.top).kind = 0;
            Value* const next = Offset(values.top, 8);
            --missing;
            values.top = next;
        } while (missing != 0);
    }
    const int extras = Signed(static_cast<unsigned>(actual) - static_cast<unsigned>(fixed));
    ArgumentScratch scratch;
    TableStorage* const table = CreateArgumentTable(state, extras, &scratch);
    CopyExtras(state, table, extras, &scratch);
    PublishCount(state, table, &scratch);
    ReplaceExtras(state, table, &scratch);
}
}  // namespace nfs::lua
