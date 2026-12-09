#include "game/lua/tables/table_key_lookup.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/lua/tables/table_iteration.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);

namespace {
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}

void StoreWord(void* base, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(base) + offset) = value;
}

void* Address(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}

Value* NilValue() {
    return reinterpret_cast<Value*>(NFS_AT(
        rdata_008A3C00, __builtin_offsetof(::nfs::copy::Rdata_008A3C00, field_5C)));
}

// Low word: FTOL's low EAX. High word: the native ordered/exact test.
// The integer is stored before the second, fresh read of the key's payload.
__attribute__((naked, noipa)) unsigned long long ProbeInteger(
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

// FILD reads the overwritten original table word. The key stores may alias
// that word or the table's array pointer; the array is fetched afterwards.
__attribute__((naked, noipa)) void PublishArrayKey(
    Value*, volatile unsigned*, unsigned) {
    asm volatile("movl 4(%%esp),%%edx\n\tmovl 8(%%esp),%%ecx\n\t"
                 "movl 12(%%esp),%%eax\n\tmovl %%eax,(%%ecx)\n\t"
                 "fildl (%%ecx)\n\tmovl $3,(%%edx)\n\tfstps 4(%%edx)\n\tret"
                 : : : "memory");
}
}  // namespace

int TableIteration::Position(const Value* key, TableStorage* table,
                             ValueStack* const volatile& stateCell,
                             volatile unsigned& numericScratch) {
    const Value* volatile heldKey = key;
    TableStorage* volatile heldTable = table;
    const unsigned kind = Word(heldKey, 0);
    if (kind == 0u) return -1;
    if (kind == 3u) {
        const unsigned long long probe = ProbeInteger(heldKey, &numericScratch);
        const unsigned whole = static_cast<unsigned>(probe);
        const int signedWhole = static_cast<int>(whole);
        if (static_cast<unsigned>(probe >> 32) != 0u && signedWhole >= 1 &&
            ((whole - 1u) & 0xff000000u) == 0u && signedWhole >= 0 &&
            signedWhole <= static_cast<int>(heldTable->arrayCount))
            return static_cast<int>(whole - 1u);
    }

    void* volatile slot = TableKeyLookup::Lookup(heldTable, heldKey);
    if (slot == NilValue()) {
        using Raise = void(void*, const char*, ...);
        Named<Raise>(&RunError_613880)(
            stateCell, reinterpret_cast<const char*>(NFS_AT(rdata_008A43C4)));
    }
    // A returning error keeps the slot, but nodes/count are read anew.
    const unsigned nodes = reinterpret_cast<unsigned>(heldTable->nodes);
    const unsigned count = heldTable->arrayCount;
    const unsigned distance = reinterpret_cast<unsigned>(slot) - nodes - 8u;
    return static_cast<int>(distance / 20u + count);
}

int TableIteration::NextEntry(TableNextArguments& arguments) {
    ValueStack* volatile heldState = arguments.state;
    Value* volatile heldKey = arguments.key;
    TableStorage* volatile heldTable =
        reinterpret_cast<TableStorage*>(arguments.tableWord);
    unsigned volatile numericScratch = 0;
    unsigned at = static_cast<unsigned>(
        Position(heldKey, heldTable, heldState, numericScratch)) + 1u;
    const unsigned filled = heldTable->arrayCount;
    if (static_cast<int>(at) < static_cast<int>(filled)) {
        void* entry = Address(heldTable->array, at * 8u);
        for (;;) {
            if (Word(entry, 0) != 0u) {
                PublishArrayKey(heldKey, &arguments.tableWord, at + 1u);
                void* const value = Address(heldTable->array, at * 8u);
                StoreWord(heldKey, 8, Word(value, 0));
                StoreWord(heldKey, 12, Word(value, 4));
                return 1;
            }
            at += 1u;
            entry = Address(entry, 8u);
            if (static_cast<int>(at) >= static_cast<int>(filled)) break;
        }
    }

    at -= filled;
    const unsigned buckets = 1u << (heldTable->hashExponent & 31u);
    if (static_cast<int>(at) < static_cast<int>(buckets)) {
        void* const hash = heldTable->nodes;
        void* node = Address(hash, at * 20u + 8u);
        for (;;) {
            if (Word(node, 0) != 0u) {
                const unsigned step = at * 20u;
                StoreWord(heldKey, 0, Word(hash, step));
                StoreWord(heldKey, 4, Word(hash, step + 4u));
                void* const value = Address(heldTable->nodes, step + 8u);
                StoreWord(heldKey, 8, Word(value, 0));
                StoreWord(heldKey, 12, Word(value, 4));
                return 1;
            }
            at += 1u;
            node = Address(node, 20u);
            if (static_cast<int>(at) >= static_cast<int>(buckets)) break;
        }
    }
    return 0;
}

int TableIteration::NextPair(const TableNextPairArguments& arguments) {
    const int index = arguments.index;
    ValueStack* volatile heldState = arguments.state;
    Value* value;
    if (index > 0) {
        const unsigned base = Word(heldState, 0x0c);
        value = reinterpret_cast<Value*>(base + static_cast<unsigned>(index) * 8u - 8u);
    } else {
        value = heldState->PseudoIndex(index);
    }

    const unsigned top = Word(heldState, 8);
    const unsigned table = Word(value, 4);
    TableNextArguments next{heldState, table, reinterpret_cast<Value*>(top - 8u)};
    const int found = NextEntry(next);
    const unsigned freshTop = Word(heldState, 8);
    StoreWord(heldState, 8, found != 0 ? freshTop + 8u : freshTop - 8u);
    return found;
}

// Keep the old EAX/EDI entry. Its saved ECX cell is also the private numeric
// scratch: nonnumeric keys restore incoming ECX; numeric keys restore FTOL's
// low word. The original state word is borrowed through the C++ stage.
int __attribute__((naked, noipa)) KeyPosition_613fd0(const void*, void*, void*) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1,-8\n\t"
                 "movl %%esp,%%edx\n\tleal 8(%%esp),%%ecx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $16,%%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\tret"
                 : : "i"(&TableIteration::Position) : "memory");
}

int __attribute__((naked, noipa)) NextEntry_614060(void*, void*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&TableIteration::NextEntry) : "memory");
}

int __attribute__((naked, noipa)) NextPair_614e50(void*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&TableIteration::NextPair) : "memory");
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x00613fd0, nfs::lua::KeyPosition_613fd0);
NFS_DIAGNOSTIC_CODE(0x00613fd0, nfs::lua::KeyPosition_613fd0);
NFS_BIND_CODE(0x00614060, nfs::lua::NextEntry_614060);
NFS_DIAGNOSTIC_CODE(0x00614060, nfs::lua::NextEntry_614060);
NFS_BIND_CODE(0x00614e50, nfs::lua::NextPair_614e50);
NFS_DIAGNOSTIC_CODE(0x00614e50, nfs::lua::NextPair_614e50);
