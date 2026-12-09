#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/navigation/arc_path_integration.h"

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using Float = float __attribute__((may_alias));
volatile Float& FloatingWord(volatile unsigned& word) {
    return *reinterpret_cast<volatile Float*>(&word);
}
const volatile float& MinimumStep() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat0p1));
}
const volatile float& HeadingScale() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}

// Native FCOM keeps the selected wide step; unordered chooses the minimum.
bool AboveMinimum(long double value) {
    unsigned short status;
    asm volatile("fcoms %[minimum]\n\tfnstsw %%ax"
        : "=&a"(status) : "t"(value), [minimum] "m"(MinimumStep()) : "cc", "memory");
    return (status & 0x4100u) == 0;
}
long double SelectStep(const volatile Float& length) {
    const long double scaled = static_cast<long double>(length) * MinimumStep();
    return AboveMinimum(scaled) ? scaled : static_cast<long double>(MinimumStep());
}
// TEST AH,5 / odd parity is ordered strictly less, not <=.
bool BeforeEnd(long double progress, const volatile Float& length) {
    unsigned short status;
    asm volatile("fcomps %[length]\n\tfnstsw %%ax"
        : "=&a"(status) : "t"(progress), [length] "m"(length) : "st", "cc", "memory");
    return (status & 0x0500u) == 0x0100u;
}
long double Sine(long double angle) {
    long double result;
    asm volatile("fsin" : "=t"(result) : "0"(angle) : "memory");
    return result;
}
long double Cosine(long double angle) {
    long double result;
    asm volatile("fcos" : "=t"(result) : "0"(angle) : "memory");
    return result;
}
void CopyStart(const ArcPathVector* start, ArcPathVector* result) {
    const auto* const from = reinterpret_cast<const volatile Word*>(start);
    auto* const to = reinterpret_cast<volatile Word*>(result);
    // Forward interleaved copies preserve overlapping start/output views.
    for (unsigned component = 0; component < 3; ++component) {
        const unsigned value = from[component];
        to[component] = value;
    }
}
long double ProjectDirections(const volatile ArcPathVector* first,
                              const volatile ArcPathVector* second) {
    long double weight = static_cast<long double>(first->z) * second->z;
    weight += static_cast<long double>(first->y) * second->y;
    weight += static_cast<long double>(first->x) * second->x;
    return weight;
}
}  // namespace

struct ArcPathIntegration::Arguments {
    volatile unsigned length;
    volatile unsigned startOrWeight;
    volatile unsigned firstDirection;
    volatile unsigned heading;
    volatile unsigned secondDirection;
    volatile unsigned turnRate;
    volatile unsigned result;
};
struct ArcPathIntegration::Walk {
    ArcPathVector* result;
    const volatile ArcPathVector* secondDirection;
    long double step;
    long double heading;
    long double progress;
    long double headingStep;
};

void ArcPathIntegration::AdvanceSample(volatile Arguments& arguments, Walk& walk) {
    const long double angle = walk.heading * HeadingScale();
    volatile ArcPathVector* const result = walk.result;
    const long double sine = Sine(angle);
    const long double alongX = sine * FloatingWord(arguments.startOrWeight) * walk.step;
    result->x = static_cast<float>(alongX + result->x);
    // The X publication can alias the actual weight word or the output vector.
    const long double cosine = Cosine(angle);
    const long double alongZ = cosine * FloatingWord(arguments.startOrWeight) * walk.step;
    result->z = static_cast<float>(alongZ + result->z);
    // The direction's Y coordinate is read after both horizontal stores.
    const long double alongY = walk.step * walk.secondDirection->y;
    result->y = static_cast<float>(alongY + result->y);
}

void ArcPathIntegration::IntegrateIncoming(volatile Arguments* arguments) {
    static_assert(sizeof(Arguments) == 28);
    static_assert(offsetof(Arguments, startOrWeight) == 4);
    static_assert(offsetof(Arguments, result) == 24);
    volatile Arguments& incoming = *arguments;
    const long double step = SelectStep(FloatingWord(incoming.length));
    const auto* const start = reinterpret_cast<const ArcPathVector*>(incoming.startOrWeight);
    auto* const result = reinterpret_cast<ArcPathVector*>(incoming.result);
    CopyStart(start, result);
    const auto* const first = reinterpret_cast<const volatile ArcPathVector*>(incoming.firstDirection);
    const auto* const second = reinterpret_cast<const volatile ArcPathVector*>(incoming.secondDirection);
    // The original publishes this DWORD over its actual second argument.
    FloatingWord(incoming.startOrWeight) = static_cast<float>(ProjectDirections(first, second));
    const long double heading = FloatingWord(incoming.heading);
    if (!BeforeEnd(step, FloatingWord(incoming.length))) return;
    const long double headingStep = step * FloatingWord(incoming.turnRate);
    Walk walk{result, second, step, heading, step, headingStep};
    do {
        walk.heading += walk.headingStep;
        AdvanceSample(incoming, walk);
        walk.progress += walk.step;
    } while (BeforeEnd(walk.progress, FloatingWord(incoming.length)));
}

__attribute__((naked, noipa))
void ArcPathIntegration::Integrate(float, const ArcPathVector*, const ArcPathVector*,
                                  float, const ArcPathVector*, float, ArcPathVector*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[run]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [run] "i"(&ArcPathIntegration::IntegrateIncoming) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0040b1b0, nfs::ai::ArcPathIntegration::Integrate);
NFS_DIAGNOSTIC_CODE(0x0040b1b0, nfs::ai::ArcPathIntegration::Integrate);
