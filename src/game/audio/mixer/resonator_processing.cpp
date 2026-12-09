#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/mixer/resonator_stage.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Sample = float __attribute__((may_alias));
using Word = unsigned __attribute__((may_alias));
volatile Sample& SampleAt(unsigned at) { return *reinterpret_cast<volatile Sample*>(at); }
volatile Word& WordAt(unsigned at) { return *reinterpret_cast<volatile Word*>(at); }

// Process consumes its first original formal as integer scratch. Ordered
// FCOMP keeps the native quiet-NaN exception behavior as well as its gate.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int AcceptBand(ResonatorState* state, volatile unsigned* incoming) {
    int accepted;
    asm volatile("mov %[state],%%ecx\n\tmov 0x1c(%%ecx),%%edx\n\t"
                 "mov %[incoming],%%eax\n\tmov %%edx,(%%eax)\n\tfildl (%%eax)\n\t"
                 "fmuls %[band]\n\tfcomps 0x24(%%ecx)\n\tfnstsw %%ax\n\ttest $0x41,%%ah\n\tjne 9f\n\t"
                 "flds 0x20(%%ecx)\n\tfcomps %[zero]\n\tfnstsw %%ax\n\ttest $0x41,%%ah\n\tjne 9f\n\t"
                 "sar $1,%%edx\n\tmov %[incoming],%%eax\n\tmov %%edx,(%%eax)\n\t"
                 "fildl (%%eax)\n\tfcomps 0x20(%%ecx)\n\tfnstsw %%ax\n\ttest $0x41,%%ah\n\tjne 9f\n\t"
                 "mov $1,%%eax\n\tjmp 10f\n9:\txor %%eax,%%eax\n10:"
                 : "=a"(accepted)
                 : [state] "m"(state), [incoming] "m"(incoming),
                   [band] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_008C5DB4))),
                   [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
                 : "ecx", "edx", "cc", "memory", "st");
    return accepted;
}
void CopySample(unsigned input, unsigned output) {
    // Even bypass goes through x87; a raw word copy would preserve an SNaN.
    asm volatile("flds %1\n\tfstps %0" : "=m"(SampleAt(output))
                 : "m"(SampleAt(input)) : "memory", "st");
}
} // namespace

void ResonatorStage::ProcessIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<ResonatorState*>(incoming[0]);
    const bool inBand = AcceptBand(state, incoming) != 0;
    const int count = __builtin_bit_cast(int, incoming[1]);
    if (count <= 0) return;
    unsigned output = incoming[3];
    unsigned input = incoming[2];
    auto& node = *static_cast<volatile ResonatorState*>(state);
    unsigned remaining = static_cast<unsigned>(count);
    if (!inBand) {
        do {
            CopySample(input, output);
            input += 4u;
            output += 4u;
        } while (--remaining != 0);
        return;
    }
    do {
        const long double sample = SampleAt(input);
        const long double driven = (sample + *reinterpret_cast<const float*>(NFS_AT(earlySharedFloat1eMinus20))) * node.level;
        const long double paired = static_cast<long double>(node.pole) * node.tap;
        const long double resonant = driven + (paired + paired) * __builtin_bit_cast(float, node.previousWord);
        const long double squared = static_cast<long double>(node.pole) * node.pole;
        const long double damped = resonant - squared * __builtin_bit_cast(float, node.olderWord);
        SampleAt(output) = static_cast<float>(damped);
        // Publication may overlap either history field. Native reads both
        // words only after output, and reloads output after shifting history.
        const unsigned previous = node.previousWord;
        node.olderWord = previous;
        const unsigned published = WordAt(output);
        node.previousWord = published;
        output += 4u;
        input += 4u;
    } while (--remaining != 0);
}

void __attribute__((naked)) ResonatorStage::Process(ResonatorState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ProcessIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00824b00, nfs::audio::ResonatorStage::Process);
NFS_DIAGNOSTIC_CODE(0x00824b00, nfs::audio::ResonatorStage::Process);

#endif
