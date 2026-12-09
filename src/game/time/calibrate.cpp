#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/time/counter_calibration.h"
#include "game/time/clock.h"
#include "platform/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Calibration of the performance counter the game reads through Timer_Read
// (0x0045CE40).
//
// Timer_Read asks KERNEL32!QueryPerformanceCounter through the game's import
// slot 0x0089017C, shifts the 64-bit answer right by the count at 0x0090E63C
// (`_allshr` at 0x007C66A0 takes that count in cl) and hands the low word
// to its caller. The milliseconds of one shifted tick live at 0x0090DD40.
//
// This body compares 2^31 tick widths with the requested span, doubling
// both the probe and the wide scale while the probe is ordered below it.

namespace nfs::time {

constinit CounterCalibration counterCalibration{};

// 0x0045CDD0. cdecl, bare `ret`, one float argument, formal void reply.
// EAX retains the import reply upper word and the last FNSTSW AX; ECX
// returns the shift count, and EDX is left as returned by the import.
//
// The width matters twice. `fdivr DWORD PTR ds:0x894200` at 0x0045CDE8 leaves
// the quotient on the register stack at the full width of the coprocessor, and
// the `fst` at 0x0045CDEE that publishes it to 0x0090DD40 does not pop it: the
// doubling below runs on the wide value, not on the rounded one. The scale
// stays on the coprocessor stack, and the store is the only narrowing.
//
// The two constants are `.rdata` and exact in both widths -- 1000.0 at
// 0x00894200 and 2^31 at 0x008941FC -- so naming them costs no bits.
//
// The comparison is `fcom; fnstsw; test ah,0x5` twice, with `jp` before the
// loop (0x0045CE05) and `jnp` inside it (0x0045CE1B). Mask 0x5 takes C0 and
// C2, and parity puts "greater", "equal" and "unordered" on one branch: `jp`
// leaves the loop on that triple and `jnp` stays in it on "less". Both are the
// plain `probe < span`, which in C++ is false on a NaN span as well.
void bInitTicker(float span) {
    // The counter service fills a private, initially unwritten QWORD. Keep its exact
    // FILD64/FDIVR/FST sequence, memory comparison and doubling order in one
    // block: C++ comparisons would load span and alter the x87 stack/status.
    long long frequency;
    unsigned replyEax;
    unsigned replyEdx;
    unsigned replyEcx;
    asm volatile("leal %[frequency], %%eax\n\t"
                 "pushl %%eax\n\t"
                 "call *%[frequencyQuery]\n\t"
                 "addl $4, %%esp\n\t"
                 "fildq %[frequency]\n\t"
                 "xorl %%ecx, %%ecx\n\t"
                 "movl %%ecx, " NFS_TICKER_SHIFT_ASM "\n\t"
                 "fdivrs " NFS_ASM_AT(sharedMillisecondsPerSecond, +0x0, 0x00894200) "\n\t"
                 "fsts " NFS_TICKER_SCALE_ASM "\n\t"
                 "flds " NFS_ASM_AT(rdata_008941FC, +0x0, 0x008941fc) "\n\t"
                 "fmul %%st(1), %%st\n\t"
                 "fcoms %[span]\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x05, %%ah\n\t"
                 "jp 2f\n\t"
                 "1: fld %%st(0)\n\t"
                 "incl %%ecx\n\t"
                 "faddp %%st, %%st(1)\n\t"
                 "fxch %%st(1)\n\t"
                 "fadd %%st, %%st\n\t"
                 "fxch %%st(1)\n\t"
                 "fcoms %[span]\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x05, %%ah\n\t"
                 "jnp 1b\n\t"
                 "fstp %%st(0)\n\t"
                 "movl %%ecx, " NFS_TICKER_SHIFT_ASM "\n\t"
                 "fstps " NFS_TICKER_SCALE_ASM "\n\t"
                 "jmp 3f\n\t"
                 "2: fstp %%st(0)\n\t"
                 "fstp %%st(0)\n\t"
                 "3:"
                 : "=&a"(replyEax), "=&d"(replyEdx), "=&c"(replyEcx),
                   [frequency] "=m"(frequency)
                 : [span] "m"(span),
                   [frequencyQuery] "r"(&::nfs::platform::QueryPerformanceFrequency)
                 : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
                   "st(4)", "st(5)", "st(6)", "st(7)");
}

unsigned __attribute__((naked, noipa)) InitializeDefaultTicker() {
    // Keep the native one-word calibration packet and POP-ECX reply while
    // supplying the existing GCC calibration body with its aligned entry.
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16, %%esp\n\tsubl $12, %%esp\n\t"
        "pushl $0x476a6000\n\tcall %P[calibrate]\n\tpopl %%ecx\n\t"
        "leave\n\t.cfi_def_cfa %%esp, 4\n\t.cfi_restore %%ebp\n\tret\n\t"
        :: [calibrate] "i"(&bInitTicker) : "memory");
}

}  // namespace nfs::time

NFS_BIND_CODE(0x0045cdd0, nfs::time::bInitTicker);
NFS_DIAGNOSTIC_CODE(0x0045cdd0, nfs::time::bInitTicker);

NFS_BIND_CODE(0x00462420, nfs::time::InitializeDefaultTicker);
NFS_DIAGNOSTIC_CODE(0x00462420, nfs::time::InitializeDefaultTicker);
