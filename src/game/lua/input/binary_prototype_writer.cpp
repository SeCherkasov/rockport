#include "game/lua/input/binary_prototype_writer.h"

namespace nfs::lua {
namespace {
struct __attribute__((may_alias)) FunctionDumpFields {
    unsigned char unk_00[0x20];
    PrototypeName* volatile source;
    unsigned char unk_24[0x18];
    unsigned volatile definedLine;
    unsigned char unk_40[4];
    unsigned char volatile upvalues;
    unsigned char volatile parameters;
    unsigned char volatile vararg;
    unsigned char volatile stackSize;
};
static_assert(offsetof(FunctionDumpFields, definedLine) == 0x3c);
static_assert(offsetof(FunctionDumpFields, upvalues) == 0x44);
static_assert(sizeof(FunctionDumpFields) == sizeof(FunctionPrototype));
struct __attribute__((may_alias)) StringDumpFields {
    unsigned char unk_00[12];
    unsigned volatile length;
};
struct __attribute__((may_alias)) LocalDumpFields {
    PrototypeName* volatile name;
    unsigned volatile first;
    unsigned volatile last;
};
static_assert(sizeof(LocalDumpFields) == sizeof(PrototypeLocalVariable));
FunctionDumpFields& Metadata(FunctionPrototype* prototype) {
    return *reinterpret_cast<FunctionDumpFields*>(prototype);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
LocalDumpFields* LocalAt(FunctionPrototype* prototype, unsigned offset) {
    return reinterpret_cast<LocalDumpFields*>(
        reinterpret_cast<unsigned>(prototype->locals) + offset);
}

// Publish the scratch word only after the complete four-word writer packet.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteCount(
    BinaryPrototypeOutput* output, volatile unsigned* cell, unsigned count,
    void* context, ValueStack* state) {
    asm volatile("mov %[output],%%esi\n\tmov %[cell],%%edi\n\t"
        "mov %[count],%%ebx\n\tmov %[context],%%eax\n\tmov %[state],%%edx\n\t"
        "push %%eax\n\tpush $4\n\tpush %%edi\n\tpush %%edx\n\t"
        "mov %%ebx,(%%edi)\n\tcall *4(%%esi)\n\tadd $16,%%esp"
        :: [output] "m"(output), [cell] "m"(cell), [count] "m"(count),
           [context] "m"(context), [state] "m"(state)
        : "eax", "ecx", "edx", "esi", "edi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Both callback packets remain pending; the second uses the held length/text.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteStringPair(
    BinaryPrototypeOutput* output, volatile unsigned* cell, unsigned text,
    unsigned length, void* context, ValueStack* state) {
    asm volatile("mov %[output],%%esi\n\tmov %[text],%%ebx\n\tmov %[length],%%edi\n\t"
        "mov %[cell],%%ecx\n\tmov %[context],%%eax\n\tmov %[state],%%edx\n\t"
        "push %%eax\n\tpush $4\n\tpush %%ecx\n\tinc %%edi\n\tpush %%edx\n\t"
        "mov %%edi,(%%ecx)\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%eax\n\tmov (%%esi),%%ecx\n\t"
        "push %%eax\n\tpush %%edi\n\tpush %%ebx\n\tpush %%ecx\n\t"
        "call *4(%%esi)\n\tadd $32,%%esp"
        :: [output] "m"(output), [cell] "m"(cell), [text] "m"(text),
           [length] "m"(length), [context] "m"(context), [state] "m"(state)
        : "eax", "ecx", "edx", "esi", "edi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteVector(
    BinaryPrototypeOutput* output, FunctionPrototype* prototype,
    unsigned countOffset, unsigned vectorOffset) {
    volatile unsigned word;
    asm volatile("mov %[output],%%esi\n\tmov %[prototype],%%edi\n\t"
        "mov 8(%%esi),%%ecx\n\tmov %[countOffset],%%edx\n\tmov (%%edi,%%edx),%%eax\n\t"
        "push %%ecx\n\tpush $4\n\tlea %[word],%%edx\n\tmov %%eax,(%%edx)\n\t"
        "mov (%%esi),%%eax\n\tpush %%edx\n\tpush %%eax\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%ecx\n\tmov %[countOffset],%%edx\n\tmov (%%edi,%%edx),%%edx\n\t"
        "mov %[vectorOffset],%%eax\n\tmov (%%edi,%%eax),%%eax\n\tpush %%ecx\n\t"
        "mov (%%esi),%%ecx\n\tshl $2,%%edx\n\tpush %%edx\n\tpush %%eax\n\tpush %%ecx\n\t"
        "call *4(%%esi)\n\tadd $32,%%esp"
        : [word] "=m"(word)
        : [output] "m"(output), [prototype] "m"(prototype),
          [countOffset] "m"(countOffset), [vectorOffset] "m"(vectorOffset)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// The same local word is overwritten for first/last; reload the countdown
// while both packets are still pending, before returning it to the loop.
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteLocalRange(
    BinaryPrototypeOutput* output, FunctionPrototype* prototype,
    unsigned offset, volatile unsigned* remaining, volatile unsigned* word) {
    unsigned count;
    asm volatile("mov %[output],%%esi\n\tmov %[prototype],%%ebx\n\tmov %[offset],%%edi\n\t"
        "mov 24(%%ebx),%%ecx\n\tmov 8(%%esi),%%eax\n\tmov 4(%%ecx,%%edi),%%edx\n\t"
        "push %%eax\n\tpush $4\n\tmov %[word],%%ecx\n\tmov %%edx,(%%ecx)\n\t"
        "mov (%%esi),%%edx\n\tpush %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\t"
        "mov 24(%%ebx),%%eax\n\tmov 8(%%esi),%%edx\n\tmov 8(%%eax,%%edi),%%ecx\n\t"
        "push %%edx\n\tpush $4\n\tmov %[word],%%eax\n\tmov %%ecx,(%%eax)\n\t"
        "mov (%%esi),%%ecx\n\tpush %%eax\n\tpush %%ecx\n\tcall *4(%%esi)\n\t"
        "mov %[remaining],%%eax\n\tmov (%%eax),%%eax\n\tadd $32,%%esp"
        : "=a"(count)
        : [output] "m"(output), [prototype] "m"(prototype), [offset] "m"(offset),
          [remaining] "m"(remaining), [word] "m"(word)
        : "ecx", "edx", "esi", "edi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return count;
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteTag(
    BinaryPrototypeOutput* output, volatile Value* value, volatile unsigned* cell) {
    unsigned kind;
    asm volatile("mov %[output],%%esi\n\tmov %[value],%%edi\n\t"
        "movb (%%edi),%%dl\n\tmov 8(%%esi),%%eax\n\tpush %%eax\n\tpush $1\n\t"
        "mov %[cell],%%ecx\n\tmovb %%dl,(%%ecx)\n\tmov (%%esi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\t"
        "mov (%%edi),%%eax\n\tadd $16,%%esp"
        : "=a"(kind) : [output] "m"(output), [value] "m"(value), [cell] "m"(cell)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return kind;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteNumberBits(
    BinaryPrototypeOutput* output, volatile Value* value, volatile unsigned* word) {
    asm volatile("mov %[output],%%esi\n\tmov %[value],%%edi\n\t"
        "mov 8(%%esi),%%eax\n\tmov 4(%%edi),%%edx\n\tpush %%eax\n\tpush $4\n\t"
        "mov %[word],%%ecx\n\tmov %%edx,(%%ecx)\n\tmov (%%esi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\tadd $16,%%esp"
        : : [word] "m"(word), [output] "m"(output), [value] "m"(value)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Constants publish their null-string word after the first three pushes.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteEmptyConstant(
    BinaryPrototypeOutput* output, volatile unsigned* cell) {
    asm volatile("mov %[output],%%esi\n\tmov %[cell],%%edi\n\t"
        "mov 8(%%esi),%%edx\n\tmov (%%esi),%%ecx\n\t"
        "push %%edx\n\tpush $4\n\tpush %%edi\n\tmovl $0,(%%edi)\n\tpush %%ecx\n\t"
        "call *4(%%esi)\n\tadd $16,%%esp"
        :: [output] "m"(output), [cell] "m"(cell)
        : "eax", "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

enum class StringReadOrder { StateLengthContext, LengthContextState, ContextLengthState };
void WriteName(BinaryPrototypeOutput* output, PrototypeName* name,
               volatile unsigned* cell, StringReadOrder order, bool constant = false) {
    const unsigned text = reinterpret_cast<unsigned>(name) + 16u;
    if (name == nullptr || text == 0) {
        if (constant) {
            WriteEmptyConstant(output, cell);
        } else {
            void* const context = output->context;
            ValueStack* const state = output->state;
            WriteCount(output, cell, 0, context, state);
        }
        return;
    }
    auto& string = *reinterpret_cast<StringDumpFields*>(name);
    unsigned length;
    void* context;
    ValueStack* state;
    if (order == StringReadOrder::StateLengthContext) {
        state = output->state;
        length = string.length;
        context = output->context;
    } else if (order == StringReadOrder::LengthContextState) {
        length = string.length;
        context = output->context;
        state = output->state;
    } else {
        context = output->context;
        length = string.length;
        state = output->state;
    }
    WriteStringPair(output, cell, text, length, context, state);
}

// Four scalar packets survive until the stack-size byte is captured. The
// remaining section packets and three prototype words survive until ADD76.
void __attribute__((noipa, optimize("no-omit-frame-pointer"))) WriteMetadataAndSections(
    BinaryPrototypeOutput* output, FunctionPrototype* prototype, volatile unsigned* cell) {
    asm volatile("mov %[output],%%esi\n\tmov %[prototype],%%edi\n\tmov %[cell],%%ebx\n\t"
        "mov 8(%%esi),%%eax\n\tmov 60(%%edi),%%edx\n\tpush %%eax\n\tpush $4\n\t"
        "mov %%ebx,%%ecx\n\tmov %%edx,(%%ecx)\n\tmov (%%esi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%ecx\n\tmovb 68(%%edi),%%al\n\tpush %%ecx\n\tpush $1\n\t"
        "mov %%ebx,%%edx\n\tmovb %%al,(%%edx)\n\tmov (%%esi),%%eax\n\t"
        "push %%edx\n\tpush %%eax\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmovb 69(%%edi),%%cl\n\tpush %%edx\n\tpush $1\n\t"
        "mov %%ebx,%%eax\n\tmovb %%cl,(%%eax)\n\tmov (%%esi),%%ecx\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%eax\n\tmovb 70(%%edi),%%dl\n\tpush %%eax\n\tpush $1\n\t"
        "mov %%ebx,%%ecx\n\tmovb %%dl,(%%ecx)\n\tmov (%%esi),%%edx\n\t"
        "push %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%ecx\n\tmovb 71(%%edi),%%al\n\tadd $64,%%esp\n\t"
        "push %%ecx\n\tpush $1\n\tmov %%ebx,%%edx\n\tmovb %%al,(%%edx)\n\t"
        "mov (%%esi),%%eax\n\tpush %%edx\n\tpush %%eax\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov 48(%%edi),%%ecx\n\tpush %%edx\n\tpush $4\n\t"
        "mov %%ebx,%%eax\n\tmov %%ecx,(%%eax)\n\tmov (%%esi),%%ecx\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%edx\n\tmov 48(%%edi),%%eax\n\tmov 20(%%edi),%%ecx\n\t"
        "push %%edx\n\tmov (%%esi),%%edx\n\tshl $2,%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tpush %%edx\n\tcall *4(%%esi)\n\t"
        "push %%edi\n\tcall %P[locals]\n\tpush %%edi\n\tcall %P[upvalues]\n\t"
        "push %%edi\n\tcall %P[constants]\n\t"
        "mov 8(%%esi),%%ecx\n\tmov 44(%%edi),%%eax\n\tpush %%ecx\n\tpush $4\n\t"
        "mov %%ebx,%%edx\n\tmov %%eax,(%%edx)\n\tmov (%%esi),%%eax\n\t"
        "push %%edx\n\tpush %%eax\n\tcall *4(%%esi)\n\t"
        "mov 8(%%esi),%%ecx\n\tmov 44(%%edi),%%edx\n\tmov 12(%%edi),%%eax\n\t"
        "add $76,%%esp\n\tpush %%ecx\n\tmov (%%esi),%%ecx\n\tshl $2,%%edx\n\t"
        "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall *4(%%esi)\n\tadd $16,%%esp"
        :: [output] "m"(output), [prototype] "m"(prototype), [cell] "m"(cell),
           [locals] "i"(&BinaryPrototypeWriter::WriteLocals),
           [upvalues] "i"(&BinaryPrototypeWriter::WriteUpvalues),
           [constants] "i"(&BinaryPrototypeWriter::WriteConstants)
        : "eax", "ecx", "edx", "esi", "edi", "ebx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

void BinaryPrototypeWriter::WriteString(BinaryPrototypeOutput* output, PrototypeName* name) {
    volatile unsigned size;
    WriteName(output, name, &size, StringReadOrder::StateLengthContext);
}
void BinaryPrototypeWriter::WriteInstructions(BinaryPrototypeOutput* output, FunctionPrototype* prototype) {
    WriteVector(output, prototype, 0x2c, 0x0c);
}
void BinaryPrototypeWriter::WriteLines(BinaryPrototypeOutput* output, FunctionPrototype* prototype) {
    WriteVector(output, prototype, 0x30, 0x14);
}
void BinaryPrototypeWriter::WriteFunctionIncoming(FunctionPrototype* prototype, PrototypeName* parent,
    BinaryPrototypeOutput* output, volatile unsigned* cell) {
    PrototypeName* const source = Metadata(prototype).source;
    WriteString(output, source == parent ? nullptr : source);
    WriteMetadataAndSections(output, prototype, cell);
}
void BinaryPrototypeWriter::WriteLocalsIncoming(BinaryPrototypeOutput* output, volatile unsigned* cell) {
    void* const context = output->context;
    ValueStack* const state = output->state;
    auto* const prototype = reinterpret_cast<FunctionPrototype*>(*cell);
    const unsigned count = prototype->localCount;
    WriteCount(output, cell, count, context, state);
    if (Signed(count) <= 0) return;
    *cell = count;
    unsigned offset = 0;
    volatile unsigned size;
    volatile unsigned rangeWord;
    unsigned remaining;
    do {
        PrototypeName* const name = LocalAt(prototype, offset)->name;
        WriteName(output, name, &size, StringReadOrder::ContextLengthState);
        remaining = WriteLocalRange(output, prototype, offset, cell, &rangeWord);
        offset += 12u;
        --remaining;
        *cell = remaining;
    } while (remaining != 0);
}
void BinaryPrototypeWriter::WriteUpvaluesIncoming(
    BinaryPrototypeOutput* output, FunctionPrototype* volatile* incoming) {
    void* const context = output->context;
    FunctionPrototype* const prototype = *incoming;
    const unsigned count = prototype->upvalueNameCount;
    ValueStack* const state = output->state;
    volatile unsigned size;
    WriteCount(output, &size, count, context, state);
    for (unsigned index = 0; Signed(index) < Signed(count); ++index) {
        FunctionPrototype* const current = *incoming;
        PrototypeName** const names = current->upvalueNames;
        auto* const slot = reinterpret_cast<PrototypeName* volatile*>(
            reinterpret_cast<unsigned>(names) + index * 4u);
        WriteName(output, *slot, &size, StringReadOrder::LengthContextState);
    }
}
void BinaryPrototypeWriter::WriteConstantsIncoming(BinaryPrototypeOutput* output, volatile unsigned* cell) {
    void* const context = output->context;
    ValueStack* const state = output->state;
    auto* const prototype = reinterpret_cast<FunctionPrototype*>(*cell);
    const unsigned count = prototype->constantCount;
    WriteCount(output, cell, count, context, state);
    volatile unsigned numberWord;
    for (unsigned index = 0; Signed(index) < Signed(count); ++index) {
        Value* const values = prototype->constants;
        auto* const value = reinterpret_cast<volatile Value*>(
            reinterpret_cast<unsigned>(values) + index * 8u);
        const unsigned kind = WriteTag(output, value, cell);
        if (kind == 3) {
            WriteNumberBits(output, value, &numberWord);
        } else if (kind == 4) {
            auto* const name = reinterpret_cast<PrototypeName*>(value->payload);
            WriteName(output, name, cell, StringReadOrder::ContextLengthState, true);
        }
    }
    void* const nestedContext = output->context;
    ValueStack* const nestedState = output->state;
    const unsigned nestedCount = prototype->nestedCount;
    WriteCount(output, cell, nestedCount, nestedContext, nestedState);
    for (unsigned index = 0; Signed(index) < Signed(nestedCount); ++index) {
        PrototypeName* const source = Metadata(prototype).source;
        FunctionPrototype** const nested = prototype->nested;
        auto* const slot = reinterpret_cast<FunctionPrototype* volatile*>(
            reinterpret_cast<unsigned>(nested) + index * 4u);
        FunctionPrototype* const child = *slot;
        WriteFunction(child, source, output);
    }
}
}  // namespace nfs::lua
