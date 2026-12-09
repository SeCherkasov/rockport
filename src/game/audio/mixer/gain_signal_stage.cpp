#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/mixer/gain_signal_stage.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Keep the native five-word packet pending while reading the flat target.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullSource(GainSignalState* state, int count, volatile unsigned* incoming) {
    int answer;
    asm volatile("mov %[state],%%edx\n\tmovzbl 0x1a(%%edx),%%ecx\n\t"
                 "mov 8(%%edx),%%eax\n\tpush %%ecx\n\t"
                 "mov %[incoming],%%edx\n\tpush 8(%%edx)\n\tpush 12(%%edx)\n\t"
                 "push %[count]\n\tpush %%eax\n\tcall *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [count] "m"(count), [incoming] "m"(incoming)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
} // namespace

int GainSignalStage::Initialize(GainSignalState* state) {
    auto& node = *static_cast<volatile GainSignalState*>(state);
    node.gain = 0.0f;
    node.source = nullptr;
    node.unk_0c = 0;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.active = 0;
    node.releaseEntry = 0;
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    return 0;
}

void GainSignalStage::ConfigureIncoming(volatile unsigned* incoming) {
    const auto* const parameter = reinterpret_cast<volatile const int*>(incoming[1]);
    const int gain = *parameter;
    auto* const state = reinterpret_cast<volatile GainSignalState*>(incoming[0]);
    // FILD converts the integer directly to the wide accumulator. There is
    // no F32 conversion before multiplication by the native gain scale.
    state->gain = static_cast<float>(static_cast<long double>(gain) *
                                    static_cast<long double>(NFS_OBJ(sharedFloatOne256th)));
}

int GainSignalStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<GainSignalState*>(incoming[0]);
    const bool hasSource = static_cast<volatile GainSignalState*>(state)->source != nullptr;
    const int count = __builtin_bit_cast(int, incoming[1]);
    if (hasSource) {
        const int answer = PullSource(state, count, incoming);
        if (answer <= 0) return answer;
    }
    if (count > 0) {
        unsigned output = incoming[3];
        unsigned input = incoming[2];
        unsigned left = static_cast<unsigned>(count);
        do {
            const long double sample = *reinterpret_cast<volatile const float*>(input);
            const long double gain = static_cast<volatile GainSignalState*>(state)->gain;
            *reinterpret_cast<volatile float*>(output) = static_cast<float>(sample * gain);
            input += 4;
            output += 4;
        } while (--left != 0);
    }
    return count;
}

void __attribute__((naked)) GainSignalStage::Configure(GainSignalState*, const int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ConfigureIncoming));
}
int __attribute__((naked)) GainSignalStage::Pull(GainSignalState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00824a7a, nfs::audio::GainSignalStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00824a7a, nfs::audio::GainSignalStage::Pull);
NFS_BIND_CODE(0x00824ac6, nfs::audio::GainSignalStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824ac6, nfs::audio::GainSignalStage::Initialize);
NFS_BIND_CODE(0x00824aec, nfs::audio::GainSignalStage::Configure);
NFS_DIAGNOSTIC_CODE(0x00824aec, nfs::audio::GainSignalStage::Configure);

#endif
