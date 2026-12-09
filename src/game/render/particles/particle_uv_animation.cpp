#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/particles/particle.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::render {
namespace {

// Offsets are relative to the native saved EDI cell, original ESP - 28.
// Outputs may alias these cells, so every subsequent read remains volatile.
struct __attribute__((may_alias)) UvFrame {
    unsigned saved_edi, saved_esi, saved_ebp, saved_ebx;
    union { int last_high; int quotient; } work;
    union { int first_high; float first_low; } first;
    int remainder;
    unsigned return_address;
    union { int columns; float step; } argument;
    int cell;
    unsigned* first_output;
    unsigned* last_output;
};
static_assert(offsetof(UvFrame, work) == 0x10);
static_assert(offsetof(UvFrame, first) == 0x14);
static_assert(offsetof(UvFrame, remainder) == 0x18);
static_assert(offsetof(UvFrame, argument) == 0x20);
static_assert(offsetof(UvFrame, cell) == 0x24);

float Unit() {
    return *reinterpret_cast<volatile float*>(NFS_AT(rdata_00899DDC));
}
float Scale() {
    return *reinterpret_cast<volatile float*>(NFS_AT(sharedFloat65535));
}

// A stage must finish before a later native cell can be published or reread.
// TBYTE spills preserve its width; only StoreFloat introduces native FST32.
inline long double Complete(long double value) {
    asm volatile("" : "+t"(value) : : "memory");
    return value;
}
inline void StoreFloat(volatile float& cell, long double value) {
    asm volatile("fstps %0" : "=m"(cell) : "t"(value) : "st", "memory");
}
inline int Increment(int value) {
    return static_cast<int>(static_cast<unsigned>(value) + 1u);
}
unsigned Convert(long double value) {
    return static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(value));
}

}  // namespace

// 0x004FEBC0. The count, source words, native local cells and saved registers
// can overlap the destinations. Keep their real stack homes across the C++
// operation; an ordinary by-value wrapper would hide the late S+4 reads.
unsigned __attribute__((naked, noipa)) ParticlePrefix::SelectUvCell(
    int, int, unsigned*, unsigned*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\t"
        "subl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset 12\n\t"
        "testl %%ecx, %%ecx\n\t"
        "jnz 1f\n\t"
        ".cfi_remember_state\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        ".cfi_restore_state\n\t"
        "1: pushl %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -20\n\t"
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -24\n\t"
        "pushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -28\n\t"
        "movl 36(%%esp), %%esi\n\t"
        "movzwl 2(%%esi), %%eax\n\t"
        "movl (%%esi), %%edx\n\t"
        "movl %%eax, 16(%%esp)\n\t"
        "andl $65535, %%edx\n\t"
        "fildl 16(%%esp)\n\t"
        "movl %%edx, 20(%%esp)\n\t"
        "pushl %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -32\n\t"
        "fmuls %[unit]\n\t"
        "fildl 24(%%esp)\n\t"
        "movl 44(%%esp), %%edi\n\t"
        "subl $96, %%esp\n\t"
        ".cfi_adjust_cfa_offset 96\n\t"
        "fstpt 64(%%esp)\n\t"
        "fstpt 76(%%esp)\n\t"
        "leal 96(%%esp), %%edx\n\t"
        "leal 64(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 80(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %c[operation]\n\t"
        "addl $24, %%esp\n\t.cfi_adjust_cfa_offset -24\n\t"
        "addl $96, %%esp\n\t.cfi_adjust_cfa_offset -96\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        :
        : [unit] "m"(*reinterpret_cast<volatile float*>(NFS_AT(rdata_00899DDC))),
          [operation] "i"(&ParticlePrefix::SelectUvCellHeld)
        : "memory");
}

unsigned __attribute__((noipa, force_align_arg_pointer))
ParticlePrefix::SelectUvCellHeld(void* nativeFrame, int columns,
    unsigned* first, unsigned* last, const long double* firstHigh,
    const long double* firstLow) {
    auto& frame = *static_cast<volatile UvFrame*>(nativeFrame);
    const long double high = *firstHigh;
    frame.work.last_high = *reinterpret_cast<volatile unsigned short*>(
        reinterpret_cast<unsigned char*>(last) + 2);
    const long double low = Complete(*firstLow * Unit());

    // IDIV faults and signed remainder are part of this operation's contract.
    int quotient, remainder;
    asm volatile("cltd\n\tidivl %[divisor]"
        : "=a"(quotient), "=&d"(remainder)
        : "0"(frame.cell), [divisor] "r"(columns)
        : "cc", "memory");
    StoreFloat(frame.first.first_low, low);

    const long double lastHigh = Complete(
        static_cast<long double>(frame.work.last_high) * Unit() - high);
    const int lateColumns = frame.argument.columns;
    const long double step = Complete(lastHigh / static_cast<long double>(lateColumns));
    frame.remainder = remainder;
    frame.work.quotient = quotient;
    StoreFloat(frame.argument.step, step);

    const long double nearColumn = static_cast<long double>(frame.remainder);
    const float nearHighStep = frame.argument.step;
    const unsigned nearHigh = Convert((nearColumn * nearHighStep + high) * Scale());
    const long double nearRow = static_cast<long double>(frame.work.quotient);
    const float nearLowStep = frame.argument.step;
    const float nearLowOrigin = frame.first.first_low;
    const unsigned nearLow = Convert((nearRow * nearLowStep + nearLowOrigin) * Scale());
    const unsigned nearWord = (nearHigh << 16) | nearLow;

    frame.remainder = Increment(remainder);
    const long double farColumn = Complete(static_cast<long double>(frame.remainder));
    *static_cast<volatile unsigned*>(first) = nearWord;
    const float farHighStep = frame.argument.step;
    const unsigned farHigh = Convert((farColumn * farHighStep + high) * Scale());

    const int lateQuotient = frame.work.quotient;
    frame.remainder = Increment(lateQuotient);
    const long double farRow = static_cast<long double>(frame.remainder);
    const float farLowStep = frame.argument.step;
    const float farLowOrigin = frame.first.first_low;
    const unsigned farLow = Convert((farRow * farLowStep + farLowOrigin) * Scale());
    *static_cast<volatile unsigned*>(last) = (farHigh << 16) | farLow;
    return farLow;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004febc0, nfs::render::ParticlePrefix::SelectUvCell);
NFS_DIAGNOSTIC_CODE(0x004febc0, nfs::render::ParticlePrefix::SelectUvCell);
