#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

namespace nfs::ai {
void NFS_THISCALL performance_limiter_update(float*, unsigned, unsigned, unsigned, unsigned);
}

namespace {

using Limiter = void NFS_THISCALL(float*, unsigned, unsigned, unsigned, unsigned);

struct Input {
    unsigned value;
    unsigned args[4];  // target, ceiling, rate, step: raw float words.
};

struct GuardedValue {
    unsigned before;
    float value;
    unsigned after;
};

struct Observation {
    unsigned value;
    unsigned short status;
    unsigned short control;
    bool guard;
    bool this_preserved;
    bool lower_preserved;
};

// Integer transport keeps signaling NaNs intact until the tested body loads
// them. Save the caller's complete x87 state, sample flags before any printing,
// and restore that state after the call. FNSAVE resets to masked CW 0x037F.
__attribute__((noinline)) Observation Invoke(Limiter* target, const Input& in, unsigned depth) {
    GuardedValue value = {0x13579bdfu, 0.0f, 0x2468ace0u};
    memcpy(&value.value, &in.value, sizeof(float));
    float* this_value = &value.value;
    const unsigned* args = in.args;
    unsigned char saved[108];
    unsigned char before[108];
    unsigned char after[108];
    // Five distinct extended values, including a denormal and signed zero.
    // Twelve-byte slots keep their ten significant bytes at fixed offsets.
    static const unsigned lower[5][3] = {
        {0x00000001u, 0x80000000u, 0x00003fffu},
        {0x00000001u, 0x00000000u, 0x00000000u},
        {0x76543210u, 0xfedcba98u, 0x0000c012u},
        {0x00000000u, 0x80000000u, 0x00003ff0u},
        {0x00000000u, 0x00000000u, 0x00008000u},
    };
    unsigned short status;
    unsigned short control;
    asm volatile(
        "fnsave %[saved]\n\t"
        "cmpl $0, %[depth]\n\t"
        "je 1f\n\t"
        "fldt %[lower0]\n\t"
        "cmpl $1, %[depth]\n\t"
        "je 1f\n\t"
        "fldt %[lower1]\n\t"
        "cmpl $2, %[depth]\n\t"
        "je 1f\n\t"
        "fldt %[lower2]\n\t"
        "cmpl $3, %[depth]\n\t"
        "je 1f\n\t"
        "fldt %[lower3]\n\t"
        "cmpl $4, %[depth]\n\t"
        "je 1f\n\t"
        "fldt %[lower4]\n\t"
        "1: fnsave %[before]\n\t"
        "frstor %[before]\n\t"
        "pushl 12(%%edx)\n\t"
        "pushl 8(%%edx)\n\t"
        "pushl 4(%%edx)\n\t"
        "pushl 0(%%edx)\n\t"
        "call *%%eax\n\t"
        "fnstsw %[status]\n\t"
        "fnstcw %[control]\n\t"
        "fnsave %[after]\n\t"
        "frstor %[saved]"
        : "+a"(target), "+c"(this_value), "+d"(args),
          [saved] "=m"(saved), [status] "=m"(status),
          [control] "=m"(control), [before] "=m"(before), [after] "=m"(after)
        : [depth] "m"(depth), [lower0] "m"(lower[0]),
          [lower1] "m"(lower[1]), [lower2] "m"(lower[2]),
          [lower3] "m"(lower[3]), [lower4] "m"(lower[4])
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    Observation result;
    memcpy(&result.value, &value.value, sizeof(float));
    result.status = status;
    result.control = control;
    result.guard = value.before == 0x13579bdfu && value.after == 0x2468ace0u;
    result.this_preserved = this_value == &value.value;
    // FSAVE tags are at +8; live registers are ten-byte logical ST slots.
    result.lower_preserved = memcmp(before + 8, after + 8, 2) == 0 &&
                             memcmp(before + 28, after + 28, depth * 10) == 0;
    return result;
}

int Run(const char* name, unsigned index, const Input& in, unsigned depth = 0) {
    const Observation original =
        Invoke(nfs::OriginalAt<Limiter>(0x0040a5e0), in, depth);
    const Observation ours = Invoke(&nfs::ai::performance_limiter_update, in, depth);
    const unsigned expected_top = ((0u - depth) & 7u) << 11;
    const bool bad = original.value != ours.value ||
                     (original.status & 0x3fu) != (ours.status & 0x3fu) ||
                     (original.status & 0x3800u) != expected_top ||
                     (ours.status & 0x3800u) != expected_top ||
                     original.control != 0x037fu || ours.control != 0x037fu ||
                     !original.guard || !ours.guard ||
                     !original.this_preserved || !ours.this_preserved ||
                     !original.lower_preserved || !ours.lower_preserved;
    if (bad) {
        printf("    %s[%u]: bits %08x/%08x sticky %02x/%02x "
               "TOP %04x/%04x CW %04x/%04x guard %u/%u ECX %u/%u lower %u/%u depth %u\n",
               name, index, original.value, ours.value,
               original.status & 0x3fu, ours.status & 0x3fu,
               original.status & 0x3800u, ours.status & 0x3800u,
               original.control, ours.control, original.guard, ours.guard,
               original.this_preserved, ours.this_preserved,
               original.lower_preserved, ours.lower_preserved, depth);
    }
    return bad;
}

int LimiterCase() {
    // The first three inputs expose the adjacent 0.72f constant; the fourth
    // exposes removal of the intermediate FST when the ceiling overwrites it.
    static const Input regression[] = {
        {0x41200000u, {0x00000001u, 0x41400000u, 0x3ecccccdu, 0x3c23d70au}},
        {0x41200000u, {0x3f800000u, 0x41400000u, 0x3ecccccdu, 0x3c23d70au}},
        {0x41200000u, {0x3c23d70au, 0x41400000u, 0x3ecccccdu, 0x3c23d70au}},
        {0x42020e80u, {0xc204cbb0u, 0x410aa2e2u, 0x4026e494u, 0xbf25e5f0u}},
        {0xff800000u, {0xbf800000u, 0x7f800000u, 0, 0}},
        {0x7fc01234u, {0x3f800000u, 0x7f800000u, 0, 0}},
        {0x41200000u, {0x3f800000u, 0x41400000u, 0x7f8089abu, 0xffc089abu}},
        {0x41200000u, {0x7fc02345u, 0x41400000u, 0x7fc06789u, 0xff80abcdu}},
        {0x41200000u, {0x7fc02345u, 0x41400000u, 0x7f8089abu, 0xff80abcdu}},
        // A negative pull must retain its unordered amount before ApplyRate.
        {0xc1200000u, {0xbf800000u, 0x41400000u, 0x7fc06789u, 0xff80abcdu}},
        {0xc1200000u, {0xbf800000u, 0x41400000u, 0x7fc06789u, 0x7f8089abu}},
    };
    int bad = 0;
    unsigned index = 0;
    for (const Input& in : regression) {
        bad += Run("regression", index++, in);
    }
    static const unsigned words[] = {
        0, 0x80000000u, 1, 0x80000001u, 0x3f800000u, 0xbf800000u,
        0x3c23d70au, 0x7f800000u, 0xff800000u, 0x7fc01234u,
        0xffc05678u, 0x7f801234u, 0xff805678u,
    };
    for (unsigned field = 0; field < 5; ++field) {
        for (unsigned word : words) {
            Input in = {0x41200000u,
                        {0x40a00000u, 0x41400000u, 0x3ecccccdu, 0x3c23d70au}};
            if (field == 0) { in.value = word; }
            else { in.args[field - 1] = word; }
            bad += Run("special", index++, in);
        }
    }
    // Distinct signs and payloads distinguish FLD rate/FMUL memory step
    // from the reversed pair even when both produce a quiet NaN and IE.
    static const unsigned values[] = {0x41200000u, 0x7fc01234u, 0xff805678u};
    static const unsigned targets[] = {
        0x3f800000u, 0x7fc02345u, 0xffc03456u, 0x7f804567u};
    static const unsigned ceilings[] = {
        0x41400000u, 0xffc04567u, 0x7fc05678u, 0xff806789u};
    static const unsigned rates[] = {
        0x3ecccccdu, 0x7fc06789u, 0xffc0789au, 0x7f8089abu};
    static const unsigned steps[] = {
        0x3c23d70au, 0xffc089abu, 0x7fc09abcu, 0xff80abcdu};
    for (unsigned value : values) {
        for (unsigned target : targets) {
            for (unsigned ceiling : ceilings) {
                for (unsigned rate : rates) {
                    for (unsigned step : steps) {
                        const Input in = {value, {target, ceiling, rate, step}};
                        bad += Run("NaN cross", index++, in);
                    }
                }
            }
        }
    }
    // The former six-entry compiled prologue overflowed with three to five
    // valid lower entries. Check retained extended bits and tags, not just TOP.
    static const Input depth_regression[] = {
        {0u, {0x40a00000u, 0x41400000u, 0x3ecccccdu, 0x3c23d70au}},
        {0x7fc01234u, {0x3f800000u, 0x7f800000u, 0u, 0u}},
        {0xc1200000u, {0xbf800000u, 0x41400000u, 0x7f8089abu, 0xff80abcdu}},
    };
    for (unsigned depth = 1; depth <= 5; ++depth) {
        for (const Input& in : depth_regression) {
            bad += Run("lower stack", index++, in, depth);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0040a5e0, "PerformanceLimiter bits/sticky", LimiterCase);
