#include "game/lua/debug/value_diagnostics.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/strings/value_concatenation.h"
#include "game/lua/values/binary_metamethod_event.h"
#include "game/lua/strings/interned_string.h"
#include "game/lua/memory/block_allocator.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
void RunError_613880(void*, const char*, ...);

namespace {
template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
unsigned Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned*>(
        static_cast<const unsigned char*>(base) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
Value* Slot(const void* base, unsigned offset) {
    return static_cast<Value*>(Offset(base, offset));
}
InternedString* Text(const Value* value) {
    return reinterpret_cast<InternedString*>(Word(value, 4));
}

// Only the scratch-buffer fields observed by this controller are modeled.
struct __attribute__((may_alias)) ConcatenationScratch {
    unsigned char unk_00[0x18];
    char* volatile bytes;
    unsigned volatile capacity;
};
static_assert(offsetof(ConcatenationScratch, bytes) == 0x18);
static_assert(offsetof(ConcatenationScratch, capacity) == 0x1c);

struct ScratchGrowth {
    ValueStack* state;
    ConcatenationScratch* scratch;
    unsigned was;
    unsigned wanted;
};
static_assert(offsetof(ScratchGrowth, wanted) == 12);

// 6129D9..6129E1: three words are pending before the block is read.
__attribute__((naked, noipa)) void* NFS_STDCALL GrowScratch(const ScratchGrowth*) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-8\n\t"
        "movl 8(%%esp),%%esi\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%%esi),%%eax\n\tmovl 24(%%eax),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl (%%esi)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[resize]\n\t"
        "addl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $4"
        : : [resize] "i"(&BlockAllocator::Resize) : "memory");
}

struct StringPublication {
    ValueStack* state;
    const char* bytes;
    unsigned length;
    Value* destination;
};
static_assert(offsetof(StringPublication, destination) == 12);

// Pending intern arguments precede the tag; the destination survives callbacks.
__attribute__((naked, noipa)) void NFS_STDCALL PublishString(const StringPublication*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebx,-8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi,-12\n\t"
        "movl 12(%%esp),%%esi\n\tmovl (%%esi),%%edx\n\tmovl 12(%%esi),%%ebx\n\t"
        "pushl 8(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tmovl $4,(%%ebx)\n\t"
        "call %P[intern]\n\tmovl %%eax,4(%%ebx)\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%ebx\n\tret $4"
        : : [intern] "i"(&InternedString::Intern) : "memory");
}

void CopyForward(void* destination, const void* source, unsigned size) {
    unsigned words = size >> 2;
    const unsigned tail = size & 3u;
    asm volatile("rep movsl\n\tmovl %3,%%ecx\n\trep movsb"
        : "+&D"(destination), "+&S"(source), "+&c"(words)
        : "r"(tail) : "memory", "cc");
}
bool MakeString(ValueStack* state, Value* value) {
    return Word(value, 0) == 4u || ScalarTextConversion::ConvertNumber(state, value) != 0;
}
}  // namespace

void ValueConcatenation::Run(ValueStack*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueConcatenation::FoldArguments) : "memory");
}

void ValueConcatenation::FoldArguments(ConcatenationRunArguments& arguments) {
    for (;;) {
        ValueStack* volatile heldState = arguments.state;
        const unsigned base = Word(heldState, 0xc);
        const unsigned last = static_cast<unsigned>(arguments.last);
        Value* const top = reinterpret_cast<Value*>(base + last * 8u + 8u);
        Value* const first = Slot(top, 0xfffffff0u);
        Value* const second = Slot(top, 0xfffffff8u);
        unsigned folded = 2;

        if (!MakeString(heldState, first) || !MakeString(heldState, second)) {
            if (BinaryMetamethodEvent::Run(heldState, first, second, first, 0xdu) == 0) {
                const Value* const blamed = Word(first, 0) == 4u ? second : first;
                ValueDiagnostics::RaiseTypeError(heldState, blamed,
                    reinterpret_cast<const char*>(NFS_AT(rdata_008A41D8)));
            }
        } else {
            const unsigned tailLength = Text(second)->byteLength;
            if (tailLength != 0) {
                unsigned length = Text(first)->byteLength + tailLength;
                if (arguments.total > 2) {
                    Value* walk = Slot(top, 0xffffffe8u);
                    while (MakeString(heldState, walk)) {
                        const unsigned nextLength = Text(walk)->byteLength;
                        const int total = arguments.total;
                        length += nextLength;
                        ++folded;
                        walk = Slot(walk, 0xfffffff8u);
                        if (static_cast<int>(folded) >= total) break;
                    }
                }
                if (length > 0xfffffffdu) {
                    RunError_613880(heldState,
                        reinterpret_cast<const char*>(NFS_AT(rdata_008A4328)));
                }
                ConcatenationScratch* volatile scratch =
                    Field<ConcatenationScratch*>(heldState, 0x10);
                const unsigned have = scratch->capacity;
                if (length > have) {
                    volatile unsigned wanted = length < 0x20u ? 0x20u : length;
                    ScratchGrowth growth{heldState, scratch, have, wanted};
                    void* const replacement = GrowScratch(&growth);
                    scratch->bytes = static_cast<char*>(replacement);
                    scratch->capacity = wanted;
                }
                char* const buffer = scratch->bytes;
                unsigned written = 0;
                if (static_cast<int>(folded) > 0) {
                    Value* slot = Slot(top, 0u - folded * 8u);
                    unsigned remaining = folded;
                    do {
                        InternedString* const text = Text(slot);
                        const unsigned size = text->byteLength;
                        CopyForward(Offset(buffer, written), Offset(text, 0x10), size);
                        written += size;
                        slot = Slot(slot, 8);
                    } while (--remaining != 0);
                }
                ValueStack* const freshState = arguments.state;
                Value* const result = Slot(top, 0u - folded * 8u);
                StringPublication publication{freshState, buffer, written, result};
                PublishString(&publication);
            }
        }
        const unsigned total = static_cast<unsigned>(arguments.total);
        const unsigned tailLast = static_cast<unsigned>(arguments.last);
        const unsigned nextTotal = total + 1u - folded;
        const unsigned nextLast = tailLast + 1u - folded;
        arguments.total = static_cast<int>(nextTotal);
        arguments.last = static_cast<int>(nextLast);
        if (static_cast<int>(nextTotal) <= 1) return;
    }
}

void ValueConcatenation::Top(ValueStack*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ValueConcatenation::TopArguments) : "memory");
}
void ValueConcatenation::TopArguments(ConcatenationTopArguments& arguments) {
    volatile int heldCount = arguments.count;
    if (heldCount >= 2) {
        ValueStack* volatile heldState = arguments.state;
        const unsigned initialTop = Word(heldState, 8);
        const unsigned base = Word(heldState, 0xc);
        const unsigned distance = initialTop - base;
        const int last = (static_cast<int>(distance) >> 3) - 1;
        Run(heldState, heldCount, last);
        const unsigned top = Word(heldState, 8);
        Field<Value*>(heldState, 8) = reinterpret_cast<Value*>(
            top + 8u - static_cast<unsigned>(heldCount) * 8u);
    } else if (heldCount == 0) {
        ValueStack* volatile heldState = arguments.state;
        Value* const top = Field<Value*>(heldState, 8);
        StringPublication publication{heldState, nullptr, 0u, top};
        PublishString(&publication);
        Field<Value*>(heldState, 8) = Slot(Field<Value*>(heldState, 8), 8);
    }
}

void ValueConcatenation::RewriteError(ConcatenationErrorArguments& arguments) {
    const Value* blamed = arguments.first;
    if (Word(blamed, 0) == 4u)
        blamed = static_cast<const Value*>(arguments.second);
    arguments.second = reinterpret_cast<const char*>(NFS_AT(rdata_008A41D8));
    arguments.first = blamed;
}
void ValueConcatenation::Error(ValueStack*, const Value*, const Value*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "jmp %P1"
                 : : "i"(&ValueConcatenation::RewriteError), "i"(&ValueDiagnostics::RaiseTypeError) : "memory");
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x006128d0, nfs::lua::ValueConcatenation::Run);
NFS_DIAGNOSTIC_CODE(0x006128d0, nfs::lua::ValueConcatenation::Run);
NFS_BIND_CODE(0x00614ea0, nfs::lua::ValueConcatenation::Top);
NFS_DIAGNOSTIC_CODE(0x00614ea0, nfs::lua::ValueConcatenation::Top);
NFS_BIND_CODE(0x0060b6c0, nfs::lua::ValueConcatenation::Error);
NFS_DIAGNOSTIC_CODE(0x0060b6c0, nfs::lua::ValueConcatenation::Error);
