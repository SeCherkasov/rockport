#include "game/lua/input/binary_chunk_writer.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
int BinaryChunkWriter::WriteTop(ValueStack* state, BinaryChunkWrite* writer, void* context) {
    const unsigned topAddress = reinterpret_cast<unsigned>(
        static_cast<volatile ValueStack*>(state)->top) - 8u;
    auto* const top = reinterpret_cast<const volatile Value*>(topAddress);
    if (top->kind != 6) return 0;
    const unsigned closure = top->payload;
    if (*reinterpret_cast<const volatile unsigned char*>(closure + 6u) != 0) return 0;
    if (*reinterpret_cast<const volatile unsigned char*>(closure + 7u) != 0) return 0;
    auto* const prototype = *reinterpret_cast<FunctionPrototype* const volatile*>(closure + 0xcu);
    WriteChunk(state, prototype, writer, context);
    return 1;
}

namespace {
struct HeaderScratch {
    unsigned char unk_00[3];
    unsigned char byte;
    unsigned number;
};
static_assert(offsetof(HeaderScratch, byte) == 3);
static_assert(offsetof(HeaderScratch, number) == 4);
static_assert(sizeof(HeaderScratch) == 8);
}

int __attribute__((noipa, optimize("no-omit-frame-pointer")))
BinaryChunkWriter::WriteBlock(BinaryPrototypeOutput* output, unsigned size,
                              const void* const volatile* block) {
    int result;
    asm volatile("mov %[output],%%esi\n\tmov %[size],%%edx\n\t"
        "mov 8(%%esi),%%ecx\n\tpush %%ecx\n\tmov %[block],%%ecx\n\t"
        "mov (%%ecx),%%ecx\n\tpush %%edx\n\tmov (%%esi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\tadd $16,%%esp"
        : "=a"(result)
        : [output] "m"(output), [size] "m"(size), [block] "m"(block)
        : "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
BinaryChunkWriter::WriteByte(BinaryPrototypeOutput* output, volatile unsigned* value) {
    int result;
    asm volatile("mov %[output],%%esi\n\tmov %[value],%%edi\n\t"
        "mov 8(%%esi),%%edx\n\tmovb (%%edi),%%cl\n\tpush %%edx\n\t"
        "mov (%%esi),%%edx\n\tmovb %%cl,(%%edi)\n\tpush $1\n\tpush %%edi\n\t"
        "push %%edx\n\tcall *4(%%esi)\n\tadd $16,%%esp"
        : "=a"(result) : [output] "m"(output), [value] "m"(value)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

// Each batch keeps four callback packets until ADD64. Every byte callback
// shares one byte; the final number occupies the adjacent four-byte word.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
BinaryChunkWriter::WriteHeader(BinaryPrototypeOutput* output) {
    HeaderScratch scratch;
    asm volatile("mov %[output],%%esi\n\tlea %[scratch],%%edi\n\tlea 4(%%edi),%%ebx\n\tadd $3,%%edi\n\t"
        "mov 8(%%esi),%%eax\n\tmov (%%esi),%%ecx\n\tpush %%eax\n\tpush $4\n\t"
        "push %[signature]\n\tpush %%ecx\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $0x50,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $1,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $4,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tadd $64,%%esp\n\t"
        "push %%edx\n\tpush $1\n\tpush %%edi\n\tpush %%ecx\n\t"
        "movb $4,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $4,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $6,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $8,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tadd $64,%%esp\n\t"
        "push %%edx\n\tpush $1\n\tmovb $9,(%%edi)\n\tpush %%edi\n\tpush %%ecx\n\t"
        "call *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $9,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $1\n\t"
        "push %%edi\n\tpush %%ecx\n\tmovb $4,(%%edi)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\tpush %%edx\n\tpush $4\n\t"
        "push %%ebx\n\tpush %%ecx\n\tmovl $0x4befaf3b,(%%ebx)\n\t"
        "call *4(%%esi)\n\tadd $64,%%esp"
        : [scratch] "=m"(scratch)
        : [output] "m"(output), [signature] "i"(NFS_AT(rdata_008A41FC, 0x8))
        : "eax", "ecx", "edx", "esi", "edi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void BinaryChunkWriter::WriteChunkIncoming(volatile unsigned* arguments) {
    auto* const state = reinterpret_cast<ValueStack*>(arguments[0]);
    auto* const writer = reinterpret_cast<BinaryChunkWrite*>(arguments[2]);
    void* const context = reinterpret_cast<void*>(arguments[3]);
    BinaryPrototypeOutput output{state, writer, context};
    WriteHeader(&output);
    // Header callbacks precede the native read of the original prototype cell.
    auto* const prototype = reinterpret_cast<FunctionPrototype*>(arguments[1]);
    BinaryPrototypeWriter::WriteFunction(prototype, nullptr, &output);
}
}  // namespace nfs::lua
