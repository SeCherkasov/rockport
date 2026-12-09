#include "game/lua/tables/table_key_lookup.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/tables/table_key_layout.h"
#include "game/lua/strings/interned_string.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
struct __attribute__((may_alias)) TableKeyLookup::IntegerArguments {
    TableStorage* volatile table;
    volatile unsigned key;
};

namespace {
struct __attribute__((may_alias)) LookupNode {
    Value key;
    Value value;
    LookupNode* volatile next;
};
static_assert(sizeof(LookupNode) == 20);
static_assert(offsetof(LookupNode, value) == 8);
static_assert(offsetof(LookupNode, next) == 16);

Value* Missing() {
    return reinterpret_cast<Value*>(NFS_AT_INT(rdata_008A3C00,
        offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
}

bool EqualNumber(const volatile unsigned& node, const volatile unsigned& key) {
    unsigned short status;
    asm volatile("flds %[key]\n\tflds %[node]\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : [key] "m"(key), [node] "m"(node)
        : "memory", "st", "st(1)");
    return (status & 0x4400u) == 0x4000u;
}

LookupNode* NodeAt(TableStorage* table, unsigned index) {
    return reinterpret_cast<LookupNode*>(reinterpret_cast<unsigned>(table->nodes) +
        index * 20u);
}
}  // namespace

Value* TableKeyLookup::FindString(TableStorage* table, const InternedString* key) {
    const unsigned exponent = table->hashExponent;
    auto* const rows = reinterpret_cast<LookupNode*>(table->nodes);
    const unsigned mask = (1u << (exponent & 31u)) - 1u;
    const unsigned hash = key->hash;
    auto* node = reinterpret_cast<LookupNode*>(reinterpret_cast<unsigned>(rows) +
        (hash & mask) * 20u);
    do {
        const auto& stored = *static_cast<const volatile Value*>(&node->key);
        if (stored.kind == 4u && stored.payload == reinterpret_cast<unsigned>(key)) {
            return &node->value;
        }
        node = node->next;
    } while (node != nullptr);
    return Missing();
}

Value* TableKeyLookup::Find(TableStorage* table, const Value* key) {
    const auto& incoming = *static_cast<const volatile Value*>(key);
    const unsigned kind = incoming.kind;
    if (kind == 0u) {
        return Missing();
    }
    auto* node = reinterpret_cast<LookupNode*>(TableKeyLayout::MainNode(table, key));
    do {
        const auto& stored = *static_cast<const volatile Value*>(&node->key);
        if (stored.kind == kind) {
            const bool equal = kind == 3u
                ? EqualNumber(stored.payload, incoming.payload)
                : stored.payload == incoming.payload;
            if (equal) {
                return &node->value;
            }
        }
        node = node->next;
    } while (node != nullptr);
    return Missing();
}

Value* __attribute__((noipa)) TableKeyLookup::FindIntegerIncoming(IntegerArguments* arguments) {
    const int key = __builtin_bit_cast(int, static_cast<unsigned>(arguments->key));
    TableStorage* const table = arguments->table;
    if (key >= 1 && key <= __builtin_bit_cast(int, static_cast<unsigned>(table->arrayCount))) {
        return reinterpret_cast<Value*>(reinterpret_cast<unsigned>(table->array) +
            static_cast<unsigned>(key) * 8u - 8u);
    }

    const unsigned exponent = table->hashExponent;
    const unsigned divisor = ((1u << (exponent & 31u)) - 1u) | 1u;
    unsigned hash;
    const float one = 1.0f;
    // Keep the widened integer for +1 while publishing its separately rounded
    // F32 representation into the original argument, as the chain later reads it.
    asm volatile("fildl %[integer]\n\tfsts %[key]\n\tfadds %[one]\n\tfstps %[hash]"
        : [key] "=m"(arguments->key), [hash] "=m"(hash)
        : [integer] "m"(key), [one] "m"(one) : "memory", "st");
    LookupNode* node = NodeAt(table, hash % divisor);
    do {
        const auto& stored = *static_cast<const volatile Value*>(&node->key);
        if (stored.kind == 3u && EqualNumber(stored.payload, arguments->key)) {
            return &node->value;
        }
        node = node->next;
    } while (node != nullptr);
    return Missing();
}

Value* __attribute__((naked, noipa)) TableKeyLookup::FindInteger(TableStorage*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&TableKeyLookup::FindIntegerIncoming) : "memory");
}

// This view borrows the actual entry frame after PUSH ESI. The key word is
// first a pointer, then FTOL's integer scratch, and finally a tail-call key.
struct __attribute__((may_alias)) TableKeyLookup::LookupIncoming {
    volatile unsigned savedEsi;
    volatile unsigned returnAddress;
    TableStorage* volatile table;
    volatile unsigned keyWord;
};

unsigned long long __attribute__((noipa, force_align_arg_pointer))
TableKeyLookup::DispatchIncoming(LookupIncoming* incoming, const Value* heldKey) {
    static_assert(offsetof(LookupIncoming, savedEsi) == 0);
    static_assert(offsetof(LookupIncoming, table) == 8);
    static_assert(offsetof(LookupIncoming, keyWord) == 12);
    const auto& key = *static_cast<const volatile Value*>(heldKey);
    const unsigned kind = key.kind;
    if (kind == 3u) {
        unsigned whole;
        unsigned exact;
        void (*const truncate)() = ::nfs::math::LoadX87TruncationEntry();
        // FTOL consumes ST0 and returns EDX:EAX. Keep its low word in ECX,
        // publish it to actual S8, FILD that cell, then freshly load payload.
        // TEST AH,44/PF selects ordered equality without a C++ FP narrowing.
        asm volatile("flds %[payload]\n\tcall *%[truncate]\n\t"
                     "movl %%eax,%%ecx\n\tmovl %%ecx,%[scratch]\n\t"
                     "fildl %[scratch]\n\tflds %[payload]\n\tfucompp\n\t"
                     "fnstsw %%ax\n\ttestb $0x44,%%ah\n\tsetnp %%dl\n\t"
                     "movzbl %%dl,%%edx\n\tmovl %%ecx,%%eax"
                     : "=&a"(whole), "=&d"(exact),
                       [scratch] "+m"(incoming->keyWord)
                     : [payload] "m"(key.payload), [truncate] "r"(truncate)
                     : "ecx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        if (exact != 0u) {
            return (2ull << 32) | whole;
        }
    } else if (kind == 4u) {
        return (1ull << 32) | key.payload;
    }
    // Generic lookup sees the late original table word and the held key,
    // even when numeric scratch stores have overwritten an aliased cell.
    return reinterpret_cast<unsigned>(Find(incoming->table, heldKey));
}

Value* __attribute__((naked, noipa)) TableKeyLookup::Lookup(TableStorage*, const Value*) {
    // EDX chooses completed generic / string tail / integer tail. EAX is
    // the complete result or replacement key. POP uses the actual save home
    // before the original S8 store; tail lookups inherit both argument cells.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "mov 12(%%esp),%%esi\n\tlea (%%esp),%%eax\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[dispatch]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "test %%edx,%%edx\n\tjnz 1f\n\t"
                 ".cfi_remember_state\n\tpop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 6\n\tret\n\t.cfi_restore_state\n\t"
                 "1: pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
                 "mov %%eax,8(%%esp)\n\tcmp $2,%%edx\n\tje 2f\n\t"
                 "jmp %P[string]\n\t2: jmp %P[integer]"
                 :: [dispatch] "i"(&TableKeyLookup::DispatchIncoming),
                    [string] "i"(&TableKeyLookup::FindString),
                    [integer] "i"(&TableKeyLookup::FindInteger) : "memory");
}

}  // namespace nfs::lua
