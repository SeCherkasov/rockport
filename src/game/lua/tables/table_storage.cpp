#include "game/lua/tables/table_storage.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
namespace {

__attribute__((noipa)) void InitializePrefix(TableStorage* table, TableStorage* metatable) {
    table->metatable = metatable;
    table->cacheFlags = 0xff;
    table->array = nullptr;
    table->arrayCount = 0;
    table->hashExponent = 0;
    table->nodes = nullptr;
}

// 60BCF8..BD37: keep the allocator's five words through both register
// adapters. Array size is read after allocation, exponent after array growth.
// Prefix stores execute with the growth state word already pending.
__attribute__((naked, noipa)) TableStorage* ConstructStorage(
        ValueStack*, const volatile int*, const volatile int*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "movl 20(%%esp), %%ebp\n\t"
        "pushl $5\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x20\n\t.cfi_adjust_cfa_offset 4\n\txorl %%ebx, %%ebx\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(6371696) "\n\t"
        "movl 0x2c(%%esp), %%edi\n\tmovl (%%edi), %%edi\n\tmovl %%eax, %%esi\n\t"
        "movl 0x10(%%ebp), %%eax\n\tmovl 0x38(%%eax), %%ecx\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[prefix]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "call " NFS_ASM_CODE(6323040) "\n\t"
        "movl 0x34(%%esp), %%edx\n\tmovl (%%edx), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%ebp, %%ebx\n\tcall " NFS_ASM_CODE(6323120) "\n\t"
        "addl $0x1c, %%esp\n\t.cfi_adjust_cfa_offset -28\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\tmovl %%esi, %%eax\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [prefix] "i"(&InitializePrefix) : "memory");
}

// 60E2EB..E32C: both five-word allocator packets remain pending. Type5
// publication follows the first packet; prefix stores follow the second.
__attribute__((naked, noipa)) TableStorage* AllocateEmptyArray(
        ValueStack*, Value*, unsigned volatile*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "movl 20(%%esp), %%edi\n\tmovl 24(%%esp), %%ebp\n\t"
        "pushl $5\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x20\n\t.cfi_adjust_cfa_offset 4\n\txorl %%ebx, %%ebx\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\tmovl $5, (%%ebp)\n\t"
        "call " NFS_ASM_CODE(6371696) "\n\tmovl %%eax, %%esi\n\t"
        "movl 0x10(%%edi), %%eax\n\tmovl 0x38(%%eax), %%ecx\n\t"
        "pushl $6\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[prefix]\n\taddl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "call " NFS_ASM_CODE(6371696) "\n\tmovl %%eax, 0x0c(%%esi)\n\t"
        "movl 0x1c(%%esi), %%eax\n\tmovl 0x44(%%esp), %%ecx\n\tmovl %%eax, (%%ecx)\n\t"
        "addl $0x28, %%esp\n\t.cfi_adjust_cfa_offset -40\n\tmovl %%esi, %%eax\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [prefix] "i"(&InitializePrefix) : "memory");
}

void ClearArrayTail(TableStorage* table, unsigned count) {
    // The zero-byte allocator may have changed count. Native checks the
    // signed count, then repeats according to the sign of each wrapping ADD.
    if ((count & 0x80000000u) != 0) {
        unsigned cursor = count << 3;
        do {
            cursor += sizeof(Value);
            const unsigned array = reinterpret_cast<unsigned>(table->array);
            *reinterpret_cast<unsigned volatile*>(array + cursor - sizeof(Value)) = 0;
        } while ((cursor & 0x80000000u) != 0);
    }
    table->arrayCount = 0;
}

}  // namespace

// This named API is also the physical three-word boundary for direct callers.
// Preserve addresses of the incoming sizes instead of copying their values.
__attribute__((naked, noipa)) TableStorage* TableStorage::Create(
        ValueStack*, int, int) {
    asm volatile(
        "leal 12(%%esp), %%eax\n\tleal 8(%%esp), %%edx\n\tmovl 4(%%esp), %%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[construct]\n\t"
        "leal 12(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [construct] "i"(&ConstructStorage) : "memory");
}

void* TableStorage::PushEmpty(ValueStack* state) {
    auto* const fields = static_cast<volatile ValueStack*>(state);
    Value* const slot = fields->top;
    unsigned volatile count;
    TableStorage* const table = AllocateEmptyArray(state, slot, &count);
    ClearArrayTail(table, count);

    auto* const empty = reinterpret_cast<TableNode*>(
        reinterpret_cast<unsigned>(fields->shared) + 0x40u);
    table->nodes = empty;
    table->hashExponent = 0;
    table->freeNode = empty;
    static_cast<volatile Value*>(slot)->payload = reinterpret_cast<unsigned>(table);
    fields->top = reinterpret_cast<Value*>(
        reinterpret_cast<unsigned>(fields->top) + sizeof(Value));
    return empty;
}

__attribute__((naked)) void* NewTable_60bcf0(void*, int, int) {
    asm volatile("jmp %P[create]" : : [create] "i"(&TableStorage::Create));
}
void* PushNewTable_60e2e0(void* state) {
    return TableStorage::PushEmpty(static_cast<ValueStack*>(state));
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x0060bcf0, nfs::lua::NewTable_60bcf0);
NFS_DIAGNOSTIC_CODE(0x0060bcf0, nfs::lua::NewTable_60bcf0);
NFS_BIND_CODE(0x0060e2e0, nfs::lua::PushNewTable_60e2e0);
NFS_DIAGNOSTIC_CODE(0x0060e2e0, nfs::lua::PushNewTable_60e2e0);
