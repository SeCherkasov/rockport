#include "game/text/localized_text.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/text/localized_formatter_storage.h"

namespace nfs::sweep53 {
void* Format_7f5e04(int key, const char* specification, ...);
}

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace nfs::text::formatter_storage {
constinit FormatterStorage localizedFormatterStorage{};
}
#endif

namespace nfs::text {
namespace {

static_assert(sizeof(short) == 2 && sizeof(unsigned) == 4);

template<class T> volatile T& Cell(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}

// The argument slots, decimal digits and two saved values share this storage.
// The native entry owns its allocation; no initialization or bounds are added.
class FormatterScratch {
public:
    explicit FormatterScratch(void* bytes) : address_(reinterpret_cast<unsigned>(bytes)) {}
    unsigned Argument(int index) const {
        return Cell<unsigned>(address_ + static_cast<unsigned>(index) * 4u);
    }
    void SetArgument(unsigned index, unsigned value) {
        Cell<unsigned>(address_ + index * 4u) = value;
    }
    unsigned Digits() const { return address_ + 0x20u; }
    unsigned Source() const { return Cell<unsigned>(address_ + 0x34u); }
    void SetSource(unsigned source) { Cell<unsigned>(address_ + 0x34u) = source; }
    unsigned OutputOffset() const { return Cell<unsigned>(address_ + 0x38u); }
    void SetOutputOffset(unsigned offset) { Cell<unsigned>(address_ + 0x38u) = offset; }
private:
    unsigned address_;
};

class LocalizedOutputRing {
public:
    static unsigned Base() {
        return reinterpret_cast<unsigned>(&formatter_storage::State().outputs[0][0]);
    }
    static unsigned SelectOffset() {
        const unsigned slot = Index();
        return (slot < formatter_storage::kOutputCount ? slot : 0u) << 11;
    }
    static unsigned Advance() {
        const unsigned slot = Index();
        const unsigned next = slot < formatter_storage::kOutputCount - 1 ? slot + 1 : 0;
        Index() = next;
        return next;
    }
private:
    static volatile unsigned& Index() { return formatter_storage::State().nextOutput; }
};
static_assert(formatter_storage::kOutputBytes == (1u << 11));

// The lookup has one cdecl argument. Its caller-saved outputs remain live on
// the null path; POP ECX reads the actual copied key after the callback.
__attribute__((naked, noinline)) void LookupTemplate(
        LocalizedTextRegisters*, volatile unsigned*) {
    asm volatile("pushl %%ebx\n\tmovl 8(%%esp), %%ebx\n\t"
        "movl 12(%%esp), %%edx\n\tpushl (%%edx)\n\t"
        "movl (%%ebx), %%eax\n\tmovl 4(%%ebx), %%ecx\n\tmovl 8(%%ebx), %%edx\n\t"
        "call *%0\n\tpopl %%ecx\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%ecx, 4(%%ebx)\n\tmovl %%edx, 8(%%ebx)\n\t"
        "popl %%ebx\n\tret"
        : : "m"(formatter_storage::State().lookupCallback) : "memory");
}

void CollectArguments(unsigned specification, volatile unsigned* arguments,
                      FormatterScratch& scratch, LocalizedTextRegisters* registers) {
    int length = 0;
    if (specification != 0) {
        unsigned walk = specification;
        registers->edx = specification + 1u;
        unsigned char letter;
        do {
            letter = Cell<unsigned char>(walk++);
            registers->ecx = (registers->ecx & ~0xffu) | letter;
        } while (letter != 0);
        length = static_cast<int>(walk - registers->edx);
    }
    registers->eax = 0;
    if (length <= 0) return;
    registers->ecx = reinterpret_cast<unsigned>(arguments + 1);
    for (int index = 0; index < length; ++index) {
        unsigned kind = static_cast<unsigned>(
            static_cast<int>(Cell<signed char>(specification + static_cast<unsigned>(index)))) - 'c';
        bool byte = kind == 0;
        bool word = false;
        if (!byte) {
            --kind;
            word = kind == 0;
            if (!word) {
                kind -= 12u;
                word = kind == 0;
                if (!word) {
                    kind -= 3u;
                    word = kind == 0;
                }
            }
        }
        registers->edx = kind;
        if (byte || word) {
            registers->ecx += 4u;
            const unsigned value = byte ? static_cast<unsigned>(static_cast<int>(
                Cell<signed char>(registers->ecx))) : Cell<unsigned>(registers->ecx);
            registers->edx = value;
            scratch.SetArgument(static_cast<unsigned>(index), value);
        }
        registers->eax = static_cast<unsigned>(index) + 1u;
    }
}

class OutputCursor {
public:
    explicit OutputCursor(unsigned start)
        : current_(start), last_(start + formatter_storage::kOutputBytes - sizeof(short)) {}

    void Append(short unit) {
        if (current_ == last_) return;
        Cell<short>(current_) = unit;
        current_ += sizeof(short);
    }

    void Terminate() const {
        // Native AND WORD [output],AX reads the destination before clearing it.
        const short last = Cell<short>(current_);
        Cell<short>(current_) = static_cast<short>(last & 0);
    }

private:
    unsigned current_;
    unsigned last_;
};

void WriteDecimal(int value, FormatterScratch& scratch, OutputCursor& output) {
    if (value < 0) {
        value = static_cast<int>(0u - static_cast<unsigned>(value));
        output.Append('-');
    }
    int count = 0;
    int scan = value;
    do {
        scan /= 10;
        ++count;
    } while (scan != 0);
    const unsigned digits = scratch.Digits();
    Cell<char>(digits + static_cast<unsigned>(count)) = 0;
    int left = count;
    int rest = value;
    do {
        const int quotient = rest / 10;
        const int remainder = rest % 10;
        --left;
        Cell<char>(digits + static_cast<unsigned>(left)) = static_cast<char>(remainder + '0');
        rest = quotient;
    } while (left != 0);
    unsigned walk = digits;
    signed char digit = Cell<signed char>(walk);
    while (digit != 0) {
        output.Append(static_cast<short>(digit));
        digit = Cell<signed char>(++walk);
    }
}

void WriteText(unsigned source, OutputCursor& output) {
    for (;;) {
        const short unit = Cell<short>(source);
        if (unit == 0) return;
        output.Append(unit);
        source += 2u;
    }
}

}  // namespace

void LocalizedTextFormatter::FormatBorrowed(
        volatile unsigned* arguments, void* bytes, LocalizedTextRegisters* registers) {
    FormatterScratch scratch(bytes);
    unsigned specification = arguments[1];
    CollectArguments(specification, arguments, scratch, registers);
    LookupTemplate(registers, arguments);
    unsigned source = registers->eax;
    if (source == 0) return;

    unsigned offset = LocalizedOutputRing::SelectOffset();
    scratch.SetSource(source);
    scratch.SetOutputOffset(offset);
    OutputCursor output(LocalizedOutputRing::Base() + offset);
    bool pending = false;
    for (;;) {
        if (pending) {
            const int index = static_cast<int>(Cell<short>(source)) - '1';
            const char kind = Cell<char>(specification + static_cast<unsigned>(index));
            if (kind == 'd') {
                WriteDecimal(static_cast<int>(scratch.Argument(index)), scratch, output);
                offset = scratch.OutputOffset();
            } else if (kind == 's') {
                WriteText(scratch.Argument(index), output);
            }
            source = scratch.Source();
            specification = arguments[1];
            pending = false;
        } else {
            const short unit = Cell<short>(source);
            if (unit == '%') pending = true;
            else if (unit != '"') output.Append(unit);
        }
        const short taken = Cell<short>(source);
        source += 2u;
        scratch.SetSource(source);
        if (taken == 0) break;
    }
    output.Terminate();
    const unsigned remainder = LocalizedOutputRing::Advance();
    registers->eax = LocalizedOutputRing::Base() + offset;
    registers->ecx = formatter_storage::kOutputCount;
    registers->edx = remainder;
}

__attribute__((naked, noinline)) void LocalizedTextFormatter::FormatKey(
        LocalizedTextRegisters*) {
    asm volatile("pushl %%ebx\n\tmovl 8(%%esp), %%ebx\n\t"
        "movl (%%ebx), %%eax\n\tmovl 4(%%ebx), %%ecx\n\tmovl 8(%%ebx), %%edx\n\t"
        "pushl $0\n\tpushl %%eax\n\tcall %c0\n\tpopl %%ecx\n\tpopl %%ecx\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%ecx, 4(%%ebx)\n\tmovl %%edx, 8(%%ebx)\n\t"
        "popl %%ebx\n\tret"
        : : "i"(&sweep53::Format_7f5e04) : "memory");
}

void* LocalizedTextFormatter::SetLookupCallback(void* callback) {
    formatter_storage::State().lookupCallback = callback;
    return callback;
}

void* LocalizedTextFormatter::FormatWithText(
        int key, const char* specification, const void* text) {
    return sweep53::Format_7f5e04(key, specification, text);
}

}  // namespace nfs::text

namespace nfs::sweep53 {
__attribute__((naked)) void* Format_7f5e04(int, const char*, ...) {
    // Keep the native scratch at EBP-3c and arguments at EBP+8/+c/+10.
    asm volatile("pushl %%ebp\n\tmovl %%esp, %%ebp\n\tsubl $0x3c, %%esp\n\t"
        "pushl %%ebx\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "pushl %%edx\n\tpushl %%ecx\n\tpushl %%eax\n\tmovl %%esp, %%eax\n\t"
        "leal -0x3c(%%ebp), %%edx\n\tleal 8(%%ebp), %%ecx\n\t"
        "pushl %%eax\n\tpushl %%edx\n\tpushl %%ecx\n\tcall %c0\n\t"
        "leal 12(%%esp), %%esp\n\tpopl %%eax\n\tpopl %%ecx\n\tpopl %%edx\n\t"
        "popl %%edi\n\tpopl %%esi\n\tpopl %%ebx\n\tleave\n\tret"
        : : "i"(&text::LocalizedTextFormatter::FormatBorrowed) : "memory");
}
}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f5df7, nfs::text::LocalizedTextFormatter::SetLookupCallback);
NFS_DIAGNOSTIC_CODE(0x007f5df7, nfs::text::LocalizedTextFormatter::SetLookupCallback);
NFS_BIND_CODE(0x007f5e04, nfs::sweep53::Format_7f5e04);
NFS_DIAGNOSTIC_CODE(0x007f5e04, nfs::sweep53::Format_7f5e04);
