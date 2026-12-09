#if !defined(__x86_64__)
#include "game/audio/mixer/ratio_filter_stage.h"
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
int PullSource(RatioFilterState* state, volatile unsigned* incoming) {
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

int RatioFilterStage::Initialize(RatioFilterState* state) {
    auto& node = *static_cast<volatile RatioFilterState*>(state);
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

// The second original formal is integer scratch visible to aliased buffers.
// Keep its signed conversion wide until the single ratio publication, with
// both tap-builder arguments already on the stack during that publication.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void RatioFilterStage::ConfigureIncoming(volatile unsigned* incoming) {
    asm volatile("mov %[incoming],%%edx\n\tmov 4(%%edx),%%eax\n\t"
                 "mov (%%eax),%%ecx\n\tmov 4(%%eax),%%eax\n\tsar $7,%%ecx\n\t"
                 "mov %%ecx,4(%%edx)\n\tfildl 4(%%edx)\n\tsar $8,%%eax\n\t"
                 "mov %%eax,4(%%edx)\n\tmov (%%edx),%%eax\n\tfidivl 4(%%edx)\n\t"
                 "add $0x1c,%%eax\n\tpush $3\n\tpush %%eax\n\t"
                 "fstps 0x34(%%eax)\n\tcall %P[taps]\n\tadd $8,%%esp"
                 : : [incoming] "m"(incoming), [taps] "i"(&::nfs::math::BuildFilterTaps)
                 : "eax", "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int RatioFilterStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<RatioFilterState*>(incoming[0]);
    int count;
    if (static_cast<volatile RatioFilterState*>(state)->source != nullptr) {
        count = PullSource(state, incoming);
        if (count <= 0) return count;
    } else {
        count = __builtin_bit_cast(int, incoming[1]);
    }
    // The upstream answer is held across filtering. Buffer formals, unlike
    // that count, are reloaded after the upstream callback.
    auto* const output = reinterpret_cast<float*>(incoming[3]);
    const auto* const input = reinterpret_cast<const float*>(incoming[2]);
    ::nfs::Named<void(void*, int, const float*, float*)>(&::nfs::math::FilterBlock)(
        &state->filter, count, input, output);
    return count;
}

void __attribute__((naked)) RatioFilterStage::Configure(RatioFilterState*, const int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ConfigureIncoming));
}
int __attribute__((naked)) RatioFilterStage::Pull(RatioFilterState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00824d89, nfs::audio::RatioFilterStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00824d89, nfs::audio::RatioFilterStage::Pull);
NFS_BIND_CODE(0x00824dd2, nfs::audio::RatioFilterStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824dd2, nfs::audio::RatioFilterStage::Initialize);
NFS_BIND_CODE(0x00824dfd, nfs::audio::RatioFilterStage::Configure);
NFS_DIAGNOSTIC_CODE(0x00824dfd, nfs::audio::RatioFilterStage::Configure);

#endif
