#if !defined(__x86_64__)
#include "game/audio/mixer/dual_cutoff_filter_stage.h"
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
// A source may update the original pull packet. Its function word is read
// after the five outgoing words have been published, as in native 824CED.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullSource(DualCutoffFilterState* state, volatile unsigned* incoming) {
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

int DualCutoffFilterStage::Initialize(DualCutoffFilterState* state) {
    auto& node = *static_cast<volatile DualCutoffFilterState*>(state);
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

// The second original formal becomes integer scratch before the destination
// is loaded. Keep the divisor in x87 through both F32 cutoff publications and
// keep the two BuildFilterTaps arguments pending during those publications.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DualCutoffFilterStage::ConfigureIncoming(volatile unsigned* incoming) {
    int second;
    asm volatile("mov %[incoming],%%edx\n\tmov 4(%%edx),%%eax\n\t"
                 "mov 4(%%eax),%%ecx\n\tsar $7,%%ecx\n\tmov %%ecx,%[second]\n\t"
                 "mov 8(%%eax),%%ecx\n\tmov (%%eax),%%eax\n\tsar $8,%%ecx\n\t"
                 "mov %%ecx,4(%%edx)\n\tfildl 4(%%edx)\n\tsar $7,%%eax\n\t"
                 "mov %%eax,4(%%edx)\n\tfildl 4(%%edx)\n\tmov (%%edx),%%eax\n\t"
                 "add $0x1c,%%eax\n\tpush $4\n\tfdiv %%st(1),%%st\n\tpush %%eax\n\t"
                 "fstps 0x34(%%eax)\n\tfildl %[second]\n\tfdiv %%st(1),%%st\n\t"
                 "fstps 0x38(%%eax)\n\tfstp %%st(0)\n\tcall %P[taps]\n\tadd $8,%%esp"
                 : [second] "=m"(second)
                 : [incoming] "m"(incoming), [taps] "i"(&::nfs::math::BuildFilterTaps)
                 : "eax", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int DualCutoffFilterStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<DualCutoffFilterState*>(incoming[0]);
    int used;
    if (static_cast<volatile DualCutoffFilterState*>(state)->source != nullptr) {
        used = PullSource(state, incoming);
        if (used <= 0) return used;
    } else {
        used = __builtin_bit_cast(int, incoming[1]);
    }
    const auto* const input = reinterpret_cast<const float*>(incoming[2]);
    auto* const output = reinterpret_cast<float*>(incoming[3]);
    ::nfs::Named<void(void*, int, const float*, float*)>(&::nfs::math::FilterBlock)(
        &state->filter, used, input, output);
    return used;
}

void __attribute__((naked)) DualCutoffFilterStage::Configure(DualCutoffFilterState*, const int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ConfigureIncoming));
}
int __attribute__((naked)) DualCutoffFilterStage::Pull(DualCutoffFilterState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00824ccd, nfs::audio::DualCutoffFilterStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00824ccd, nfs::audio::DualCutoffFilterStage::Pull);
NFS_BIND_CODE(0x00824d16, nfs::audio::DualCutoffFilterStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824d16, nfs::audio::DualCutoffFilterStage::Initialize);
NFS_BIND_CODE(0x00824d41, nfs::audio::DualCutoffFilterStage::Configure);
NFS_DIAGNOSTIC_CODE(0x00824d41, nfs::audio::DualCutoffFilterStage::Configure);

#endif
