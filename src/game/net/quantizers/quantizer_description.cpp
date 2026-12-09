#include "game/net/quantizers/quantizer_descriptor.h"
#include "game/math/scalar/integer_conversion_x87.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"

namespace nfs::net {
namespace {
unsigned FloatWord(float value) {
    unsigned word;
    __builtin_memcpy(&word, &value, 4);
    return word;
}
// Volatile numerical stages also order the x87 work against public stores.
// All register operands are extended; no extra float/double rounding is added.
inline __attribute__((always_inline))
long double FloatValue(volatile unsigned* cell) {
    long double value;
    asm volatile("flds %[cell]" : "=t" (value) : [cell] "m" (*cell) : "memory");
    return value;
}
inline __attribute__((always_inline)) long double DoubleWide(long double value) {
    long double result;
    asm volatile("fadd %%st(0), %%st(0)" : "=t" (result) : "0" (value) : "memory");
    return result;
}
inline __attribute__((always_inline))
long double SubtractFloat(long double high, volatile unsigned* low) {
    long double span;
    asm volatile("fsubs %[low]" : "=t" (span)
        : "0" (high), [low] "m" (*low) : "memory");
    return span;
}
inline __attribute__((always_inline))
long double CountValue(long double span, long double doubled) {
    long double value;
    const double half = 0.5;
    // Intel register operands avoid the historical GAS pop-divide polarity.
    asm volatile(".intel_syntax noprefix\n\tfdiv st(0), st(1)\n\t"
        ".att_syntax prefix\n\tfaddl %[half]\n\tfstp %%st(1)"
        : "=t" (value) : "0" (span), "u" (doubled), [half] "m" (half)
        : "st(1)", "memory");
    return value;
}
inline __attribute__((always_inline))
long double DivideFloat(volatile unsigned* span, long double divisor) {
    long double unit;
    asm volatile("fdivrs %[span]" : "=t" (unit)
        : "0" (divisor), [span] "m" (*span) : "memory");
    return unit;
}
inline __attribute__((always_inline))
long double DivideSpan(long double span, long double divisor) {
    long double unit;
    asm volatile(".intel_syntax noprefix\n\tfdivp st(1), st(0)\n\t.att_syntax prefix"
        : "=t" (unit) : "0" (divisor), "u" (span) : "st(1)", "memory");
    return unit;
}
inline __attribute__((always_inline)) long double HalfWide(long double unit) {
    long double halfUnit;
    const float half = 0.5f;
    asm volatile("fmuls %[half]" : "=t" (halfUnit)
        : "0" (unit), [half] "m" (half) : "memory");
    return halfUnit;
}
// FST m32 rounds this store, while the caller retains the wide x87 value.
void StoreFloat(volatile unsigned* cell, long double value) {
    asm volatile("fldt %1\n\tfstps %0" : "=m" (*cell) : "m" (value)
        : "st", "memory");
}
long double UnsignedDivisor(volatile unsigned* cell, unsigned mask) {
    long double value;
    const float two32 = 4294967296.0f;
    // FILD reads the actual scratch cell, while the sign test uses the held
    // mask. Keep the native conditional FADD under the caller's x87 control.
    asm volatile("fildl %[cell]\n\ttestl %[mask], %[mask]\n\tjns 1f\n\t"
        "fadds %[two32]\n\t1:\n\tfstpt %[value]"
        : [value] "=m" (value)
        : [cell] "m" (*cell), [mask] "r" (mask), [two32] "m" (two32)
        : "cc", "memory", "st");
    return value;
}
unsigned TruncateCount(long double value) {
    unsigned low;
    // Accepted _ftol boundary: consume wide ST0, retain its full low DWORD.
    // The binding is 0x007C4B80, not a C++ out-of-range float-to-int cast.
    asm volatile("fldt %[value]\n\tcall " NFS_ASM_TRUNCATE_X87
        : "=a" (low) : [value] "m" (value)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return low;
}
}

unsigned QuantizerDescriptor14C::DescribeByStep(const char* name, float low,
    float high, float step) {
    volatile unsigned incoming[4] = {reinterpret_cast<unsigned>(name),
        FloatWord(low), FloatWord(high), FloatWord(step)};
    return DescribeByStepBorrowed(incoming);
}
unsigned QuantizerDescriptor14C::DescribeByBits(const char* name, float low,
    float high, unsigned bits) {
    volatile unsigned incoming[4] = {reinterpret_cast<unsigned>(name),
        FloatWord(low), FloatWord(high), bits};
    return DescribeByBitsBorrowed(incoming);
}

unsigned QuantizerDescriptor14C::DescribeByStepBorrowed(
    volatile unsigned* incoming) {
    auto* const fields = static_cast<volatile QuantizerDescriptor14C*>(this);
    const char* const name = reinterpret_cast<const char*>(incoming[0]);
    str::Copy(reinterpret_cast<char*>(this), name);

    // Copy completes before every numeric argument read. The raw-word reads
    // precede the first field publication; arithmetic reloads remain late.
    const long double step = FloatValue(incoming + 3);
    const unsigned stepWord = incoming[3];
    const long double doubled = DoubleWide(step);
    const unsigned lowWord = incoming[1];
    const unsigned highWord = incoming[2];
    StoreFloat(&fields->field_13c, doubled);
    const long double high = FloatValue(incoming + 2);
    fields->field_130 = lowWord;
    const long double span = SubtractFloat(high, incoming + 1);
    fields->field_134 = highWord;
    fields->field_138 = stepWord;
    StoreFloat(incoming + 3, span);  // Native FST original argument S10.
    const unsigned count = TruncateCount(CountValue(span, doubled)) + 1u;

    unsigned bits = 0;
    unsigned reach = 0;
    fields->field_12c = 0;
    if (count != 0) {
        do {
            ++bits;
            reach = 1u << (bits & 31u);
        } while (reach < count);
        fields->field_12c = bits;
    }
    const unsigned mask = reach - 1u;
    incoming[2] = mask;  // Native scratch is original high argument SC.
    const long double divisor = UnsignedDivisor(incoming + 2, mask);
    const long double unit = DivideFloat(incoming + 3, divisor);
    fields->field_140 = 0x7f7fffffu;
    fields->field_144 = 0xff7fffffu;
    fields->field_148 = 1;
    StoreFloat(&fields->field_13c, unit);
    StoreFloat(&fields->field_138, HalfWide(unit));
    return count;
}

unsigned QuantizerDescriptor14C::DescribeByBitsBorrowed(
    volatile unsigned* incoming) {
    auto* const fields = static_cast<volatile QuantizerDescriptor14C*>(this);
    const char* const name = reinterpret_cast<const char*>(incoming[0]);
    str::Copy(reinterpret_cast<char*>(this), name);

    const long double high = FloatValue(incoming + 2);
    const unsigned lowWord = incoming[1];
    const long double span = SubtractFloat(high, incoming + 1);
    const unsigned highWord = incoming[2];
    fields->field_130 = lowWord;
    const unsigned bits = incoming[3];
    const unsigned reach = 1u << (bits & 31u);
    fields->field_134 = highWord;
    fields->field_12c = bits;
    const unsigned mask = reach - 1u;
    incoming[2] = mask;
    const long double divisor = UnsignedDivisor(incoming + 2, mask);
    const long double unit = DivideSpan(span, divisor);
    fields->field_140 = 0x7f7fffffu;
    fields->field_144 = 0xff7fffffu;
    fields->field_148 = 1;
    StoreFloat(&fields->field_13c, unit);
    StoreFloat(&fields->field_138, HalfWide(unit));
    return mask;
}

extern "C" unsigned __attribute__((force_align_arg_pointer, noipa))
QuantizerDescribeStepBody(QuantizerDescriptor14C* self,
    volatile unsigned* incoming) {
    return self->DescribeByStepBorrowed(incoming);
}
extern "C" unsigned __attribute__((force_align_arg_pointer, noipa))
QuantizerDescribeBitsBody(QuantizerDescriptor14C* self,
    volatile unsigned* incoming) {
    return self->DescribeByBitsBorrowed(incoming);
}

unsigned QuantizerDescriptor14C::DescribeByStepNative(QuantizerDescriptor14C*,
    const char*, float, float, float) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tleal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $16"
        :: [body] "i" (&QuantizerDescribeStepBody) : "memory", "cc");
}
unsigned QuantizerDescriptor14C::DescribeByBitsNative(QuantizerDescriptor14C*,
    const char*, float, float, unsigned) {
    asm volatile(
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%esi, -8\n\t"
        "movl %%ecx, %%esi\n\tleal 8(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %%esi\n\tret $16"
        :: [body] "i" (&QuantizerDescribeBitsBody) : "memory", "cc");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0078a5b0, nfs::net::QuantizerDescriptor14C::DescribeByStepNative);
NFS_DIAGNOSTIC_CODE(0x0078a5b0, nfs::net::QuantizerDescriptor14C::DescribeByStepNative);
NFS_BIND_CODE(0x0078a670, nfs::net::QuantizerDescriptor14C::DescribeByBitsNative);
NFS_DIAGNOSTIC_CODE(0x0078a670, nfs::net::QuantizerDescriptor14C::DescribeByBitsNative);
