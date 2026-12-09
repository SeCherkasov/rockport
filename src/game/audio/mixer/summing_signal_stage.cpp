#if !defined(__x86_64__)
#include "game/audio/mixer/summing_signal_stage.h"

#include "core/hook.h"
#include "game/audio/memory/audio_record_arena.h"

namespace nfs::audio {
namespace {
using Sample = float __attribute__((may_alias));
volatile Sample& SampleAt(unsigned address) {
    return *reinterpret_cast<volatile Sample*>(address);
}

// Native publishes capacity while the allocation size is already pending.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void GrowScratch(SummingSignalState* state, int frames) {
    auto& node = *static_cast<volatile SummingSignalState*>(state);
    void* const held = node.scratch;
    if (held != nullptr) AudioRecordArena::ReleaseBlock(held);
    const unsigned bytes = static_cast<unsigned>(frames) << 2;
    void* allocated;
    asm volatile("mov %[state],%%edx\n\tmov %[frames],%%ecx\n\t"
                 "push %[bytes]\n\tmov %%ecx,0x20(%%edx)\n\t"
                 "call %P[allocate]\n\tadd $4,%%esp"
                 : "=a"(allocated)
                 : [state] "m"(state), [frames] "m"(frames), [bytes] "m"(bytes),
                   [allocate] "i"(&AudioRecordArena::Allocate)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    node.scratch = static_cast<float*>(allocated);
}

// Hold each source before publishing its five-word callback packet. Input and
// first output remain the original caller cells; the second output is fresh scratch.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullSource(SummingSignalState* state, volatile unsigned* incoming,
               int frames, bool second) {
    int answer;
    asm volatile("mov %[state],%%ecx\n\tmov %[incoming],%%edx\n\t"
                 "cmpb $0,%[second]\n\tje 1f\n\t"
                 "mov 12(%%ecx),%%eax\n\tpush $2\n\tpush 28(%%ecx)\n\tjmp 2f\n"
                 "1:\n\tmov 8(%%ecx),%%eax\n\tpush $1\n\tpush 12(%%edx)\n"
                 "2:\n\tpush 8(%%edx)\n\tpush %[frames]\n\tpush %%eax\n\t"
                 "call *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [incoming] "m"(incoming),
                   [frames] "m"(frames), [second] "m"(second)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
} // namespace

int SummingSignalStage::Initialize(SummingSignalState* state) {
    auto& node = *static_cast<volatile SummingSignalState*>(state);
    node.firstSource = nullptr;
    node.secondSource = nullptr;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.active = 0;
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.scratch = nullptr;
    node.capacity = 0;
    return 0;
}

void* SummingSignalStage::Release(SummingSignalState* state) {
    void* const held = static_cast<volatile SummingSignalState*>(state)->scratch;
    return held == nullptr ? nullptr : AudioRecordArena::ReleaseBlock(held);
}

int SummingSignalStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<SummingSignalState*>(incoming[0]);
    const int frames = __builtin_bit_cast(int, incoming[1]);
    auto& node = *static_cast<volatile SummingSignalState*>(state);
    if (frames > node.capacity) GrowScratch(state, frames);
    int answer = PullSource(state, incoming, frames, false);
    if (answer <= 0) return answer;
    answer = PullSource(state, incoming, frames, true);
    if (answer <= 0) return answer;
    if (frames > 0) {
        for (unsigned index = 0; index < static_cast<unsigned>(frames); ++index) {
            const unsigned scratch = reinterpret_cast<unsigned>(node.scratch);
            const unsigned destination = incoming[3] + index * 4u;
            const long double fromScratch = SampleAt(scratch + index * 4u);
            const long double fromOutput = SampleAt(destination);
            SampleAt(destination) = static_cast<float>(fromScratch + fromOutput);
        }
    }
    return frames;
}

int __attribute__((naked)) SummingSignalStage::Pull(
    SummingSignalState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008247ce, nfs::audio::SummingSignalStage::Pull);
NFS_DIAGNOSTIC_CODE(0x008247ce, nfs::audio::SummingSignalStage::Pull);
NFS_BIND_CODE(0x0082484b, nfs::audio::SummingSignalStage::Release);
NFS_DIAGNOSTIC_CODE(0x0082484b, nfs::audio::SummingSignalStage::Release);
NFS_BIND_CODE(0x0082485e, nfs::audio::SummingSignalStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x0082485e, nfs::audio::SummingSignalStage::Initialize);

#endif
