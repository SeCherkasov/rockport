#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/state/metamethod_registry.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) State {
    unsigned char unk_00[0x10];
    void* volatile shared;
};
struct __attribute__((may_alias)) LookupArguments {
    TableStorage* volatile table;
    int volatile event;
    const InternedString* volatile name;
};
struct CachedLookupFrame {
    TableStorage* table;
    const InternedString* name;
    LookupArguments* incoming;
};
struct LookupResult {
    Value* value;
    unsigned kind;
};
struct InitializationFrame {
    ValueStack* state;
};
static_assert(offsetof(State, shared) == 0x10);
static_assert(sizeof(LookupArguments) == 12);
static_assert(offsetof(LookupArguments, event) == 4);
static_assert(offsetof(LookupArguments, name) == 8);
static_assert(sizeof(LookupResult) == 8);

// The value tag is sampled before the two lookup arguments are removed.
LookupResult __attribute__((noipa, optimize("no-omit-frame-pointer")))
FindWithKind(TableStorage* table, const InternedString* name) {
    LookupResult result;
    asm volatile("pushl %%edi\n\tpushl %%esi\n\tcall %P2\n\t"
                 "movl (%%eax),%%edx\n\taddl $8,%%esp"
                 : "=a"(result.value), "=d"(result.kind)
                 : "i"(&TableKeyLookup::FindString), "S"(table), "D"(name)
                 : "ecx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

Value* __attribute__((noipa)) LookupFrame(CachedLookupFrame* frame) {
    TableStorage* const table = frame->table;
    const LookupResult found = FindWithKind(table, frame->name);
    if (found.kind != 0) return found.value;
    const unsigned event = static_cast<unsigned>(frame->incoming->event);
    const unsigned char flags = table->cacheFlags;
    const unsigned char bit = static_cast<unsigned char>(1u << (event & 31u));
    table->cacheFlags = static_cast<unsigned char>(flags | bit);
    return nullptr;
}

Value* __attribute__((noipa)) LookupIncoming(LookupArguments* incoming) {
    const InternedString* const name = incoming->name;
    TableStorage* const table = incoming->table;
    CachedLookupFrame frame{table, name, incoming};
    return LookupFrame(&frame);
}

// Publication and the fresh shared/slot reload occur with all three words pending.
// Marked is read before argument removal and stored afterward.
InternedString* __attribute__((noipa, optimize("no-omit-frame-pointer")))
InternAndFix(ValueStack* state, const char* name, unsigned length, unsigned offset) {
    InternedString* result;
    asm volatile("pushl %4\n\tpushl %3\n\tpushl %%esi\n\tcall %P1\n\t"
                 "movl 16(%%esi),%%ecx\n\tmovl %%eax,(%%ecx,%%edi)\n\t"
                 "movl 16(%%esi),%%edx\n\tmovl (%%edx,%%edi),%%eax\n\t"
                 "movb 5(%%eax),%%dl\n\torb $16,%%dl\n\taddl $12,%%esp\n\t"
                 "movb %%dl,5(%%eax)"
                 : "=a"(result)
                 : "i"(&InternedString::Intern), "S"(state), "m"(name),
                   "m"(length), "D"(offset)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

InternedString* __attribute__((noipa)) InitializeFrame(InitializationFrame* frame) {
    ValueStack* const state = frame->state;
    auto* const names = reinterpret_cast<const char* const volatile*>(NFS_AT(
        rdata_008A4454, __builtin_offsetof(::nfs::copy::Rdata_008A4454, field_08)));
    InternedString* result;
    for (unsigned offset = 0x54; offset < 0x90; offset += 4) {
        const char* const name = names[(offset - 0x54) / 4];
        unsigned length = 0;
        while (*reinterpret_cast<const volatile unsigned char*>(
                   reinterpret_cast<unsigned>(name) + length) != 0) ++length;
        result = InternAndFix(state, name, length, offset);
    }
    return result;
}
}  // namespace

InternedString* MetamethodRegistry::InitializeEventNames(ValueStack* state) {
    InitializationFrame frame{state};
    return InitializeFrame(&frame);
}
Value* __attribute__((naked, noipa)) MetamethodRegistry::LookupCached(
    TableStorage*, int, const InternedString*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&LookupIncoming) : "memory");
}
}  // namespace nfs::lua
