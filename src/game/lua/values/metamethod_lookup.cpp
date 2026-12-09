#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/values/metamethod_lookup.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) State {
    unsigned char unk_00[0x10];
    void* volatile shared;
};
struct __attribute__((may_alias)) LookupArguments {
    ValueStack* volatile state;
    const Value* volatile value;
    unsigned volatile event;
};
static_assert(offsetof(State, shared) == 0x10);
static_assert(sizeof(LookupArguments) == 12);
static_assert(offsetof(LookupArguments, value) == 4);
static_assert(offsetof(LookupArguments, event) == 8);

// Tables read their metatable before publishing the key. Userdata reads it
// with the key already pending. Both paths sample the payload before the push.
Value* __attribute__((noipa, optimize("no-omit-frame-pointer")))
LookupMetatable(const Value* value, const InternedString* name, unsigned kind) {
    Value* result;
    asm volatile("cmpl $5,%4\n\tjne 1f\n\t"
                 "movl 4(%%esi),%%eax\n\tmovl 8(%%eax),%%edx\n\t"
                 "pushl %%edi\n\tpushl %%edx\n\tjmp 2f\n\t"
                 "1: movl 4(%%esi),%%eax\n\tpushl %%edi\n\t"
                 "movl 8(%%eax),%%ecx\n\tpushl %%ecx\n\t"
                 "2: call %P1\n\taddl $8,%%esp"
                 : "=a"(result)
                 : "i"(&TableKeyLookup::FindString), "S"(value), "D"(name), "m"(kind)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

Value* __attribute__((noipa)) LookupIncoming(LookupArguments* incoming) {
    ValueStack* const state = incoming->state;
    void* const shared = reinterpret_cast<State*>(state)->shared;
    const unsigned event = incoming->event;
    const unsigned nameAddress = reinterpret_cast<unsigned>(shared) + event * 4u + 0x54u;
    const InternedString* const name =
        *reinterpret_cast<const InternedString* const volatile*>(nameAddress);
    const Value* const value = incoming->value;
    const unsigned kind = reinterpret_cast<const volatile Value*>(value)->kind;
    if (kind == 5 || kind == 7) return LookupMetatable(value, name, kind);
    return reinterpret_cast<Value*>(NFS_AT(rdata_008A3C00, 0x5c));
}
}  // namespace

Value* __attribute__((naked, noipa)) MetamethodLookup::FindEvent(
    ValueStack*, const Value*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&LookupIncoming) : "memory");
}
}  // namespace nfs::lua
