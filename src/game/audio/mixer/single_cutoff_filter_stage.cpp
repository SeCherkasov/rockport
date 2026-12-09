#if !defined(__x86_64__)
#include "game/audio/mixer/single_cutoff_filter_stage.h"
#include "core/hook.h"

namespace nfs::math {
void FilterBlock(void*, int, const float*, float*);
float* BuildFilterTaps(void*, int);
}
namespace nfs::sweep11 {
void ZeroFloats8_82644a(void*);
}

namespace nfs::audio {
namespace {
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullSource(SingleCutoffFilterState* state, volatile unsigned* incoming) {
    int answer;
    // The flat source function is fetched with all five words pending.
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

int SingleCutoffFilterStage::Initialize(SingleCutoffFilterState* state) {
    auto& node = *static_cast<volatile SingleCutoffFilterState*>(state);
    node.source = nullptr;
    node.unk_0c = 0;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.active = 0;
    node.releaseEntry = 0;
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    ::nfs::Named<void(void*)>(&::nfs::sweep11::ZeroFloats8_82644a)(&state->filter);
    return 0;
}

// Native uses the original second formal as integer scratch. Keep the
// numerator wide through doubling, then divide by the freshly stored integer
// with the tap-builder's two arguments already pending during publication.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SingleCutoffFilterStage::ConfigureIncoming(volatile unsigned* incoming) {
    asm volatile("mov %[incoming],%%edx\n\tmov 4(%%edx),%%eax\n\t"
                 "mov (%%eax),%%ecx\n\tmov 4(%%eax),%%eax\n\tsar $8,%%ecx\n\t"
                 "mov %%ecx,4(%%edx)\n\tfildl 4(%%edx)\n\tsar $8,%%eax\n\t"
                 "mov %%eax,4(%%edx)\n\tmov (%%edx),%%eax\n\tfadd %%st(0),%%st\n\t"
                 "add $0x1c,%%eax\n\tpush $2\n\tpush %%eax\n\tfidivl 4(%%edx)\n\t"
                 "fstps 0x38(%%eax)\n\tcall %P[taps]\n\tadd $8,%%esp"
                 : : [incoming] "m"(incoming), [taps] "i"(&::nfs::math::BuildFilterTaps)
                 : "eax", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int SingleCutoffFilterStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<SingleCutoffFilterState*>(incoming[0]);
    if (static_cast<volatile SingleCutoffFilterState*>(state)->source != nullptr) {
        const int answer = PullSource(state, incoming);
        if (answer <= 0) return answer;
    }
    // A positive upstream reply permits processing but does not replace the
    // original count. All three formals can have changed in that callback.
    auto* const output = reinterpret_cast<float*>(incoming[3]);
    const auto* const input = reinterpret_cast<const float*>(incoming[2]);
    const int count = __builtin_bit_cast(int, incoming[1]);
    ::nfs::Named<void(void*, int, const float*, float*)>(&::nfs::math::FilterBlock)(
        &state->filter, count, input, output);
    // Output may alias the original count cell, so this is a fresh read.
    return __builtin_bit_cast(int, incoming[1]);
}

void __attribute__((naked)) SingleCutoffFilterStage::Configure(SingleCutoffFilterState*, const int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ConfigureIncoming));
}
int __attribute__((naked)) SingleCutoffFilterStage::Pull(SingleCutoffFilterState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00824e2f, nfs::audio::SingleCutoffFilterStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00824e2f, nfs::audio::SingleCutoffFilterStage::Pull);
NFS_BIND_CODE(0x00824e72, nfs::audio::SingleCutoffFilterStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824e72, nfs::audio::SingleCutoffFilterStage::Initialize);
NFS_BIND_CODE(0x00824e9d, nfs::audio::SingleCutoffFilterStage::Configure);
NFS_DIAGNOSTIC_CODE(0x00824e9d, nfs::audio::SingleCutoffFilterStage::Configure);

#endif
