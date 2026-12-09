#include "game/lua/state/metamethod_assignment.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/tables/table_key_lookup.h"
#include "game/lua/debug/value_diagnostics.h"
#include "game/lua/tables/table_insertion.h"
#include "game/lua/tables/table_access.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void CallTagMethod_6127a0(void*, const void*, const void*, const void*);
void RunError_613880(void*, const char*, ...);

namespace {
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}
void StoreWord(void* base, unsigned offset, unsigned word) {
    *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(base) + offset) = word;
}

// Only the hash-chain record observed by Set; TableStorage keeps it opaque.
struct __attribute__((may_alias)) AccessNode {
    Value key;
    Value value;
    AccessNode* volatile next;
};
static_assert(offsetof(AccessNode, value) == 8);
static_assert(offsetof(AccessNode, next) == 0x10);
static_assert(sizeof(AccessNode) == 20);

Value* NilValue() {
    return reinterpret_cast<Value*>(NFS_AT(
        rdata_008A3C00, __builtin_offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
}

InternedString* EventName(ValueStack* state, unsigned event) {
    const unsigned shared = Word(state, 0x10);
    return reinterpret_cast<InternedString*>(
        Word(reinterpret_cast<void*>(shared), 0x54u + event * 4u));
}

TableStorage* Metatable(const Value* value) {
    return reinterpret_cast<TableStorage*>(
        Word(reinterpret_cast<void*>(Word(value, 4)), 8));
}

Value* FindMethod(TableStorage* table, InternedString* name) {
    return TableKeyLookup::FindString(table, name);
}

Value* FreshTop(ValueStack* state) {
    return reinterpret_cast<Value*>(Word(state, 8));
}

int NextDepth(int depth) {
    return static_cast<int>(static_cast<unsigned>(depth) + 1u);
}

AccessNode* FindByName(TableStorage* table, InternedString* name) {
    const unsigned exponent = table->hashExponent;
    const unsigned mask = (1u << (exponent & 31u)) - 1u;
    const unsigned hash = name->hash;
    const unsigned address = reinterpret_cast<unsigned>(table->nodes) +
                             ((hash & mask) * 20u);
    AccessNode* node = reinterpret_cast<AccessNode*>(address);
    for (;;) {
        if (Word(&node->key, 0) == 4u &&
            Word(&node->key, 4) == reinterpret_cast<unsigned>(name))
            return node;
        node = node->next;
        if (node == nullptr) return nullptr;
    }
}

// Integer result in the low word, ordered/exact match in the high word.
// The FILD source is the actual original S8, overwritten before the key reload.
__attribute__((naked, noipa)) unsigned long long ProbeIntegerKey(
    const Value*, volatile unsigned*) {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "movl 12(%%esp),%%esi\n\tmovl 16(%%esp),%%edi\n\t"
                 "flds 4(%%esi)\n\tmovl $" NFS_ASM_TRUNCATE_X87 ",%%eax\n\t"
                 "call *%%eax\n\tmovl %%eax,%%ecx\n\tmovl %%ecx,(%%edi)\n\t"
                 "fildl (%%edi)\n\tflds 4(%%esi)\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tsetnp %%dl\n\tmovzbl %%dl,%%edx\n\t"
                 "movl %%ecx,%%eax\n\tpopl %%edi\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 7\n\tpopl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 6\n\tret"
                 : : : "memory");
}

__attribute__((naked, noipa)) int IsNaNKey(const Value*) {
    asm volatile("movl 4(%%esp),%%eax\n\tflds 4(%%eax)\n\tfld %%st(0)\n\t"
                 "fxch %%st(1)\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tsetp %%al\n\tmovzbl %%al,%%eax\n\tret"
                 : : : "memory");
}


Value* PrimitiveSlot(TableStorage* table, const Value* key,
                     volatile unsigned& actualObjectCell) {
    const unsigned kind = Word(key, 0);
    if (kind == 4u) {
        auto* const name = reinterpret_cast<InternedString*>(Word(key, 4));
        AccessNode* const node = FindByName(table, name);
        return node == nullptr ? NilValue() : &node->value;
    }
    if (kind == 3u) {
        const unsigned long long probe = ProbeIntegerKey(key, &actualObjectCell);
        if (static_cast<unsigned>(probe >> 32) != 0u) {
            return TableKeyLookup::FindInteger(
                table, static_cast<int>(static_cast<unsigned>(probe)));
        }
    }
    return TableKeyLookup::Find(table, key);
}

Value* StoreMethod(TableStorage* table, ValueStack* const volatile& stateCell) {
    TableStorage* const meta = table->metatable;
    if ((meta->cacheFlags & 2u) != 0u) return nullptr;
    InternedString* const name = EventName(stateCell, 1);
    AccessNode* const node = FindByName(meta, name);
    if (node != nullptr && Word(&node->value, 0) != 0u) return &node->value;
    meta->cacheFlags = static_cast<unsigned char>(meta->cacheFlags | 2u);
    return nullptr;
}

Value* ObjectStoreMethod(const Value* subject, unsigned kind, ValueStack* state) {
    InternedString* const name = EventName(state, 1);
    if (kind != 7u) return NilValue();
    TableStorage* const meta = Metatable(subject);
    AccessNode* const node = FindByName(meta, name);
    return node == nullptr ? NilValue() : &node->value;
}

void PublishValue(Value* destination, const Value* source) {
    const unsigned kind = Word(source, 0);
    StoreWord(destination, 0, kind);
    // The first store may alias the source payload; do not pre-copy the pair.
    StoreWord(destination, 4, Word(source, 4));
}
}  // namespace

const Value* TableAccess::Get(const TableReadArguments& arguments) {
    ValueStack* volatile state = arguments.state;
    int volatile depth = arguments.depth;
    if (depth > 100) {
        RunError_613880(state, reinterpret_cast<const char*>(NFS_AT(rdata_008A4214)));
    }
    // Original S8 is sampled only after the possibly returning loop error.
    const Value* volatile object = arguments.object;
    if (Word(object, 0) == 5u) {
        void* const table = reinterpret_cast<void*>(Word(object, 4));
        const Value* volatile key = arguments.key;
        const Value* const slot = static_cast<Value*>(
            TableKeyLookup::Lookup(reinterpret_cast<TableStorage*>(table),
                reinterpret_cast<const Value*>(key)));
        if (Word(slot, 0) != 0u) return slot;
        TableReadArguments next{state, object, key, NextDepth(depth)};
        return GetTableIndex(next);
    }
    const Value* const key = arguments.key;
    NonTableReadArguments next{key, NextDepth(depth)};
    return GetNonTable(state, object, next);
}

const Value* TableAccess::GetNonTable(ValueStack* state, const Value* object,
                                     const NonTableReadArguments& arguments) {
    ValueStack* volatile heldState = state;
    const Value* volatile heldObject = object;
    InternedString* const name = EventName(heldState, 0);
    const unsigned kind = Word(heldObject, 0);
    const Value* volatile key = arguments.key;
    Value* volatile method = NilValue();
    if (kind == 5u || kind == 7u) {
        method = FindMethod(Metatable(heldObject), name);
        if (Word(method, 0) == 0u) {
            ValueDiagnostics::RaiseTypeError(heldState, heldObject,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A420C)));
        }
    } else {
        // Unsupported kinds always call the provider, even if it can mutate
        // the shared nil object and return to this walk.
        ValueDiagnostics::RaiseTypeError(heldState, heldObject,
            reinterpret_cast<const char*>(NFS_AT(rdata_008A420C)));
    }
    if (Word(method, 0) == 6u) {
        CallTagMethod_6127a0(heldState, method, heldObject, key);
        return FreshTop(heldState);
    }
    // The original second word is read after lookup/type-error callbacks.
    const int depth = arguments.depth;
    TableReadArguments next{heldState, method, key, depth};
    return Get(next);
}

const Value* TableAccess::GetTableIndex(const TableReadArguments& arguments) {
    const Value* volatile object = arguments.object;
    TableStorage* volatile meta = Metatable(object);
    const unsigned char flags = meta->cacheFlags;
    ValueStack* volatile state = arguments.state;
    Value* volatile method = nullptr;
    if ((flags & 1u) == 0u) {
        InternedString* const name = EventName(state, 0);
        method = FindMethod(meta, name);
        if (Word(method, 0) == 0u) {
            meta->cacheFlags = static_cast<unsigned char>(meta->cacheFlags | 1u);
            method = nullptr;
        }
    }
    if (method == nullptr) return NilValue();
    const unsigned kind = Word(method, 0);
    const Value* const key = arguments.key;
    if (kind == 6u) {
        CallTagMethod_6127a0(state, method, object, key);
        return FreshTop(state);
    }
    const int depth = arguments.depth;
    TableReadArguments next{state, method, key, depth};
    return Get(next);
}

void TableAccess::Set(TableWriteArguments& arguments) {
    const Value* volatile subject = reinterpret_cast<const Value*>(arguments.objectWord);
    const Value* volatile key = arguments.key;
    unsigned depth = 0;
    for (;;) {
        const unsigned kind = Word(subject, 0);
        Value* volatile method;
        if (kind == 5u) {
            TableStorage* volatile table = reinterpret_cast<TableStorage*>(Word(subject, 4));
            Value* volatile slot = PrimitiveSlot(table, key, arguments.objectWord);
            const bool missing = slot == NilValue();
            table->cacheFlags = 0;
            if (missing) {
                const unsigned keyKind = Word(key, 0);
                if (keyKind == 0u) {
                    RunError_613880(arguments.state,
                        reinterpret_cast<const char*>(NFS_AT(rdata_008A4100)));
                } else if (keyKind == 3u && IsNaNKey(key) != 0) {
                    RunError_613880(arguments.state,
                        reinterpret_cast<const char*>(NFS_AT(rdata_008A40EC)));
                }
                slot = TableInsertion::Insert(arguments.state, table, key);
            }
            if (Word(slot, 0) != 0u) {
                PublishValue(slot, arguments.value);
                return;
            }
            method = StoreMethod(table, arguments.state);
            if (method == nullptr) {
                PublishValue(slot, arguments.value);
                return;
            }
        } else {
            method = ObjectStoreMethod(subject, kind, arguments.state);
            if (kind != 7u || Word(method, 0) == 0u) {
                ValueDiagnostics::RaiseTypeError(arguments.state, subject,
                    reinterpret_cast<const char*>(NFS_AT(rdata_008A420C)));
            }
        }
        if (Word(method, 0) == 6u) {
            const Value* const value = arguments.value;
            ValueStack* const state = arguments.state;
            MetamethodAssignment::Assign(state, method, subject, key, value);
            return;
        }
        subject = method;
        depth += 1u;
        if (static_cast<int>(depth) > 100) break;
    }
    RunError_613880(arguments.state,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A4228)));
}

__attribute__((naked, noipa)) const void* GetTable_60bf20(void*, void*, const void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&TableAccess::Get) : "memory");
}

NFS_TAKES_EBX_EDI_CDECL __attribute__((naked, noipa))
const void* Index_60bea0(const void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
                 : : "i"(&TableAccess::GetNonTable) : "memory");
}

__attribute__((naked, noipa)) const void* Index_60e960(void*, void*, const void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&TableAccess::GetTableIndex) : "memory");
}

__attribute__((naked, noipa)) void TableAccess::SetEntry(
    ValueStack*, const Value*, const Value*, const Value*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&TableAccess::Set) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x0060bea0, nfs::lua::Index_60bea0);
NFS_DIAGNOSTIC_CODE(0x0060bea0, nfs::lua::Index_60bea0);
NFS_BIND_CODE(0x0060bf20, nfs::lua::GetTable_60bf20);
NFS_DIAGNOSTIC_CODE(0x0060bf20, nfs::lua::GetTable_60bf20);
NFS_BIND_CODE(0x0060bf90, nfs::lua::TableAccess::SetEntry);
NFS_DIAGNOSTIC_CODE(0x0060bf90, nfs::lua::TableAccess::SetEntry);
NFS_BIND_CODE(0x0060e960, nfs::lua::Index_60e960);
NFS_DIAGNOSTIC_CODE(0x0060e960, nfs::lua::Index_60e960);
