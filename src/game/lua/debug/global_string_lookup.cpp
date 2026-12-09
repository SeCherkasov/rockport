#include "game/lua/debug/variable_inspection.h"

#include "core/hook.h"
#include "game/lua/tables/table_storage.h"

namespace nfs::lua {
namespace {

// Only the two values of a 20-byte hash node are accessed by this search.
struct __attribute__((may_alias)) GlobalNameNode {
    Value value;
    Value key;
    unsigned char unk_10[4];
};
static_assert(sizeof(GlobalNameNode) == 20);
static_assert(offsetof(GlobalNameNode, key) == 8);

bool OrderedNumberMatch(const volatile Value& nodeKey, const volatile Value& key) {
    unsigned status;
    // Keep both single-width loads and the original ordered x87 comparison.
    asm volatile("flds %[node]\n\t"
                 "flds %[key]\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "setnp %%al"
                 : "=&a"(status)
                 : [node] "m"(nodeKey.payload), [key] "m"(key.payload)
                 : "cc", "memory", "st", "st(1)");
    return static_cast<unsigned char>(status) != 0;
}

bool KeyMatches(const volatile Value& nodeKey, const volatile Value& key,
                unsigned heldKind) {
    if (heldKind == 0) {
        return true;
    }
    if (heldKind == 3) {
        return OrderedNumberMatch(nodeKey, key);
    }
    const unsigned wanted = key.payload;
    return wanted == nodeKey.payload;
}

}  // namespace

const char* VariableInspection::FindGlobalName(ValueStack* state, const Value* key) {
    const auto* const table = reinterpret_cast<const volatile TableStorage*>(
        static_cast<const volatile ValueStack*>(state)->globals.payload);
    const unsigned exponent = table->hashExponent;
    unsigned remaining = 1u << (exponent & 31u);
    if (remaining == 0) {
        return nullptr;
    }
    const unsigned first = reinterpret_cast<unsigned>(table->nodes);
    const volatile Value& wanted = *static_cast<const volatile Value*>(key);
    const unsigned heldKind = wanted.kind;
    unsigned cursor = first + remaining * 20u;
    do {
        cursor -= 20u;
        --remaining;
        const auto& node = *reinterpret_cast<const volatile GlobalNameNode*>(cursor);
        const unsigned nodeKind = node.key.kind;
        if (heldKind != nodeKind || !KeyMatches(node.key, wanted, heldKind)) {
            continue;
        }
        if (node.value.kind == 4u) {
            return reinterpret_cast<const char*>(node.value.payload + 0x10u);
        }
    } while (remaining != 0);
    return nullptr;
}

const char* __attribute__((naked, noipa)) VariableInspection::FindGlobalNameIncoming() {
    asm volatile("push %%esi\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %c[find]\n\t"
                 "add $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "ret"
                 :
                 : [find] "i"(&VariableInspection::FindGlobalName)
                 : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x0060b3b0, nfs::lua::VariableInspection::FindGlobalNameIncoming);
NFS_DIAGNOSTIC_CODE(0x0060b3b0, nfs::lua::VariableInspection::FindGlobalNameIncoming);
