#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/mixer/feedback_delay_line.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Sample = float __attribute__((may_alias));
volatile Sample& SampleAt(unsigned address) {
    return *reinterpret_cast<volatile Sample*>(address);
}
float RoundSample(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }

// The source callback is a flat cdecl five-word interface. In particular the
// function word is read only after its arguments have all been published.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullSource(void* source, FeedbackDelayState* state,
               volatile unsigned* incoming, unsigned input) {
    int answer;
    asm volatile("mov %[source],%%ebx\n\tmov %[state],%%edx\n\t"
                 "mov %[incoming],%%ecx\n\tmovzbl 0x1a(%%edx),%%eax\n\t"
                 "push %%eax\n\tpush %[input]\n\tpush 12(%%ecx)\n\t"
                 "push 4(%%ecx)\n\tpush %%ebx\n\tcall *(%%ebx)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [source] "m"(source), [state] "m"(state),
                   [incoming] "m"(incoming), [input] "m"(input)
                 : "ebx", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

// Mix's four outgoing words stay pending through position and physical input
// scratch updates. Only afterwards does the local output cursor advance.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void MixAndAdvance(FeedbackDelayState* state, volatile unsigned* incoming,
                   unsigned* output, int run) {
    asm volatile("mov %[state],%%esi\n\tmov %[incoming],%%ebx\n\t"
                 "mov %[run],%%edi\n\tmov %[output],%%edx\n\t"
                 "push (%%edx)\n\tpush (%%ebx)\n\tpush %%edi\n\tpush %%esi\n\t"
                 "call %P[mix]\n\tadd %%edi,0x24(%%esi)\n\tmov %%edi,%%eax\n\t"
                 "shl $2,%%eax\n\tadd %%eax,(%%ebx)\n\tadd $16,%%esp\n\t"
                 "mov %[output],%%edx\n\tadd %%eax,(%%edx)"
                 : : [state] "m"(state), [incoming] "m"(incoming),
                     [output] "m"(output), [run] "m"(run),
                     [mix] "i"(&FeedbackDelayLine::Mix)
                 : "eax", "ebx", "ecx", "edx", "esi", "edi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
} // namespace

void FeedbackDelayLine::MixIncoming(volatile unsigned* incoming) {
    const unsigned count = incoming[1];
    auto* const state = reinterpret_cast<volatile FeedbackDelayState*>(incoming[0]);
    unsigned output = incoming[3];
    const unsigned end = output + (count << 2);
    const unsigned position = static_cast<unsigned>(state->position);
    unsigned samples = reinterpret_cast<unsigned>(state->samples) + (position << 2);
    // The original output formal itself becomes the held end pointer, before
    // the emptiness guard and before reading the input formal.
    incoming[3] = end;
    if (output >= end) return;
    unsigned input = incoming[2];
    const long double seed =
        *reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloat1eMinus20));
    do {
        const long double feedback0 = state->feedbackGain;
        const long double old0 = SampleAt(samples);
        const long double first = feedback0 * old0 + SampleAt(input) + seed;
        const long double feedback1 = state->feedbackGain;
        const long double old1 = SampleAt(samples + 4);
        const long double second = feedback1 * old1 + SampleAt(input + 4) + seed;
        const long double feedback2 = state->feedbackGain;
        const long double old2 = SampleAt(samples + 8);
        const float third = RoundSample(feedback2 * old2 + SampleAt(input + 8) + seed);
        const long double old3 = SampleAt(samples + 12);
        const long double feedback3 = state->feedbackGain;
        const float fourth = RoundSample(old3 * feedback3 + SampleAt(input + 12) + seed);

        // Every coefficient and old state is read afresh between the output
        // stores: output may overlap either the node or the delay storage.
        const long double gain0 = state->outputGain;
        SampleAt(output) = static_cast<float>(first * gain0 + SampleAt(samples));
        const long double gain1 = state->outputGain;
        SampleAt(output + 4) = static_cast<float>(second * gain1 + SampleAt(samples + 4));
        const long double gain2 = state->outputGain;
        SampleAt(output + 8) = static_cast<float>(static_cast<long double>(third) * gain2 +
                                                SampleAt(samples + 8));
        const long double gain3 = state->outputGain;
        SampleAt(output + 12) = static_cast<float>(static_cast<long double>(fourth) * gain3 +
                                                 SampleAt(samples + 12));
        // Third/fourth have already rounded; first/second retain wide state
        // until these stores. The publication order is 2,0,3,1.
        SampleAt(samples + 8) = third;
        SampleAt(samples) = static_cast<float>(first);
        SampleAt(samples + 12) = fourth;
        input += 16;
        output += 16;
        samples += 16;
        // CMP reads the actual end formal before the final state-1 store.
        // That store may itself alias the end cell; the held branch wins.
        const bool more = output < incoming[3];
        SampleAt(samples - 12) = static_cast<float>(second);
        if (!more) break;
    } while (true);
}

int FeedbackDelayLine::FeedIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<FeedbackDelayState*>(incoming[0]);
    volatile FeedbackDelayState& node = *state;
    void* const source = node.source;
    const unsigned input = incoming[2];
    if (source != nullptr) {
        const int answer = PullSource(source, state, incoming, input);
        if (answer <= 0) return answer;
    }
    // The source may have changed the remaining formals; input was held in
    // EDI before it, while output and count are loaded only after it returns.
    unsigned output = incoming[3];
    int remaining = Signed(incoming[1]);
    incoming[0] = input;
    while (remaining > 0) {
        int run = node.length;
        if (node.position >= run) node.position = 0;
        run = Signed(static_cast<unsigned>(run) - static_cast<unsigned>(node.position));
        if (run > remaining) run = remaining;
        MixAndAdvance(state, incoming, &output, run);
        remaining = Signed(static_cast<unsigned>(remaining) - static_cast<unsigned>(run));
    }
    return Signed(incoming[1]);
}

__attribute__((naked))
void FeedbackDelayLine::Mix(FeedbackDelayState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&MixIncoming));
}
__attribute__((naked))
int FeedbackDelayLine::Feed(FeedbackDelayState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&FeedIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00824889, nfs::audio::FeedbackDelayLine::Mix);
NFS_DIAGNOSTIC_CODE(0x00824889, nfs::audio::FeedbackDelayLine::Mix);
NFS_BIND_CODE(0x00824949, nfs::audio::FeedbackDelayLine::Feed);
NFS_DIAGNOSTIC_CODE(0x00824949, nfs::audio::FeedbackDelayLine::Feed);

#endif
