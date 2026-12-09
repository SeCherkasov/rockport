#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/control/performance_limiter.h"

#include <cstddef>
#include "core/hook.h"
#if !defined(__x86_64__)
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#endif
#include "game/math/calculation.h"
#include <bit>
#include <cmath>

namespace nfs::ai {
namespace {
template<class Real> struct LimiterKernel {
    using Float = float __attribute__((may_alias));
    static const volatile Float& FloatingWord(const volatile unsigned& word) {
        return *reinterpret_cast<const volatile Float*>(&word);
    }
    static const volatile float& Zero() {
#if defined(__x86_64__)
        static const float value = 0.0f; return value;
#else
        return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
#endif
    }
    static const volatile float& One() {
#if defined(__x86_64__)
        static const float value = 1.0f; return value;
#else
        return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
#endif
    }
    static const volatile float& NegativeOne() {
#if defined(__x86_64__)
        static const float value = -1.0f; return value;
#else
        return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatNegativeOne));
#endif
    }
    static const volatile float& PullScale() {
#if defined(__x86_64__)
        static const float value = 0.71999997f; return value;
#else
        return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_00890E0C));
#endif
    }
    static unsigned short Status(Real first, Real second) {
        return std::isunordered(first, second) ? 0x4500u : first < second ? 0x0100u : first == second ? 0x4000u : 0u;
    }
    struct TargetRelation { unsigned short sign, relative; };
    static TargetRelation ClassifyTarget(const volatile Float& target,
                                  const volatile float& value) {
        TargetRelation result;
        // Keep the second target load before the first status snapshot, then
        // compare that freshly loaded target with the current scalar.
#if defined(__x86_64__)
        const Real first = target;
        const Real second = target;
        result.sign = Status(first, Real(Zero()));
        result.relative = Status(second, Real(value));
#else
        asm volatile("flds %[target]\n\tfcomps %[zero]\n\tflds %[target]\n\t"
                     "fnstsw %%ax\n\tmovw %%ax,%%dx\n\tfcomps %[value]\n\tfnstsw %%ax"
            : "=&a"(result.relative), "=&d"(result.sign)
            : [target] "m"(target), [zero] "m"(Zero()), [value] "m"(value)
            : "cc", "memory", "st");
#endif
        return result;
    }
    // FCOM, including unordered: TEST AH,5 has odd parity only for ordered <.
    static bool OrderedLess(unsigned short status) {
        return (status & 0x0500u) == 0x0100u;
    }
    static bool OrderedGreater(unsigned short status) {
        return (status & 0x4100u) == 0;
    }
    static unsigned short CompareBound(const volatile float& bound, Real value) {
        unsigned short status;
#if defined(__x86_64__)
        status = Status(Real(bound), value);
#else
        asm volatile("flds %[bound]\n\tfcomp %%st(1)\n\tfnstsw %%ax"
            : "=&a"(status) : "t"(value), [bound] "m"(bound)
            : "cc", "memory", "st(1)");
#endif
        return status;
    }
    static Real Difference(const volatile float& value, const volatile Float& target) {
        Real result;
#if defined(__x86_64__)
        result = Real(value) - Real(target);
#else
        asm volatile("flds %[value]\n\tfsubs %[target]"
            : "=t"(result) : [value] "m"(value), [target] "m"(target) : "memory");
#endif
        return result;
    }
    static Real RateIncrement(const volatile Float& rate, const volatile Float& step) {
        Real result;
#if defined(__x86_64__)
        result = Real(rate) * Real(step);
#else
        asm volatile("flds %[rate]\n\tfmuls %[step]"
            : "=t"(result) : [rate] "m"(rate), [step] "m"(step) : "memory");
#endif
        return result;
    }
    static void PublishWide(volatile float& destination, Real value) {
        // This non-popping DWORD publication precedes the ceiling read. The
        // ceiling comparison still uses the retained wide value, not this store.
#if defined(__x86_64__)
        destination = static_cast<float>(value);
#else
        asm volatile("fsts %[destination]"
            : [destination] "=m"(destination) : "t"(value) : "memory");
#endif
    }
    static Real Negate(Real value) {
        Real result;
#if defined(__x86_64__)
        result = -value;
#else
        asm volatile("fchs" : "=t"(result) : "0"(value));
#endif
        return result;
    }
    static void Run(volatile float& value, volatile PerformanceLimitInputs& parameters) {
        const TargetRelation target = ClassifyTarget(FloatingWord(parameters.target), value);
        const bool positive = OrderedGreater(target.sign);

        // Relax an overshoot before the directional clamp. Pull is squared in
        // wide precision and scaled by the freshly read step; only the resulting
        // state publication rounds to float.
        if (positive ? OrderedLess(target.relative) : OrderedGreater(target.relative)) {
            const Real difference = Difference(value, FloatingWord(parameters.target));
            const Real scaled = static_cast<Real>(PullScale()) * difference;
            const Real squared = scaled * scaled;
            Real pull = squared * FloatingWord(parameters.step);
            if (positive) {
                if (OrderedLess(CompareBound(One(), pull))) pull = One();
                const Real correction = difference * pull;
                value = static_cast<float>(static_cast<Real>(value) - correction);
            } else {
                if (OrderedGreater(CompareBound(NegativeOne(), pull))) pull = NegativeOne();
                const Real correction = difference * pull;
                value = static_cast<float>(correction + static_cast<Real>(value));
            }
        }

        // Clamp toward the target before applying the signed rate. Reloading the
        // target here observes any preceding store through an aliased value cell.
        Real settled = value;
        const unsigned short relation = CompareBound(FloatingWord(parameters.target), settled);
        if (positive ? OrderedGreater(relation) : OrderedLess(relation)) {
            settled = FloatingWord(parameters.target);
        }
        const Real increment = RateIncrement(FloatingWord(parameters.rate),
                                                    FloatingWord(parameters.step));
        const Real advanced = positive ? settled + increment : settled - increment;
        PublishWide(value, advanced);
        const Real magnitude = positive ? advanced : Negate(advanced);

        // The intermediate store can overwrite the actual ceiling word. Both the
        // comparison and its selected reload therefore remain after publication.
        const unsigned short ceiling = CompareBound(FloatingWord(parameters.ceiling), magnitude);
        const Real limited = OrderedLess(ceiling)
            ? static_cast<Real>(FloatingWord(parameters.ceiling)) : magnitude;
        // Publish directly: a C++ float temporary adds an extra FST32/FLD32.
#if defined(__x86_64__)
        value = static_cast<float>(limited);
#else
        asm volatile("fstps %[value]" : [value] "=m"(value) : "t"(limited)
                     : "st", "memory");
#endif
    }
};
} // namespace

void PerformanceLimiter::Advance(volatile float& state, volatile PerformanceLimitInputs& inputs) {
    math::WithPrecision([&]<class Real> { LimiterKernel<Real>::Run(state, inputs); });
}
void PerformanceLimiter::UpdateBorrowed(volatile PerformanceLimiter* limiter, volatile PerformanceLimitInputs* incoming) {
    Advance(limiter->value, *incoming);
}
#if !defined(__x86_64__)
void NFS_THISCALL PerformanceLimiter::Update(PerformanceLimiter*, unsigned,
                                            unsigned, unsigned, unsigned) {
    // Both exact callers reuse ECX immediately after CALL. Keep that public
    // register and borrow the original S4..S10 words across every state store.
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
        : : [run] "i"(&PerformanceLimiter::UpdateBorrowed) : "memory");
}
#else
void PerformanceLimiter::Update(PerformanceLimiter* limiter, unsigned target, unsigned ceiling, unsigned rate, unsigned step) {
    PerformanceLimitInputs inputs{target, ceiling, rate, step};
    Advance(limiter->value, inputs);
}
#endif
}  // namespace nfs::ai
#if !defined(__x86_64__)
NFS_BIND_CODE(0x0040a5e0, nfs::ai::PerformanceLimiter::Update);
NFS_DIAGNOSTIC_CODE(0x0040a5e0, nfs::ai::PerformanceLimiter::Update);
#endif
