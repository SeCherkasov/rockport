#include "game/video/subtitles/subtitle_shared_text.h"
#include "game/video/subtitles/subtitle_field_parser.h"
#include "game/runtime/locale/characters.h"
#include "game/string/numbers/integer_parser.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/video/original_data/objects.h"

namespace nfs::video {
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile Word& Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
volatile Byte& Character(unsigned address) { return *reinterpret_cast<volatile Byte*>(address); }
int SignedByte(unsigned char byte) { return static_cast<signed char>(byte); }
unsigned long long ReturnWithRegister(unsigned result, unsigned heldRegister) {
    return static_cast<unsigned long long>(heldRegister) << 32 | result;
}
} // namespace

// Frame starts at EBP-8: displacement,index,saved EBP,return,text argument.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long SubtitleFieldParser::CompareIncoming(const char* keyword,
    volatile unsigned* frame, unsigned savedEbx, unsigned savedEsi) {
    const unsigned first = Address(keyword);
    frame[1] = 0;
    const unsigned char initial = Character(first);
    frame[-1] = savedEbx;
    frame[-2] = savedEsi;
    unsigned current = first;
    if (initial != 0) {
        frame[0] = frame[4] - first;
        do {
            const unsigned displacement = frame[0];
            const unsigned char there = Character(displacement + current);
            if (there == 0) break;
            const unsigned lowered = static_cast<unsigned>(
                ::nfs::runtime::LocaleCharacters::ToLower(SignedByte(there)));
            const unsigned char here = Character(current);
            const unsigned folded = static_cast<unsigned>(
                ::nfs::runtime::LocaleCharacters::ToLower(SignedByte(here)));
            const unsigned difference = folded - lowered;
            if (difference != 0) {
                const unsigned heldEsi = frame[-2];
                return ReturnWithRegister(difference, heldEsi);
            }
            const unsigned index = frame[1];
            frame[1] = index + 1u;
            ++current;
        } while (Character(current) != 0);
    }
    const unsigned index = frame[1];
    const unsigned left = static_cast<unsigned>(SignedByte(Character(first + index)));
    const unsigned second = frame[4];
    const unsigned right = static_cast<unsigned>(SignedByte(Character(second + index)));
    const unsigned heldEsi = frame[-2];
    return ReturnWithRegister(left - right, heldEsi);
}

// Frame starts at EBP-34: five indexes, five keyword pointers, answer,
// comparison index, saved byte at+33; actual length argument is word15.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long SubtitleFieldParser::JustificationIncoming(char* text,
    volatile unsigned* frame, unsigned savedEsi, unsigned savedEdi) {
    frame[-1] = savedEsi;
    unsigned end = 0;
    const unsigned initialLength = frame[15];
    Character(Address(frame) + 0x33u) = 9;
    if (initialLength != 0) {
        do {
            const unsigned char c = Character(Address(text) + end);
            if (c == 9 || c == 13) {
                const unsigned char saved = Character(Address(text) + end);
                Character(Address(frame) + 0x33u) = saved;
                Character(Address(text) + end) = 0;
                break;
            }
            ++end;
        } while (end < frame[15]);
    }
    frame[10] = 0xffffffffu;
    const unsigned words[5] = {reinterpret_cast<unsigned>(SubtitleRight()), NFS_AT(rdata_008C2734, 8),
        NFS_AT(rdata_008C2734), NFS_AT(rdata_008C272C), NFS_AT(rdata_008C2724)};
    for (unsigned i = 0; i < 5; ++i) frame[5 + i] = words[i];
    for (unsigned i = 0; i < 5; ++i) frame[i] = i;
    frame[11] = 0;
    frame[-2] = savedEdi;
    unsigned answer;
    for (;;) {
        const unsigned index = frame[11];
        const unsigned word = Cell(Address(frame) + 0x14u + index * 4u);
        const int comparison = CompareFolded(reinterpret_cast<const char*>(word), text);
        if (comparison == 0) {
            const unsigned matched = frame[11];
            answer = Cell(Address(frame) + matched * 4u);
            break;
        }
        const unsigned indexAfterCall = frame[11];
        frame[11] = indexAfterCall + 1u;
        if (frame[11] >= 5u) {
            answer = frame[10];
            break;
        }
    }
    // POP EDI captures this cell before the terminator restoration store.
    const unsigned length = frame[15];
    const unsigned heldEdi = frame[-2];
    if (end != length) {
        const unsigned char saved = Character(Address(frame) + 0x33u);
        Character(Address(text) + end) = saved;
    }
    return ReturnWithRegister(answer, heldEdi);
}

// Frame starts at EBP-8: actual strtol end pointer, saved byte at+7,
// saved EBP,return,value argument. Cursor/remaining holders are borrowed.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long SubtitleFieldParser::NumberIncoming(char** cursor,
    unsigned* remaining, volatile unsigned* frame, unsigned savedEdi) {
    frame[-1] = savedEdi;
    unsigned index = 0;
    const unsigned initialRemaining = Cell(Address(remaining));
    Character(Address(frame) + 7u) = 9;
    if (initialRemaining != 0) {
        const unsigned text = Cell(Address(cursor));
        do {
            const unsigned char c = Character(text + index);
            if (c == 9 || c == 10) {
                const unsigned char saved = Character(text + index);
                Character(Address(frame) + 7u) = saved;
                Character(text + index) = 0;
                break;
            }
            ++index;
        } while (index < Cell(Address(remaining)));
    }
    const unsigned text = Cell(Address(cursor));
    unsigned number = str::numbers::IntegerParser::Parse(
        reinterpret_cast<const char*>(text), reinterpret_cast<const char**>(Address(frame)), 10, 0);
    asm volatile("" : "+r"(number) : : "memory");
    const unsigned current = Cell(Address(cursor));
    const unsigned endForCount = frame[0];
    const unsigned count = Cell(Address(remaining));
    Cell(Address(remaining)) = count + current - endForCount;
    if (index != Cell(Address(remaining))) {
        const unsigned restore = Cell(Address(cursor));
        const unsigned char saved = Character(Address(frame) + 7u);
        Character(restore + index) = saved;
    }
    const unsigned end = frame[0];
    const unsigned currentForCompare = Cell(Address(cursor));
    // Native POP EDI occurs before a successful value store can alias it.
    const unsigned heldEdi = frame[-1];
    if (end == currentForCompare) return ReturnWithRegister(number & 0xffffff00u, heldEdi);
    const unsigned value = frame[4];
    Cell(value) = number;
    return ReturnWithRegister((number & 0xffffff00u) | 1u, heldEdi);
}

__attribute__((naked, noipa)) NFS_TAKES_EDI_CDECL
int SubtitleFieldParser::CompareEntry(const char*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ecx\n\tpush %%ecx\n\t"
        "lea -8(%%ebp),%%eax\n\tsub $32,%%esp\n\tpush %%esi\n\tpush %%ebx\n\tpush %%eax\n\tpush %%edi\n\t"
        "call %P[body]\n\tmov %%edx,%%esi\n\tmov -12(%%ebp),%%ebx\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&CompareIncoming) : "memory");
}
__attribute__((naked, noipa)) NFS_TAKES_EBX_CDECL
int SubtitleFieldParser::JustificationEntry(unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsub $52,%%esp\n\t"
        "lea -52(%%ebp),%%eax\n\tsub $32,%%esp\n\tpush %%edi\n\tpush %%esi\n\tpush %%eax\n\tpush %%ebx\n\t"
        "call %P[body]\n\tmov %%edx,%%edi\n\tmov -56(%%ebp),%%esi\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&JustificationIncoming) : "memory");
}
__attribute__((naked, noipa)) NFS_TAKES_EBX_ESI_CDECL
unsigned SubtitleFieldParser::NumberEntry(int*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ecx\n\tpush %%ecx\n\t"
        "lea -8(%%ebp),%%eax\n\tsub $32,%%esp\n\tpush %%edi\n\tpush %%eax\n\tpush %%esi\n\tpush %%ebx\n\t"
        "call %P[body]\n\tmov %%edx,%%edi\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&NumberIncoming) : "memory");
}

// Ordinary owner calls construct the exact one-word native packets; these
// adapters preserve their own caller's register values and carry full EAX.
__attribute__((naked, noipa))
int SubtitleFieldParser::CompareFolded(const char*, const char*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%edi\n\t.cfi_offset 7,-12\n\t"
        "mov 8(%%ebp),%%edi\n\tpush 12(%%ebp)\n\tcall %P[body]\n\tadd $4,%%esp\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&CompareEntry) : "memory");
}
__attribute__((naked, noipa))
int SubtitleFieldParser::ParseJustification(char*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ebx\n\t.cfi_offset 3,-12\n\t"
        "mov 8(%%ebp),%%ebx\n\tpush 12(%%ebp)\n\tcall %P[body]\n\tadd $4,%%esp\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tleave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&JustificationEntry) : "memory");
}
__attribute__((naked, noipa))
unsigned SubtitleFieldParser::ParseNumber(char**, unsigned*, int*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%ebx\n\t.cfi_offset 3,-12\n\t"
        "push %%esi\n\t.cfi_offset 6,-16\n\tmov 8(%%ebp),%%ebx\n\tmov 12(%%ebp),%%esi\n\t"
        "push 16(%%ebp)\n\tcall %P[body]\n\tadd $4,%%esp\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\tpop %%ebx\n\t.cfi_restore 3\n\t"
        "leave\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [body] "i"(&NumberEntry) : "memory");
}
} // namespace nfs::video

NFS_BIND_CODE(0x007f85de, nfs::video::SubtitleFieldParser::CompareEntry);
NFS_DIAGNOSTIC_CODE(0x007f85de, nfs::video::SubtitleFieldParser::CompareEntry);
NFS_BIND_CODE(0x007f8639, nfs::video::SubtitleFieldParser::JustificationEntry);
NFS_DIAGNOSTIC_CODE(0x007f8639, nfs::video::SubtitleFieldParser::JustificationEntry);
NFS_BIND_CODE(0x007f86e9, nfs::video::SubtitleFieldParser::NumberEntry);
NFS_DIAGNOSTIC_CODE(0x007f86e9, nfs::video::SubtitleFieldParser::NumberEntry);
