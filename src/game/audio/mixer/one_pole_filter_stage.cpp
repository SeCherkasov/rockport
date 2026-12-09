#if !defined(__x86_64__)
#include "game/audio/mixer/one_pole_filter_stage.h"

#include "core/hook.h"

namespace nfs::audio {
namespace {
using Sample = float __attribute__((may_alias));
volatile Sample& SampleAt(unsigned address) {
    return *reinterpret_cast<volatile Sample*>(address);
}

// The function word is read after all five outgoing arguments are pending.
// EBP anchors operands and unwinding while the source callback runs.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullUpstream(OnePoleFilterState* state, volatile unsigned* incoming) {
    int answer;
    asm volatile("mov %[state],%%edx\n\tmovzbl 0x1a(%%edx),%%ecx\n\t"
                 "mov 8(%%edx),%%eax\n\tmov %[incoming],%%edx\n\t"
                 "push %%ecx\n\tpush 8(%%edx)\n\tpush 12(%%edx)\n\t"
                 "push 4(%%edx)\n\tpush %%eax\n\tcall *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [incoming] "m"(incoming)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
} // namespace

int OnePoleFilterStage::Initialize(OnePoleFilterState* state) {
    auto& node = *static_cast<volatile OnePoleFilterState*>(state);
    node.filter.previous = 0.0f;
    node.source = nullptr;
    node.unk_0c = 0;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.active = 0;
    node.releaseEntry = 0;
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    return 0;
}

void OnePoleFilterStage::Process(OnePoleFilterMemory* state, int count,
                                 const float* input, float* output) {
    auto& memory = *static_cast<volatile OnePoleFilterMemory*>(state);
    const unsigned bytes = static_cast<unsigned>(count) << 2;
    const unsigned inputEnd = reinterpret_cast<unsigned>(input) + bytes;
    const unsigned outputEnd = reinterpret_cast<unsigned>(output) + bytes;
    unsigned offset = 0u - bytes;
    long double previous = memory.previous;
    bool continueProcessing;
    do {
        // Output can overlap the coefficients, so both are fresh each pass.
        const long double feedback = memory.feedbackGain;
        const long double inputGain = memory.inputGain;
        const long double sample = SampleAt(inputEnd + offset);
        previous = previous * feedback + inputGain * sample;
        // The output rounds, while the recurrence retains its wide value.
        SampleAt(outputEnd + offset) = static_cast<float>(previous);
        // Native ADD/JL compares the mathematical signed sum, including OF.
        continueProcessing = __builtin_bit_cast(int, offset) < -4;
        offset += 4u;
    } while (continueProcessing);
    memory.previous = static_cast<float>(previous);
}

int OnePoleFilterStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<OnePoleFilterState*>(incoming[0]);
    if (static_cast<volatile OnePoleFilterState*>(state)->source != nullptr) {
        const int answer = PullUpstream(state, incoming);
        if (answer <= 0) return answer;
    }
    // The upstream callback can replace the original count/input/output words.
    // The stage itself remains held, as in native ESI at 824ED5.
    auto* const output = reinterpret_cast<float*>(incoming[3]);
    const auto* const input = reinterpret_cast<const float*>(incoming[2]);
    const int count = __builtin_bit_cast(int, incoming[1]);
    Process(&state->filter, count, input, output);
    return __builtin_bit_cast(int, incoming[1]);
}

int __attribute__((naked)) OnePoleFilterStage::Pull(
    OnePoleFilterState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00824ed1, nfs::audio::OnePoleFilterStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00824ed1, nfs::audio::OnePoleFilterStage::Pull);
NFS_BIND_CODE(0x00824f14, nfs::audio::OnePoleFilterStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824f14, nfs::audio::OnePoleFilterStage::Initialize);
NFS_BIND_CODE(0x00826710, nfs::audio::OnePoleFilterStage::Process);
NFS_DIAGNOSTIC_CODE(0x00826710, nfs::audio::OnePoleFilterStage::Process);

#endif
