#if !defined(__x86_64__)
#include "game/audio/mixer/resampler_stage.h"
#include "core/hook.h"
#include "game/audio/mixer/linear_sample_resampler.h"
#include "game/audio/mixer/cubic_sample_resampler.h"

namespace nfs::audio {
unsigned ResamplerStage::SetRateIncoming(volatile unsigned* incoming) {
    const unsigned rate = incoming[1];
    auto* const state = reinterpret_cast<volatile ResamplerState*>(incoming[0]);
    state->rate = rate;
    return rate;
}

int ResamplerStage::InitializeIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<volatile ResamplerState*>(incoming[0]);
    const bool cubic = incoming[2] != 0;
    state->pullEntry = reinterpret_cast<unsigned>(&Pull);
    state->releaseEntry = 0;
    state->position = 0;
    state->primed = 0;
    state->historyLength = 0;
    // Native flags are read after the above stores; mode was captured before.
    const bool vector = (incoming[1] & 2u) != 0;
    if (cubic) {
        state->historyLength = 1;
        state->resampleEntry = reinterpret_cast<unsigned>(CubicSampleResampler::Select(vector));
    } else {
        state->resampleEntry = reinterpret_cast<unsigned>(LinearSampleResampler::Select(vector));
    }
    for (unsigned index = 0; index != 4; ++index) state->history[index] = 0;
    return 0;
}

unsigned __attribute__((naked)) ResamplerStage::SetRate(ResamplerState*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&SetRateIncoming));
}
int __attribute__((naked)) ResamplerStage::Initialize(ResamplerState*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&InitializeIncoming));
}
int __attribute__((naked)) ResamplerStage::Pull(ResamplerState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00825ee7, nfs::audio::ResamplerStage::SetRate);
NFS_DIAGNOSTIC_CODE(0x00825ee7, nfs::audio::ResamplerStage::SetRate);
NFS_BIND_CODE(0x008260cf, nfs::audio::ResamplerStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x008260cf, nfs::audio::ResamplerStage::Initialize);
NFS_BIND_CODE(0x00825ef3, nfs::audio::ResamplerStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00825ef3, nfs::audio::ResamplerStage::Pull);

#endif
