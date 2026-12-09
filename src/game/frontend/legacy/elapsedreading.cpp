#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/counter_calibration.h"
#include "game/runtime/integer_shifts.h"
#include "platform/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"



// 0x00462430 -- how long ago a reading of the free-running timer was taken,
// answered on the coprocessor stack.
//
// The pair it belongs to is 0x0045CE40, which takes the reading, and this,
// which measures back to it. Thirteen bodies call it, from the heap walker
// through the printf family to the front end, and all of them hold the reading
// as a plain word.
//
// The reading itself is the performance counter shifted right by the amount at
// 0x0090E63C and truncated to a word. Both the shift and the scale at
// 0x0090DD40 are set by 0x0045CDD0, which calibrates them so that a word of
// the shifted counter spans the number of milliseconds it is handed: 60000
// here, and it is asked to do that whenever the scale is still zero. That is
// what the first branch is -- the calibration is done, and 0.0 is answered for
// this one call because there is no earlier reading on the same scale to
// measure against.
//
// The zero it answers with is the constant at 0x00890968, and the guard is a
// comparison against the same constant: `fld [0x890968]; fld [0x90DD40];
// fucompp; test ah,0x44; jp`. Mask 0x44 takes C3 and C2, and on that pair only
// "equal" stands alone -- greater and less both leave the two bits clear, and
// unordered sets both -- so `jp` is taken for everything except equality, and
// the fall-through is "the scale is exactly zero". A NaN scale would take the
// measuring branch, which is what `scale == 0.0f` does in C++ as well.
//
// The difference is taken as a signed word and widened with `fild`, and the
// wrap is put back by adding 2^32 when it came out negative -- that is the
// unsigned distance between two readings, written the way MSVC writes an
// unsigned-to-double conversion. The multiply by the scale is the last
// instruction before `ret`, so the answer is left on the stack at the full
// width of the register; the return type is `long double` for that reason and
// not because anything about the value is wide.

namespace nfs::frontend {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The IAT slot the original calls through at 0x00462437 -- KERNEL32's
// QueryPerformanceCounter. Reached through the slot rather than through an
// import of our own, so that the call goes wherever the game's own table
// points.
using QueryCounterFn = int NFS_STDCALL(void*);

// 0x007C66A0 -- the compiler's signed 64-bit right shift, edx:eax by cl, with
// the answer's low word left in eax. MSVC hands it its operands in registers
// and cleans nothing, which is regparm(3) as GCC spells it.
using ShiftRightFn = decltype(::nfs::runtime::ShiftRightSigned64);

}  // namespace

// 0x00462430, 109 bytes, cdecl: the `ret` is bare and the only frame slot the
// body reads is [esp+0xC], the first argument.
long double SecondsSinceReading(unsigned reading) {
    // The counter lands in the two words of the frame the original reserves
    // with `sub esp,0x8`, and both halves are read back out of it.
    unsigned counter[2];
    ((&::nfs::platform::QueryPerformanceCounter))(counter);
    // The original reserves these words without stores before the import.
    // Raw asm reads retain that behavior even for an unwritten API result.
    unsigned rawLow;
    unsigned rawHigh;
    asm volatile("movl %[low], %[rawLow]\n\t"
                 "movl %[high], %[rawHigh]"
                 : [rawLow] "=&r"(rawLow), [rawHigh] "=&r"(rawHigh)
                 : [low] "m"(counter[0]), [high] "m"(counter[1])
                 : "memory");
    const long long shifted =
        ::nfs::runtime::ShiftRightSigned64(
            rawLow, __builtin_bit_cast(int, rawHigh), ::nfs::time::TickerShift());
    unsigned replyEax = static_cast<unsigned>(shifted);
    unsigned replyEdx = static_cast<unsigned>(static_cast<unsigned long long>(shifted) >> 32);
    unsigned replyEcx;
    unsigned measure;
    // Load zero before scale, then retain only the integer tick word. FUCOMPP
    // drains both values; AH mask 0x44 measures unless scale equals zero.
    asm volatile("flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "flds " NFS_TICKER_SCALE_ASM "\n\t"
                 "movl %%eax, %%ecx\n\t"
                 "fucompp\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "setp %b[measure]\n\t"
                 "movzbl %b[measure], %[measure]"
                 : "+a"(replyEax), "+d"(replyEdx), "=&c"(replyEcx),
                   [measure] "=&q"(measure)
                 :
                 : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                   "st(4)", "st(5)", "st(6)", "st(7)");
    long double elapsed;
    if (measure == 0) {
        // The original pushes the raw 60000.0f word. Its callee drains its
        // own x87 work; load the zero reply before removing that stack word.
        asm volatile("pushl $0x476a6000\n\t"
                     "call " NFS_ASM_CODE(4574672) "\n\t"
                     "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                     "leal 4(%%esp), %%esp"
                     : "+a"(replyEax), "+d"(replyEdx), "+c"(replyEcx),
                       "=t"(elapsed)
                     :
                     : "cc", "memory", "st(1)", "st(2)", "st(3)",
                       "st(4)", "st(5)", "st(6)", "st(7)");
    } else {
        // Wrapped SUB/TEST, signed FILD and optional 2^32 correction.
        // FMUL reads scale again from memory after the conversion, rather
        // than reusing the value previously consumed by FUCOMPP.
        asm volatile("movl %[argument], %%eax\n\t"
                     "subl %%eax, %%ecx\n\t"
                     "testl %%ecx, %%ecx\n\t"
                     "movl %%ecx, %[scratch]\n\t"
                     "fildl %[scratch]\n\t"
                     "jge 1f\n\t"
                     "fadds " NFS_ASM_AT(sharedUnsigned32WrapFloat, +0x0, 0x00891214) "\n\t"
                     "1: fmuls " NFS_TICKER_SCALE_ASM
                     : "+a"(replyEax), "+d"(replyEdx), "+c"(replyEcx),
                       [scratch] "=m"(counter[0]), "=t"(elapsed)
                     : [argument] "m"(reading)
                     : "cc", "memory", "st(1)", "st(2)", "st(3)",
                       "st(4)", "st(5)", "st(6)", "st(7)");
    }
    // Return the full x87 register, retaining the original integer replies:
    // on the measuring path EAX is reading, ECX is the wrapped difference,
    // and EDX is the counter's shifted high word.
    asm volatile("" : "+a"(replyEax), "+d"(replyEdx), "+c"(replyEcx)
                 : : "memory");
    return elapsed;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00462430, nfs::frontend::SecondsSinceReading);
NFS_DIAGNOSTIC_CODE(0x00462430, nfs::frontend::SecondsSinceReading);
